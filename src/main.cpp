#include <Arduino.h>
#include <avr/wdt.h>
#include "ctrltemp.h"
#include "ctrlmpap.h"

// * === 1. Definición de Pines ===
#define PIN_NTC_TEMP A0
#define PIN_BTN_PURGA 2
#define PIN_PEDAL_1 3
#define PIN_PEDAL_2 4
#define PIN_CALEFACTOR 5
#define PIN_AGUJA 6
#define PIN_LED_READY 7
#define PIN_MOTOR_IN1 8
#define PIN_MOTOR_IN2 9
#define PIN_MOTOR_IN3 10
#define PIN_MOTOR_IN4 11

// * === 2. Definición de Estados FSM ===
enum EstadoMaquina
{
  INICIO,
  PURGA,
  READY,
  INYECCION
};

// * === 3. Constantes de Configuración ===
#define SETPOINT_TEMP 25.0           // Temperatura objetivo en °C
#define HYSTERESIS_PERCENT 5.0       //  Porcentaje de histeresis para el control de temperatura
#define PASOSPORVUELTA 4095          // Depende del motor y la configuración mecánica //!NO DEBE SER 0
#define TIEMPODEINYECCION_US 9000000 // Duración total de la inyección en milisegundos
#define VELOCIDAD_PURGA_US 1000      // Velocidad del motor durante la purga (microsegundos por paso)
long VueltasPurga = 2;               // Número de vueltas completas during la purga  //!NO DEBE SER 0
long VueltasInyeccion = 1;           // Número de vueltas completas during la inyección

// * --- Struct para agrupar eventos de entrada ---
struct EventosEntrada
{
  bool purgaPresionado;
  bool pedal1Presionado;
  bool pedal2Presionado;
};

// * === 4. Variables Globales ===
volatile EstadoMaquina estadoActual = INICIO;
bool tempPurgaOk = false; // Indica que se ha alcanzado la temperatura para iniciar la purga
bool agujaActiva = false; // Estado actual de la aguja

// * --- Variables de estado de entradas ---
bool estadoBtnPurgaAnterior = HIGH; // Variables para el botón de purga
bool estadoPedal1Anterior = HIGH;   // Variables para control de Aguja
bool estadoPedal2Anterior = HIGH;   // Variables para control de inyección

// * --- Banderas de eventos de entrada (para FSM) ---
EventosEntrada eventos; // * Instancia global del struct

// * === 5. Instancias de las Librerías ===
CtrlTemp controladorTemp(PIN_NTC_TEMP, PIN_CALEFACTOR);                     // Instanciamos el controlador de temperatura
CtrlMPAP motor(PIN_MOTOR_IN1, PIN_MOTOR_IN2, PIN_MOTOR_IN3, PIN_MOTOR_IN4); // Instanciamos el motor con sus 4 pines

// * === 6. Declaración de Funciones FSM ===
void gestionarEntradas(); 
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();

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
  pinMode(PIN_LED_READY, OUTPUT);
  pinMode(PIN_AGUJA, OUTPUT);

  digitalWrite(PIN_LED_READY, LOW);
  digitalWrite(PIN_AGUJA, LOW);

  // * Inicializa la librería de temperatura
  controladorTemp.begin();
  controladorTemp.setConfig(SETPOINT_TEMP, HYSTERESIS_PERCENT);

  // * Inicializa la librería de motor
  motor.begin();

  // * Mensajes de depuración
  Serial.print("Setpoint: ");
  Serial.print(SETPOINT_TEMP);
  Serial.println(" °C");
  Serial.println("Estado actual: INICIO");

  // * --- HABILITAR EL WATCHDOG TIMER ---
  wdt_enable(WDTO_2S);
}

// * === LOOP (Bucle Principal) ===
void loop()
{
  // * TAREA 0: "Alimentar" al perro (Resetear el Watchdog)
  wdt_reset();

  // * TAREA 1: Gestionar todas las entradas físicas
  gestionarEntradas();

  // * TAREA 2: Actualizar el controlador de temperatura
  if (estadoActual != INICIO)
  {
    controladorTemp.update();
  }

  // * TAREA 3: Failsafe del Sensor NTC
  // * Si el sensor falla en cualquier estado que no sea INICIO, forzar reinicio.
  if (estadoActual != INICIO && !controladorTemp.isSensorOK())
  {
    Serial.println("! FALLO SENSOR NTC: Volviendo a INICIO por seguridad.");
    estadoActual = INICIO; // Forza la vuelta al estado INICIO
  }

  // * TAREA 4: (Era TAREA 3) Motor de la Máquina de Estados (FSM)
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
  // * ACCIÓN:
  controladorTemp.setControlActivo(false);
  digitalWrite(PIN_LED_READY, LOW);
  digitalWrite(PIN_AGUJA, LOW);

  // * TRANSICIÓN: (INICIO -> PURGA)
  if (eventos.purgaPresionado) 
  {
    Serial.println("Cambiando estado: INICIO -> PURGA");
    estadoActual = PURGA;
    tempPurgaOk = false;

    // * Preparamos el motor para la purga
    motor.setSpeed(VELOCIDAD_PURGA_US);
    motor.move(VueltasPurga * PASOSPORVUELTA);
  }
}

