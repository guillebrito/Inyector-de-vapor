#include <Arduino.h>
#include <math.h> // * Necesario para la función log() (logaritmo natural)

/**
 * * Proyecto: Inyectora de Vapor
 * * Placa:     Arduino Uno
 * * Entorno:   PlatformIO (Ubuntu)
 * * Arquitectura: Máquina de Estados (FSM) + Lector NTC Concurrente
 */

// * === 1. Definición de Pines ===
// * Entradas Digitales
#define PIN_BTN_PURGA 2
#define PIN_PEDAL_1 3
#define PIN_PEDAL_2 4
// * Entradas Analógicas
#define PIN_NTC_TEMP A0

// * === 2. Definición de Estados FSM ===
enum EstadoMaquina { INICIO, PURGA, READY, INYECCION };

// * === 3. Constantes para Cálculo de NTC ===
/**
 * * Resistencia fija (R_Fija) usada en el divisor de voltaje.
 * ! CRÍTICO: ¡Has confirmado que usas 1k Ohm (1000)!
 */
#define R_FIJA 1000.0

#define R_NOMINAL 100000.0    // Resistencia del NTC a 25°C (100k)
#define B_COEFFICIENT 4100.0  // Coeficiente Beta (típico para NTC 104)
#define T_NOMINAL 298.15      // Temperatura nominal en Kelvin (25°C + 273.15)
#define ADC_RESOLUTION 1023.0 // Resolución del ADC del Arduino Uno

// * === 4. Variables Globales ===
volatile EstadoMaquina estadoActual = INICIO;

// * Variables para temporizadores FSM
unsigned long tiempoInicioPurga = 0;
unsigned long tiempoInicioInyeccion = 0;

// * Variables para detección de flancos (Botones)
bool estadoBtnPurgaAnterior = HIGH;
bool estadoPedal2Anterior = HIGH;

// * Variables para el lector de Temperatura
unsigned long tiempoLecturaTempAnterior = 0; // Temporizador para el NTC
volatile float temperaturaActual_C = 0.0;    // Almacena la temp. actual

// * === 5. Declaración de Funciones ===
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();
void actualizarTemperatura(); // * NUEVA función para leer el NTC

// * === SETUP (Configuración Inicial) ===
void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  Serial.println("--- [SISTEMA INYECTORA DE VAPOR: ONLINE] ---");

  // Entradas Digitales (Botones/Pedales)
  pinMode(PIN_BTN_PURGA, INPUT_PULLUP);
  pinMode(PIN_PEDAL_1, INPUT_PULLUP);
  pinMode(PIN_PEDAL_2, INPUT_PULLUP);

  // Entrada Analógica (NTC)
  pinMode(PIN_NTC_TEMP, INPUT);

  // Realizar una primera lectura de temperatura
  actualizarTemperatura();
  Serial.print("Temperatura inicial: ");
  Serial.print(temperaturaActual_C);
  Serial.println(" °C");

  Serial.println("Estado actual: INICIO");
  // TODO: Asegurarse de que todos los actuadores (relés) comiencen APAGADOS.
}

