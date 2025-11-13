#include <Arduino.h>
#include "ctrltemp.h"

// * === 1. Definición de Pines ===
#define PIN_BTN_PURGA 2
#define PIN_PEDAL_1 3
#define PIN_PEDAL_2 4
#define PIN_NTC_TEMP A0
#define PIN_CALEFACTOR 5
#define IN1 11
#define IN2 10
#define IN3 9
#define IN4 8
#define PIN_LED_READY 13

// * === 2. Definición de Estados FSM ===
enum EstadoMaquina
{
  INICIO,
  PURGA,
  READY,
  INYECCION
};

// * === 3. Constantes de Configuración ===
#define SETPOINT_TEMP 25.0
#define HYSTERESIS_PERCENT 10.0
#define INTERVALO_PASO_US 900

// * === 4. Variables Globales ===
volatile EstadoMaquina estadoActual = INICIO;
unsigned long tiempoInicioPurga = 0;
unsigned long tiempoInicioInyeccion = 0;
unsigned long tiempoUltimoPaso_us = 0;
bool estadoBtnPurgaAnterior = HIGH;
bool estadoPedal2Anterior = HIGH;
bool purgaTempAlcanzada = false;
boolean Direction = true;
int steps_left = 4095;
int Steps = 0;
int Paso[8][4] = {{1, 0, 0, 0},
                  {1, 1, 0, 0},
                  {0, 1, 0, 0},
                  {0, 1, 1, 0},
                  {0, 0, 1, 0},
                  {0, 0, 1, 1},
                  {0, 0, 0, 1},
                  {1, 0, 0, 1}};

// * === 5. Instancia de la Librería ===
CtrlTemp controladorTemp(PIN_NTC_TEMP, PIN_CALEFACTOR);

// * === 6. Declaración de Funciones FSM ===
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();
void stepper();
void SetDirection();

// * === SETUP (Configuración Inicial) ===
void setup()
{
  Serial.begin(115200);
  while (!Serial)
    ;
  Serial.println("--- [SISTEMA INYECTORA DE VAPOR: ONLINE] ---");

  pinMode(PIN_BTN_PURGA, INPUT_PULLUP);
  pinMode(PIN_PEDAL_1, INPUT_PULLUP);
  pinMode(PIN_PEDAL_2, INPUT_PULLUP);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // * Configurar LED de Ready
  pinMode(PIN_LED_READY, OUTPUT);   // * <-- AÑADIDO
  digitalWrite(PIN_LED_READY, LOW); // * <-- AÑADIDO

  // * Inicializa y configura nuestra librería
  controladorTemp.begin();
  controladorTemp.setConfig(SETPOINT_TEMP, HYSTERESIS_PERCENT);

  // * Mensajes de depuración
  Serial.print("Setpoint: ");
  Serial.print(SETPOINT_TEMP);
  Serial.println(" °C");
  Serial.print("Banda Histeresis (ON/OFF): ");
  Serial.print(SETPOINT_TEMP - (SETPOINT_TEMP * (HYSTERESIS_PERCENT / 100.0)));
  Serial.print("... ");
  Serial.print(SETPOINT_TEMP + (SETPOINT_TEMP * (HYSTERESIS_PERCENT / 100.0)));
  Serial.println(" °C");

  Serial.println("Estado actual: INICIO");
}

// * === LOOP (Bucle Principal) ===
void loop()
{
  // * TAREA 1: Actualizar el controlador de temperatura
  // * (Esto DEBE llamarse en cada ciclo)
  if (estadoActual != INICIO)
  {
    controladorTemp.update();
  }
  // * TAREA 2: Motor de la Máquina de Estados (FSM)
  switch (estadoActual)
  {
  case INICIO:
    gestionarEstadoInicio();
    break;
  case PURGA:
    gestionarEstadoPurga();
    break;
  case READY:
    gestionarEstadoReady();
    break;
  case INYECCION:
    gestionarEstadoInyeccion();
    break;
  default:
    //! Error: Estado desconocido.
    Serial.println("! ESTADO INVALIDO. Reiniciando a INICIO.");
    estadoActual = INICIO;
    break;
  }
}