void gestionarEstadoPurga()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true);
  digitalWrite(PIN_LED_READY, LOW);
  digitalWrite(PIN_AGUJA, LOW);

  // * --- SUB-ESTADO 1: ESPERANDO TEMPERATURA ---
  if (!tempPurgaOk)
  {
    float tempActual = controladorTemp.getTemperaturaC();
    if (tempActual >= SETPOINT_TEMP)
    {
      tempPurgaOk = true;
      Serial.print("* Temp OK. Iniciando purgado.");
    }
  }
  // * --- SUB-ESTADO 2: TEMPERATURA ALCANZADA, ESPERANDO MOTOR ---
  else
  {
    motor.run();

    // * Transición: (PURGA -> READY)
    if (motor.isFinished())
    {
      Serial.println("Cambiando estado: PURGA -> READY (Motor OK)");
      estadoActual = READY;
    }
  }
}

void gestionarEstadoReady()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true);

  if (eventos.pedal1Presionado)
  {
    agujaActiva = !agujaActiva;

    if (agujaActiva)
    {
      digitalWrite(PIN_AGUJA, HIGH);
      Serial.println("Aguja: Solicitud ACTIVADA");
    }
    else
    {
      digitalWrite(PIN_AGUJA, LOW);
      Serial.println("Aguja: Solicitud DESACTIVADA");
    }
  }

  // * Lógica del LED de Ready
  float tempActual = controladorTemp.getTemperaturaC();
  float tempMinima = SETPOINT_TEMP - (SETPOINT_TEMP * (HYSTERESIS_PERCENT / 100.0)); //Bajar temp para evitar oscilaciones
  bool tempOK = (tempActual >= tempMinima);

  if (tempOK && agujaActiva)
  {
    digitalWrite(PIN_LED_READY, HIGH);
  }
  else
  {
    digitalWrite(PIN_LED_READY, LOW);
  }

  // * TRANSICIÓN: (READY -> INYECCION)
  if (eventos.pedal2Presionado)
  {
    if (tempOK && agujaActiva)
    {
      Serial.println("Cambiando estado: READY -> INYECCION");
      estadoActual = INYECCION;
      digitalWrite(PIN_LED_READY, LOW);

      // * Preparamos el motor para la inyección
      long pasosInyeccion = VueltasInyeccion * PASOSPORVUELTA;
      motor.setSpeed(TIEMPODEINYECCION_US / pasosInyeccion); // 9 seg / pasos
      motor.move(pasosInyeccion);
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
      Serial.println(); // Limpiar la línea del monitor
    }
  }
}

void gestionarEstadoInyeccion()
{
  // * ACCIÓN:
  controladorTemp.setControlActivo(true);
  motor.run();
  digitalWrite(PIN_AGUJA, HIGH); 
  digitalWrite(PIN_LED_READY, LOW);

  // * TRANSICIÓN: (INYECCION -> READY)
  if (motor.isFinished())
  {
    Serial.println("Cambiando estado: INYECCION -> READY (Motor OK)");
    estadoActual = READY;
    agujaActiva = false;
    digitalWrite(PIN_AGUJA, LOW);     
  }
}

void gestionarEntradas()
{
  // 1. Resetear banderas de eventos
  eventos.purgaPresionado = false;  
  eventos.pedal1Presionado = false; 
  eventos.pedal2Presionado = false; 

  // 2. Leer Botón de Purga
  bool estadoBtnPurgaActual = digitalRead(PIN_BTN_PURGA);
  if (estadoBtnPurgaActual == LOW && estadoBtnPurgaAnterior == HIGH)
  {
    eventos.purgaPresionado = true; 
  }
  estadoBtnPurgaAnterior = estadoBtnPurgaActual;

  // 3. Leer Pedal 1 (Aguja)
  bool estadoPedal1Actual = digitalRead(PIN_PEDAL_1);
  if (estadoPedal1Actual == LOW && estadoPedal1Anterior == HIGH)
  {
    eventos.pedal1Presionado = true;
  }
  estadoPedal1Anterior = estadoPedal1Actual;

  // 4. Leer Pedal 2 (Inyección)
  bool estadoPedal2Actual = digitalRead(PIN_PEDAL_2);
  if (estadoPedal2Actual == LOW && estadoPedal2Anterior == HIGH)
  {
    eventos.pedal2Presionado = true; 
  }
  estadoPedal2Anterior = estadoPedal2Actual;
}