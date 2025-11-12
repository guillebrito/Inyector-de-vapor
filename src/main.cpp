#include <Arduino.h>
#include <math.h>

/**
 * * Proyecto: Inyectora de Vapor
 * * Descripción: FSM + Lector NTC + Control de Histeresis Parametrizado
 */

// * === 1. Definición de Pines ===
// ... (Sin cambios)
#define PIN_BTN_PURGA 2
#define PIN_PEDAL_1 3
#define PIN_PEDAL_2 4
#define PIN_NTC_TEMP A0
#define PIN_CALEFACTOR 9
// TODO: Definir pines para electroválvulas de PURGA e INYECCION

// * === 2. Definición de Estados FSM ===
// ... (Sin cambios)
enum EstadoMaquina { INICIO, PURGA, READY, INYECCION };

// * === 3. Constantes para NTC y Control ===
// * NTC
#define R_FIJA 1000.0
#define R_NOMINAL 100000.0
#define B_COEFFICIENT 4100.0
#define T_NOMINAL 298.15
#define ADC_RESOLUTION 1023.0

// * -----------------------------------------------------------------
// * ! SECCIÓN MODIFICADA: Control de Temperatura Parametrizado
// * -----------------------------------------------------------------
/**
 * * Define tu Setpoint y el porcentaje de histeresis aquí.
 * * El código calculará los límites automáticamente.
 */
#define SETPOINT_TEMP 200.0     // * Setpoint (Objetivo 200°C)
#define HYSTERESIS_PERCENT 10.0 // * Porcentaje de Histeresis (10%)

/**
 * * --- Variables de control calculadas ---
 * * (No tocar, se calculan solas basadas en los valores de arriba)
 * * HYSTERESIS_VALUE = (200.0 * (10.0 / 100.0)) = 20.0
 */
#define HYSTERESIS_VALUE (SETPOINT_TEMP * (HYSTERESIS_PERCENT / 100.0))
// * Límite inferior de encendido (200 - 20 = 180°C)
#define TEMP_TURN_ON (SETPOINT_TEMP - HYSTERESIS_VALUE)
// * Límite superior de apagado (200 + 20 = 220°C)
#define TEMP_TURN_OFF (SETPOINT_TEMP + HYSTERESIS_VALUE)
// * -----------------------------------------------------------------

// * === 4. Variables Globales ===
// ... (Sin cambios)
volatile EstadoMaquina estadoActual = INICIO;
unsigned long tiempoInicioPurga = 0;
unsigned long tiempoInicioInyeccion = 0;
bool estadoBtnPurgaAnterior = HIGH;
bool estadoPedal2Anterior = HIGH;
unsigned long tiempoLecturaTempAnterior = 0;
volatile float temperaturaActual_C = 0.0;
bool purgaTempAlcanzada = false;

// * === 5. Declaración de Funciones ===
// ... (Sin cambios)
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();
void actualizarTemperatura();
void gestionarControlCalefactor();

// * === SETUP (Configuración Inicial) ===
void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  Serial.println("--- [SISTEMA INYECTORA DE VAPOR: ONLINE] ---");

  // Pines (Sin cambios)
  pinMode(PIN_BTN_PURGA, INPUT_PULLUP);
  pinMode(PIN_PEDAL_1, INPUT_PULLUP);
  pinMode(PIN_PEDAL_2, INPUT_PULLUP);
  pinMode(PIN_NTC_TEMP, INPUT);
  pinMode(PIN_CALEFACTOR, OUTPUT);
  digitalWrite(PIN_CALEFACTOR, LOW);

  actualizarTemperatura();
  Serial.print("Temperatura inicial: ");
  Serial.print(temperaturaActual_C);
  Serial.println(" °C");

  // * Mensajes de depuración actualizados
  Serial.print("Setpoint: ");
  Serial.print(SETPOINT_TEMP);
  Serial.println(" °C");
  Serial.print("Banda Histeresis (ON/OFF): ");
  Serial.print(TEMP_TURN_ON);
  Serial.print("... ");
  Serial.print(TEMP_TURN_OFF);
  Serial.println(" °C");

  Serial.println("Estado actual: INICIO");
}

