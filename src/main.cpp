#include <Arduino.h>
#include "ctrltemp.h"

// * === 1. Definición de Pines ===
#define PIN_NTC_TEMP A0
#define PIN_BTN_PURGA 2
#define PIN_PEDAL_1 3
#define PIN_PEDAL_2 4
#define PIN_CALEFACTOR 5
#define PIN_AGUJA 6
#define PIN_LED_READY 7
#define IN1 8  // Motor paso a aso
#define IN2 9  // Motor paso a aso
#define IN3 10 // Motor paso a aso
#define IN4 11 // Motor paso a aso

// * === 2. Definición de Estados FSM ===
enum EstadoMaquina
{
  INICIO,
  PURGA,
  READY,
  INYECCION
};

// * === 3. Constantes de Configuración ===
#define SETPOINT_TEMP 100.0
#define HYSTERESIS_PERCENT 2.0
#define PASOSPORVUELTA 4095

// * === 4. Variables Globales ===
volatile EstadoMaquina estadoActual = INICIO;
unsigned long tiempoUltimoPaso_us = 0; // Tiempo del último paso en microsegundos
unsigned long IntervaloPaso_us = 1000; // Intervalo entre pasos en microsegundos
bool estadoBtnPurgaAnterior = HIGH;    // Variables para el botón de purga
bool estadoPedal1Anterior = HIGH;      // Variables para control de Aguja
bool estadoPedal2Anterior = HIGH;      // Variables para control de inyección
bool purgaTempAlcanzada = false;       // Indica que se ha alcanzado la temperatura para iniciar la purga
bool agujaActiva = false;              // Estado actual de la aguja
bool PurgaOk = false;                  // Indica que la purga ha finalizado
bool InyecionOk = false;               // Indica que la inyección ha finalizado
bool Direction = true;                 // Indica la dirección del motor paso a paso
long VueltasPurga = 2;                 // Número de vueltas completas durante la purga
long VueltasInyeccion = 1;             // Número de vueltas completas durante la inyección
long Pasos = 0;                        // Contador de pasos restantes
int Steps = 0;                         // Paso actual en la secuencia
int Paso[8][4] = {{1, 0, 0, 0},
                  {1, 1, 0, 0},
                  {0, 1, 0, 0},
                  {0, 1, 1, 0},
                  {0, 0, 1, 0},
                  {0, 0, 1, 1},
                  {0, 0, 0, 1},
                  {1, 0, 0, 1}}; // Secuencia de pasos para el motor paso a paso

// * === 5. Instancia de la Librería ===
CtrlTemp controladorTemp(PIN_NTC_TEMP, PIN_CALEFACTOR);

// * === 6. Declaración de Funciones FSM ===
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();
void stepper();
void SetDirection();
void gestionarBotonAguja();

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

  pinMode(PIN_LED_READY, OUTPUT);
  digitalWrite(PIN_LED_READY, LOW);

  pinMode(PIN_AGUJA, OUTPUT);
  digitalWrite(PIN_AGUJA, LOW);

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
  digitalWrite(PIN_LED_READY, LOW);
  digitalWrite(PIN_AGUJA, LOW);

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
    PurgaOk = false;
    Pasos = VueltasPurga * PASOSPORVUELTA;
    IntervaloPaso_us = 1000;
  }
  estadoBtnPurgaAnterior = estadoBtnPurgaActual;
}