// * === LOOP (Bucle Principal) ===
void loop() {

  // * TAREA 1: Monitoreo de Temperatura (Cada 1 segundo)
  // * Este bloque es NO bloqueante y corre en paralelo a la FSM
  if (millis() - tiempoLecturaTempAnterior >= 1000) {
    tiempoLecturaTempAnterior = millis(); // Reinicia el temporizador de 1s
    actualizarTemperatura();
  }

  // * TAREA 2: Motor de la Máquina de Estados (FSM)
  // * Este switch se ejecuta miles de veces por segundo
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

// * === 6. Implementación Lector NTC ===

void actualizarTemperatura() {
  int lecturaADC = analogRead(PIN_NTC_TEMP);

  // * Protección contra lecturas inválidas (evita división por cero)
  if (lecturaADC < 1 || lecturaADC >= 1023) {
    Serial.println("! Error NTC: Lectura fuera de rango (abierto o corto?)");
    // ? ¿Qué hacemos si el sensor falla? ¿Pasamos a un estado de FALLO?
    // ? Por ahora, solo evitamos el cálculo y mantenemos la última T° válida.
    return;
  }

  // * 1. Calcular Resistencia NTC
  float R_ntc = R_FIJA * (ADC_RESOLUTION / (float)lecturaADC - 1.0);

  // * 2. Calcular Temperatura en Kelvin (Ecuación Beta)
  float steinhart;
  steinhart = R_ntc / R_NOMINAL;  // (R/R0)
  steinhart = log(steinhart);     // ln(R/R0)
  steinhart /= B_COEFFICIENT;     // 1/B * ln(R/R0)
  steinhart += (1.0 / T_NOMINAL); // 1/T0 + 1/B * ln(R/R0)
  steinhart = 1.0 / steinhart;    // T (en Kelvin)

  // * 3. Convertir a Celsius y actualizar variable global
  temperaturaActual_C = steinhart - 273.15;

  // * Imprimir la nueva temperatura (solo para depuración)
  Serial.print("-> Temp: ");
  Serial.print(temperaturaActual_C);
  Serial.println(" C");
}

// * === 7. Implementación de Funciones de Estado (FSM) ===

void gestionarEstadoInicio() {
  // * ACCIÓN:
  // TODO: Asegurar que actuadores estén apagados.

  // * TRANSICIÓN: (INICIO -> PURGA)
  bool estadoBtnPurgaActual = digitalRead(PIN_BTN_PURGA);
  if (estadoBtnPurgaActual == LOW && estadoBtnPurgaAnterior == HIGH) {
    Serial.println("Cambiando estado: INICIO -> PURGA");
    estadoActual = PURGA;
    tiempoInicioPurga = millis();
    // TODO: Activar la electroválvula de PURGA.
  }
  estadoBtnPurgaAnterior = estadoBtnPurgaActual;
}

void gestionarEstadoPurga() {
  // * ACCIÓN: (Mantener electroválvula de PURGA activa)

  // * TRANSICIÓN: (PURGA -> READY)
  if (millis() - tiempoInicioPurga >= 10000) { // 10 segundos
    Serial.println("Cambiando estado: PURGA -> READY (Timer 10s OK)");
    estadoActual = READY;
    // TODO: Desactivar la electroválvula de PURGA.
    // TODO: Activar el indicador de READY (ej. un LED verde).
  }
}

void gestionarEstadoReady() {
  // * ACCIÓN:
  // TODO: Mantener indicador READY encendido.
  // ? Aquí es donde podríamos agregar la lógica de control de T°
  // ? (Ej: if (temperaturaActual_C < 195) { activarCalefactor(); } )

  // * TRANSICIÓN: (READY -> INYECCION)
  bool estadoPedal2Actual = digitalRead(PIN_PEDAL_2);
  if (estadoPedal2Actual == LOW && estadoPedal2Anterior == HIGH) {
    Serial.println("Cambiando estado: READY -> INYECCION");
    estadoActual = INYECCION;
    tiempoInicioInyeccion = millis();
    // TODO: Desactivar el indicador de READY.
    // TODO: Activar la electroválvula de INYECCION.
  }
  estadoPedal2Anterior = estadoPedal2Actual;
}

void gestionarEstadoInyeccion() {
  // * ACCIÓN: (Mantener electroválvula de INYECCION activa)

  // * TRANSICIÓN: (INYECCION -> READY)
  if (millis() - tiempoInicioInyeccion >= 9000) { // 9 segundos
    Serial.println("Cambiando estado: INYECCION -> READY (Timer 9s OK)");
    estadoActual = READY;
    // TODO: Desactivar la electroválvula de INYECCION.
    // TODO: Activar el indicador de READY.
  }
}