// * === LOOP (Bucle Principal) ===
// ... (Sin cambios)
void loop() {

  // * TAREA 1: Monitoreo de Temperatura (Cada 1 segundo)
  if (millis() - tiempoLecturaTempAnterior >= 1000) {
    tiempoLecturaTempAnterior = millis();
    actualizarTemperatura();
  }

  // * TAREA 2: Control de Calefactor (Continuo)
  if (estadoActual != INICIO) {
    gestionarControlCalefactor();
  } else {
    digitalWrite(PIN_CALEFACTOR, LOW);
  }

  // * TAREA 3: Motor de la Máquina de Estados (FSM)
  switch (estadoActual) {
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

// * === 6. Implementación Lector NTC ===
// ... (Sin cambios)
void actualizarTemperatura() {
  int lecturaADC = analogRead(PIN_NTC_TEMP);
  if (lecturaADC < 1 || lecturaADC >= 1023) {
    Serial.println("! Error NTC: Sensor desconectado o en corto.");
    return;
  }
  float R_ntc = R_FIJA * (ADC_RESOLUTION / (float)lecturaADC - 1.0);
  float steinhart =
      1.0 / ((1.0 / T_NOMINAL) + (log(R_ntc / R_NOMINAL) / B_COEFFICIENT));
  temperaturaActual_C = steinhart - 273.15;

  Serial.print("-> Temp: ");
  Serial.print(temperaturaActual_C);
  Serial.println(" C");
}

// * === 7. Implementación Control de Histeresis ===
/**
 * * Esta función ahora usa los nuevos límites (180/220)
 * * sin necesidad de ser modificada.
 */
void gestionarControlCalefactor() {
  // * Lógica de Histeresis
  if (temperaturaActual_C < TEMP_TURN_ON) {          // * < 180°C
    digitalWrite(PIN_CALEFACTOR, HIGH);              // * Encender calefactor
  } else if (temperaturaActual_C >= TEMP_TURN_OFF) { // * >= 220°C
    digitalWrite(PIN_CALEFACTOR, LOW);               // * Apagar calefactor
  }
  // * Si T° está entre 180°C y 220°C, no hace nada (mantiene estado)
}

// * === 8. Implementación de Funciones de Estado (FSM) ===

// ... (Sin cambios en gestionarEstadoInicio)
void gestionarEstadoInicio() {
  // * ACCIÓN: (Calefactor APAGADO, gestionado en loop)

  // * TRANSICIÓN: (INICIO -> PURGA)
  bool estadoBtnPurgaActual = digitalRead(PIN_BTN_PURGA);
  if (estadoBtnPurgaActual == LOW && estadoBtnPurgaAnterior == HIGH) {
    Serial.println("Cambiando estado: INICIO -> PURGA");
    Serial.println("* Control de calefactor ACTIVADO.");
    Serial.print("* Esperando T° >= ");
    Serial.print(SETPOINT_TEMP);
    Serial.println("C para iniciar timer...");

    estadoActual = PURGA;
    purgaTempAlcanzada = false;
    // TODO: Activar la electroválvula de PURGA.
  }
  estadoBtnPurgaAnterior = estadoBtnPurgaActual;
}

/**
 * * Esta función ahora usa los nuevos límites (200 y 180)
 * * sin necesidad de ser modificada.
 */
void gestionarEstadoPurga() {
  // * ACCIÓN:
  // (Control de calefactor activo)
  // TODO: Mantener electroválvula de PURGA activa.

  // * --- SUB-ESTADO 1: ESPERANDO TEMPERATURA ---
  if (!purgaTempAlcanzada) {
    if (temperaturaActual_C >= SETPOINT_TEMP) { // * >= 200°C
      // * ¡Temperatura alcanzada por primera vez!
      purgaTempAlcanzada = true;
      tiempoInicioPurga = millis();
      Serial.print("* Temp OK (>= ");
      Serial.print(SETPOINT_TEMP);
      Serial.println("C). Iniciando timer 10s.");
    }
  }
  // * --- SUB-ESTADO 2: TEMPERATURA ALCANZADA, ESPERANDO TIMER ---
  else {
    bool timerOK = (millis() - tiempoInicioPurga >= 10000); // 10s
    bool tempOK =
        (temperaturaActual_C >= TEMP_TURN_ON); // * Seguridad: T° > 180°C

    // * Comprobar si el timer terminó Y la T° sigue estable
    if (timerOK && tempOK) {
      Serial.println("Cambiando estado: PURGA -> READY (Timer y Temp OK)");
      estadoActual = READY;
      // TODO: Desactivar la electroválvula de PURGA.
      // TODO: Activar el indicador de READY (ej. un LED verde).
    }
    // * Comprobar si la temperatura cayó durante el conteo
    else if (!tempOK) {
      Serial.print("! ADVERTENCIA: T° cayó (< ");
      Serial.print(TEMP_TURN_ON);
      Serial.println("C) durante el timer de purga.");
      Serial.println("* Reiniciando espera de T°...");
      purgaTempAlcanzada = false; // * Resetea la bandera
    }
  }
}

/**
 * * Esta función ahora usa el nuevo límite (180)
 * * sin necesidad de ser modificada.
 */
void gestionarEstadoReady() {
  // * ACCIÓN:
  // (Control de calefactor activo)
  // TODO: Mantener indicador READY encendido.

  // * TRANSICIÓN: (READY -> INYECCION)
  bool estadoPedal2Actual = digitalRead(PIN_PEDAL_2);
  bool tempOK =
      (temperaturaActual_C >= TEMP_TURN_ON); // * Seguridad: T° > 180°C

  if (estadoPedal2Actual == LOW && estadoPedal2Anterior == HIGH) {
    if (tempOK) {
      Serial.println("Cambiando estado: READY -> INYECCION");
      estadoActual = INYECCION;
      tiempoInicioInyeccion = millis();
      // TODO: Desactivar el indicador de READY.
      // TODO: Activar la electroválvula de INYECCION.
    } else {
      Serial.print("! ADVERTENCIA: Inyección NO permitida. T° < ");
      Serial.print(TEMP_TURN_ON);
      Serial.println("C.");
    }
  }
  estadoPedal2Anterior = estadoPedal2Actual;
}

// ... (Sin cambios en gestionarEstadoInyeccion)
void gestionarEstadoInyeccion() {
  // * ACCIÓN:
  // (Control de calefactor activo)
  // TODO: Mantener electroválvula de INYECCION activa.

  // * TRANSICIÓN: (INYECCION -> READY)
  if (millis() - tiempoInicioInyeccion >= 9000) { // 9 segundos
    Serial.println("Cambiando estado: INYECCION -> READY (Timer 9s OK)");
    estadoActual = READY;
    // TODO: Desactivar la electroválvula de INYECCION.
    // TODO: Activar el indicador de READY.
  }
}