// * === 7. Implementación de Funciones de Estado (FSM) ===
void gestionarEstadoInicio()
{
  // * ACCIÓN: Apagar el control de temperatura
  controladorTemp.setControlActivo(false);
  digitalWrite(PIN_LED_READY, LOW); // * <-- AÑADIDO

  // * TRANSICIÓN: (INICIO -> PURGA)
  bool estadoBtnPurgaActual = digitalRead(PIN_BTN_PURGA);
  if (estadoBtnPurgaActual == LOW && estadoBtnPurgaAnterior == HIGH)
  {
    Serial.println("Cambiando estado: INICIO -> PURGA");
    Serial.println("* Control de calefactor ACTIVADO.");
    Serial.print("* Esperando T° >= ");
    Serial.print(SETPOINT_TEMP);
    Serial.println("C...");

    estadoActual = PURGA;
    purgaTempAlcanzada = false;
  }
  estadoBtnPurgaAnterior = estadoBtnPurgaActual;
}

void gestionarEstadoPurga()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true); // * Encendemos el control
  if (micros() - tiempoUltimoPaso_us >= INTERVALO_PASO_US)
  {
    tiempoUltimoPaso_us = micros(); // Reinicia el temporizador de pasos
    stepper();                      // Llama a tu función para dar UN paso
  }
  // TODO: Mantener electroválvula de PURGA activa.

  // * --- SUB-ESTADO 1: ESPERANDO TEMPERATURA ---
  if (!purgaTempAlcanzada)
  {
    float tempActual = controladorTemp.getTemperaturaC(); // * Leemos desde la librería
    if (tempActual >= SETPOINT_TEMP)
    {
      purgaTempAlcanzada = true;
      tiempoInicioPurga = millis();
      Serial.print("* Temp OK (>= ");
      Serial.print(SETPOINT_TEMP);
      Serial.println("C). Iniciando timer 10s.");
    }
  }
  // * --- SUB-ESTADO 2: TEMPERATURA ALCANZADA, ESPERANDO TIMER ---
  else
  {
    bool timerOK = (millis() - tiempoInicioPurga >= 10000);

    // * Transición basada SÓLO en el timer
    if (timerOK)
    {
      Serial.println("Cambiando estado: PURGA -> READY (Timer OK)");
      estadoActual = READY;
      // TODO: Desactivar la electroválvula de PURGA.
    }
  }
}

void gestionarEstadoReady()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true); // * Encendemos el control

  float tempActual = controladorTemp.getTemperaturaC(); // * Leemos desde la librería

  // * TRANSICIÓN: (READY -> INYECCION)
  bool estadoPedal2Actual = digitalRead(PIN_PEDAL_2);
  // * Seguridad: T° > Límite inferior
  bool tempOK = (tempActual >= (SETPOINT_TEMP - (SETPOINT_TEMP * (HYSTERESIS_PERCENT / 100.0))));
  if (tempOK)
  {
    digitalWrite(PIN_LED_READY, HIGH);
  }
  else
  {
    digitalWrite(PIN_LED_READY, LOW);
  }
  if (estadoPedal2Actual == LOW && estadoPedal2Anterior == HIGH)
  {
    if (tempOK)
    {
      Serial.println("Cambiando estado: READY -> INYECCION");
      estadoActual = INYECCION;
      tiempoInicioInyeccion = millis();
      digitalWrite(PIN_LED_READY, LOW);
      // TODO: Activar la electroválvaba de INYECCION.
    }
    else
    {
      Serial.print("! ADVERTENCIA: Inyección NO permitida. T° baja.");
      Serial.println("C.");
    }
  }
  estadoPedal2Anterior = estadoPedal2Actual;
}

void gestionarEstadoInyeccion()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true); // * Encendemos el control

  // TODO: Mantener electroválvula de INYECCION activa.

  // * TRANSICIÓN: (INYECCION -> READY)
  if (millis() - tiempoInicioInyeccion >= 9000) // 9 segundos
  {
    Serial.println("Cambiando estado: INYECCION -> READY (Timer 9s OK)");
    estadoActual = READY;
    // TODO: Desactivar la electroválvula de INYECCION.
    digitalWrite(PIN_LED_READY, HIGH); // * <-- MODIFICADO
  }
}

void stepper() // Avanza un paso
{
  digitalWrite(IN1, Paso[Steps][0]);
  digitalWrite(IN2, Paso[Steps][1]);
  digitalWrite(IN3, Paso[Steps][2]);
  digitalWrite(IN4, Paso[Steps][3]);

  SetDirection();
}

void SetDirection()
{
  if (Direction)
    Steps++;
  else
    Steps--;

  Steps = (Steps + 8) % 8;
}