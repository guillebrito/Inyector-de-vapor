#include <Arduino.h>

/**
 * * Proyecto: Inyectora de Vapor
 * * Placa:     Arduino Uno
 * * Entorno:   PlatformIO (Ubuntu)
 * * Arquitectura: Máquina de Estados (FSM)
 */

// * === 1. Definición de Pines de Entrada ===
#define PIN_BTN_PURGA 2
#define PIN_PEDAL_1 3 // ? (Sin usar por ahora)
#define PIN_PEDAL_2 4

// * === 2. Definición de Estados ===
enum EstadoMaquina { INICIO, PURGA, READY, INYECCION };

// * === 3. Variables Globales ===
volatile EstadoMaquina estadoActual = INICIO;

// * Variables para temporizadores no bloqueantes (millis)
unsigned long tiempoInicioPurga = 0;
unsigned long tiempoInicioInyeccion = 0;

// * Variables para detección de flancos (antirrebote)
// * Guardan el estado del botón en el ciclo anterior.
bool estadoBtnPurgaAnterior = HIGH; // Asumimos HIGH (suelto) por INPUT_PULLUP
bool estadoPedal2Anterior = HIGH;

// * === 4. Declaración de Funciones de Estado ===
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();

// * === SETUP (Configuración Inicial) ===
void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  Serial.println("--- [SISTEMA INYECTORA DE VAPOR: ONLINE] ---");

  pinMode(PIN_BTN_PURGA, INPUT_PULLUP);
  pinMode(PIN_PEDAL_1, INPUT_PULLUP);
  pinMode(PIN_PEDAL_2, INPUT_PULLUP);

  Serial.println("Estado actual: INICIO");
  // TODO: Asegurarse de que todos los actuadores (relés) comiencen APAGADOS.
}

// * === LOOP (Bucle Principal / Motor FSM) ===
void loop() {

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
    //! Error: Estado desconocido o no manejado.
    Serial.println("! ESTADO INVALIDO. Reiniciando a INICIO.");
    estadoActual = INICIO;
    break;
  }
}

// * === 5. Implementación de Funciones de Estado ===

void gestionarEstadoInicio() {
  // * ACCIÓN:
  // (En INICIO, no hacemos nada, solo esperamos)
  // TODO: Asegurar que actuadores estén apagados.

  // * TRANSICIÓN: (INICIO -> PURGA)
  bool estadoBtnPurgaActual = digitalRead(PIN_BTN_PURGA);

  // * Detectar FLANCO DESCENDENTE (cuando se presiona el botón)
  if (estadoBtnPurgaActual == LOW && estadoBtnPurgaAnterior == HIGH) {
    Serial.println("Cambiando estado: INICIO -> PURGA");
    estadoActual = PURGA;

    // * ¡IMPORTANTE! Iniciar el temporizador de 10s AHORA
    tiempoInicioPurga = millis();

    // TODO: Activar la electroválvula de PURGA.
  }

  // Actualizar el estado anterior para el próximo ciclo
  estadoBtnPurgaAnterior = estadoBtnPurgaActual;
}

void gestionarEstadoPurga() {
  // * ACCIÓN:
  // (La acción de purga (activar relé) ya se hizo en la transición anterior)
  // (Se mantiene activa mientras estemos en este estado)

  // * TRANSICIÓN: (PURGA -> READY)
  // * Comprobar si han pasado 10 segundos (10000 ms)
  if (millis() - tiempoInicioPurga >= 10000) {
    Serial.println("Cambiando estado: PURGA -> READY (Timer 10s OK)");
    estadoActual = READY;

    // TODO: Desactivar la electroválvula de PURGA.
    // TODO: Activar el indicador de READY (ej. un LED verde).
  }
}

void gestionarEstadoReady() {
  // * ACCIÓN:
  // (Mantener el indicador READY encendido)

  // * TRANSICIÓN: (READY -> INYECCION)
  bool estadoPedal2Actual = digitalRead(PIN_PEDAL_2);

  // * Detectar FLANCO DESCENDENTE (cuando se presiona el pedal)
  if (estadoPedal2Actual == LOW && estadoPedal2Anterior == HIGH) {
    Serial.println("Cambiando estado: READY -> INYECCION");
    estadoActual = INYECCION;

    // * ¡IMPORTANTE! Iniciar el temporizador de 9s AHORA
    tiempoInicioInyeccion = millis();

    // TODO: Desactivar el indicador de READY.
    // TODO: Activar la electroválvula de INYECCION.
  }

  // Actualizar el estado anterior para el próximo ciclo
  estadoPedal2Anterior = estadoPedal2Actual;
}

void gestionarEstadoInyeccion() {
  // * ACCIÓN:
  // (Mantener la electroválvula de INYECCION activa)

  // * TRANSICIÓN: (INYECCION -> READY)
  // * Comprobar si han pasado 9 segundos (9000 ms)
  if (millis() - tiempoInicioInyeccion >= 9000) {
    Serial.println("Cambiando estado: INYECCION -> READY (Timer 9s OK)");
    estadoActual = READY;

    // TODO: Desactivar la electroválvula de INYECCION.
    // TODO: Activar el indicador de READY.
  }
}