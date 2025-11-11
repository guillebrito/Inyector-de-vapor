#include <Arduino.h>

/**
 * * Proyecto: Inyectora de Vapor
 * * Placa:     Arduino Uno
 * * Entorno:   PlatformIO (Ubuntu)
 * * Arquitectura: Máquina de Estados (FSM)
 */

// * === 1. Definición de Pines de Entrada ===
// (Usaremos pull-ups internos. El botón/pedal debe conectar el pin a GND)
#define PIN_BTN_PURGA   2
#define PIN_PEDAL_1     3
#define PIN_PEDAL_2     4

// * === 2. Definición de Estados ===
enum EstadoMaquina {
  INICIO,
  PURGA,
  READY,
  INYECCION
};

// * === 3. Variable de Estado Global ===
/**
 * * Almacena el estado actual de la FSM.
 * * Es 'volatile' si planeamos modificarla en Interrupciones (buena práctica).
 * * Inicia en el estado INICIO.
 */
volatile EstadoMaquina estadoActual = INICIO;

// * === 4. Declaración de Funciones de Estado ===
// * Prototipos para mantener el código organizado.
void gestionarEstadoInicio();
void gestionarEstadoPurga();
void gestionarEstadoReady();
void gestionarEstadoInyeccion();

// * === SETUP (Configuración Inicial) ===
void setup() {
  // Inicializamos el monitor serial para depuración
  Serial.begin(115200);
  while (!Serial); // Espera a que el puerto serie esté listo
  
  Serial.println("--- [SISTEMA INYECTORA DE VAPOR: ONLINE] ---");

  // * Configurar pines de entrada (botones/pedales)
  // * INPUT_PULLUP asume que el otro extremo del switch va a GND.
  pinMode(PIN_BTN_PURGA, INPUT_PULLUP);
  pinMode(PIN_PEDAL_1, INPUT_PULLUP);
  pinMode(PIN_PEDAL_2, INPUT_PULLUP);

  // Informar estado inicial
  Serial.println("Estado actual: INICIO");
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
// * Aquí definimos la lógica de ACCIÓN y TRANSICIÓN para cada estado.

void gestionarEstadoInicio() {
  // * ACCIÓN: (Lo que la máquina HACE en este estado)
  // TODO: Definir las acciones de inicialización.

  // * TRANSICIÓN: (Lo que la máquina ESPERA para cambiar de estado)
  // ? ¿Cómo salimos de INICIO? 
  // ? ¿Quizás al presionar 'btn_purga' pasamos a PURGA?
  // ? ¿O quizás debe esperar a que un sensor (ej. temperatura) esté OK para pasar a READY?

}

void gestionarEstadoPurga() {
  // * ACCIÓN:
  // TODO: Implementar la acción de PURGA.

  // * TRANSICIÓN:
  // ? ¿Cómo salimos de PURGA? 
  // ? ¿Al soltar el 'btn_purga'?
  // ? ¿Debe mantenerse presionado 5 segundos antes de pasar a READY?
  // ? ¿Al terminar la purga, volvemos a INICIO o pasamos a READY?
}

void gestionarEstadoReady() {
  // * ACCIÓN:
  // TODO: Implementar la acción de READY.

  // * TRANSICIÓN:
  // ? ¿Cómo salimos de READY para inyectar?
  // ? ¿Al presionar 'pedal_1'?
  // ? ¿Al presionar 'pedal_2'?
  // ? ¿Ambos pedales hacen lo mismo?
}

void gestionarEstadoInyeccion() {
  // * ACCIÓN:
  // TODO: Implementar la acción de INYECCIÓN.

  // * TRANSICIÓN:
  // ? ¿Cómo terminamos la INYECCION?
  // ? ¿Al soltar el pedal (ej. 'pedal_1')?
  // ? ¿Es una inyección temporizada (ej. dura 2 segundos y vuelve a READY)?
  // ? ¿Volvemos a READY o a INICIO? (Asumo que a READY)
}