void gestionarEstadoPurga()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true); // * Encendemos el control
  digitalWrite(PIN_AGUJA, LOW);

  // * --- SUB-ESTADO 1: ESPERANDO TEMPERATURA ---
  if (!purgaTempAlcanzada)
  {
    float tempActual = controladorTemp.getTemperaturaC(); // * Leemos desde la librería
    if (tempActual >= SETPOINT_TEMP)
    {
      purgaTempAlcanzada = true;
      Serial.print("* Temp mayor a ");
      Serial.print(SETPOINT_TEMP);
      Serial.println("C. Iniciando purgado.");
    }
  }
  // * --- SUB-ESTADO 2: TEMPERATURA ALCANZADA, ESPERANDO TIMER ---
  else
  {

    // * Transición: (PURGA -> READY)
    if (!PurgaOk)
    {
      if (micros() - tiempoUltimoPaso_us >= IntervaloPaso_us)
      {
        tiempoUltimoPaso_us = micros(); // Reinicia el temporizador de pasos
        stepper();                      // Llama a tu función para dar UN paso
        Pasos--;
        if (Pasos <= 0)
        {
          PurgaOk = true;
        }
      }
    }
    else
    {
      Serial.println("Cambiando estado: PURGA -> READY (Timer OK)");
      estadoActual = READY;
    }
  }
}

void gestionarEstadoReady()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true); // * Encendemos el control
  gestionarBotonAguja();

  float tempActual = controladorTemp.getTemperaturaC(); // * Leemos desde la librería

  // * TRANSICIÓN: (READY -> INYECCION)
  bool estadoPedal2Actual = digitalRead(PIN_PEDAL_2);
  // * Seguridad: T° > Límite inferior
  bool tempOK = (tempActual >= (SETPOINT_TEMP - (SETPOINT_TEMP * 0.1)));

  if (tempOK&& agujaActiva)
  {
    digitalWrite(PIN_LED_READY, HIGH);
  }
  else
  {
    digitalWrite(PIN_LED_READY, LOW);
  }

  if (estadoPedal2Actual == LOW && estadoPedal2Anterior == HIGH)
  {
    if (tempOK && agujaActiva)
    {
      Serial.println("Cambiando estado: READY -> INYECCION");
      estadoActual = INYECCION;
      digitalWrite(PIN_LED_READY, LOW);
      Pasos = VueltasInyeccion * PASOSPORVUELTA;
      IntervaloPaso_us = 9000000 / Pasos; // Distribuye los pasos en 9 segundos
    }
    else
    {
      Serial.print("! ADVERTENCIA: Inyección NO permitida.");
      if (!tempOK)
      {
        Serial.print(" T° baja.");
      }
      if (!agujaActiva)
      {
        Serial.print(" Aguja retraida.");
      }
    }
  }
  estadoPedal2Anterior = estadoPedal2Actual;
}

void gestionarEstadoInyeccion()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true); // * Encendemos el control
  digitalWrite(PIN_AGUJA, HIGH);
  //
  if (micros() - tiempoUltimoPaso_us >= IntervaloPaso_us)
  {
    tiempoUltimoPaso_us = micros(); // Reinicia el temporizador de pasos
    stepper();                      // Llama a tu función para dar UN paso
    Pasos--;
    if (Pasos <= 0)
    {
      InyecionOk = true;
    }
  }

  // * TRANSICIÓN: (INYECCION -> READY)
  if (InyecionOk) // 9 segundos
  {
    Serial.println("Cambiando estado: INYECCION -> READY (Timer 9s OK)");
    estadoActual = READY;
    InyecionOk = false;
    agujaActiva = false;
    digitalWrite(PIN_LED_READY, HIGH);
    digitalWrite(PIN_AGUJA, LOW);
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

void gestionarBotonAguja()
{
  bool estadoPedalActual = digitalRead(PIN_PEDAL_1);

  // Detectar FLANCO DESCENDENTE (Presionar botón)
  if (estadoPedalActual == LOW && estadoPedal1Anterior == HIGH)
  {

    // Invertir el estado (Toggle)
    agujaActiva = !agujaActiva;

    // Ejecutar acción según el nuevo estado
    if (agujaActiva)
    {
      Serial.println("Aguja: ACTIVADA");
      digitalWrite(PIN_AGUJA, HIGH); // Si tienes un pin de salida
    }
    else
    {
      Serial.println("Aguja: DESACTIVADA");
      digitalWrite(PIN_AGUJA, LOW); // Si tienes un pin de salida
    }
  }

  // Guardar estado para la próxima comparación
  estadoPedal1Anterior = estadoPedalActual;
}