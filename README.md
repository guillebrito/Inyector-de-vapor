# ♨️ Proyecto: Inyectora de Vapor (Controlador FSM)

Este repositorio contiene el firmware para un controlador de máquina de inyección de vapor, basado en un **Arduino Uno**. El sistema opera mediante una **Máquina de Estados Finitos (FSM)** no bloqueante y gestiona el control preciso de temperatura y la dosificación de material mediante un motor paso a paso.

El firmware está diseñado para ser robusto, incluyendo características de seguridad críticas como un **Watchdog Timer (WDT)** y un **Failsafe de Sensor NTC** para prevenir sobrecalentamiento.

## ✨ Características Principales

* **Arquitectura FSM:** Lógica de estados (`INICIO`, `PURGA`, `READY`, `INYECCION`) clara y no bloqueante.
* **Diseño Modular:** El código está encapsulado en librerías locales (`ctrltemp` y `ctrlmpap`) para facilitar el mantenimiento.
* **Control de Temperatura:** Control de histéresis preciso implementado en la librería `ctrltemp`.
* **Control de Dosificación:** Control no bloqueante de un motor paso a paso 28BYJ-48 (`ctrlmpap`) para ciclos de purga e inyección.
* **Gestión de Entradas:** Entradas de usuario (botones/pedales) centralizadas y gestionadas por detección de flancos.
* **Seguridad:**
    * **Watchdog Timer (WDT):** Reinicia el sistema automáticamente si el `loop()` principal se cuelga.
    * **Failsafe de Sensor NTC:** Detecta si el termistor se desconecta o cortocircuita y fuerza un retorno al estado `INICIO` para apagar el calefactor.

## 🔩 Hardware Requerido

* Arduino Uno
* Calefactor de cartucho (ej. 12V 40W)
* **Módulo MOSFET o Relé** para controlar el calefactor (el pin 5 no puede manejar 40W directamente).
* Termistor NTC 100kΩ (B=4100)
* Resistencia de 1kΩ (para el divisor de voltaje del NTC)
* Motor Paso a Paso 28BYJ-48 con su driver ULN2003
* 3x Botones o Pedales (para Purga, Aguja e Inyección)
* 1x LED (Indicador de "Ready")
* 1x Actuador para la "Aguja" (controlado por el pin 6)

## 🔌 Conexiones (Pinout)

| Pin (Arduino) | Componente | Propósito |
| :--- | :--- | :--- |
| **A0** | Divisor de Voltaje NTC | Sensor de Temperatura |
| **2** | Botón/Pedal Purga | Iniciar ciclo de Purga |
| **3** | Pedal 1 (Aguja) | Activar/Desactivar Aguja |
| **4** | Pedal 2 (Inyección) | Iniciar ciclo de Inyección |
| **5** | MOSFET / Relé Calefactor | **Salida (PWM)** Control Calefactor |
| **6** | Actuador Aguja | **Salida** Control Aguja |
| **7** | LED "Ready" | **Salida** Indicador de Listo |
| **8** | Driver ULN2003 (IN1) | Motor PaP |
| **9** | Driver ULN2003 (IN2) | Motor PaP |
| **10** | Driver ULN2003 (IN3) | Motor PaP |
| **11** | Driver ULN2003 (IN4) | Motor PaP |

## ⚙️ Lógica de Funcionamiento (FSM)

El sistema opera en cuatro estados principales:

1.  **`INICIO`**:
    * **Acción:** Estado de reposo. Todo está apagado (Calefactor, Motor, Aguja, LED Ready).
    * **Transición:** Al presionar `PIN_BTN_PURGA`, se cargan los pasos de purga en el motor y se pasa al estado `PURGA`.

2.  **`PURGA`**:
    * **Acción:** El calefactor se activa. La aguja y el LED Ready permanecen apagados.
    * **Lógica:** Espera a que la temperatura alcance `SETPOINT_TEMP`.
    * **Transición:** Una vez alcanzada la temperatura, ejecuta el ciclo del motor (`motor.run()`) para las `VueltasPurga` definidas. Al terminar el motor, pasa a `READY`.

3.  **`READY`**:
    * **Acción:** Mantiene el calefactor activo. El usuario puede presionar `PIN_PEDAL_1` para activar/desactivar la aguja (modo *toggle*).
    * **Lógica (LED):** El `PIN_LED_READY` solo se enciende si se cumplen **dos** condiciones: la temperatura es estable (`tempOK`) Y la aguja ha sido activada (`agujaActiva`).
    * **Transición:** Al presionar `PIN_PEDAL_2`, si `tempOK` y `agujaActiva` son `true`, se cargan los pasos de inyección y se pasa a `INYECCION`.

4.  **`INYECCION`**:
    * **Acción:** Mantiene el calefactor activo, fuerza la aguja a `HIGH` (anulando el *toggle*) y ejecuta el ciclo del motor (`motor.run()`) para las `VueltasInyeccion`.
    * **Transición:** Cuando el motor termina su movimiento (`motor.isFinished()`), el sistema resetea la aguja a `LOW` y vuelve al estado `READY`.

## 📂 Estructura del Código

El proyecto está organizado de la siguiente manera (para PlatformIO):

* `Proyecto/`
    * `include/`
    * `lib/`
        * `ctrltemp/` (Librería para control de NTC y Calefactor)
            * `ctrltemp.h`
            * `ctrltemp.cpp`
        * `ctrlmpap/` (Librería para control no bloqueante del motor PaP)
            * `ctrlmpap.h`
            * `ctrlmpap.cpp`
    * `src/`
        * `main.cpp` (Contiene la FSM principal, lógica de estados y gestión de entradas)
    * `platformio.ini`

## 🚀 Instalación y Uso

### PlatformIO (Recomendado)

1.  Clona este repositorio.
2.  Abre el proyecto con VSCode y la extensión PlatformIO.
3.  Conecta tu Arduino Uno.
4.  Compile y sube el código ( `platformio run -t upload` ).

### Arduino IDE

1.  Crea un nuevo sketch llamado `InyectoraDeVapor`.
2.  Abre el archivo `src/main.cpp` (de este proyecto) y copia todo su contenido en tu archivo `InyectoraDeVapor.ino`.
3.  **Importante:** En el archivo `.ino`, borra la línea `#include <Arduino.h>` (el IDE la añade solo).
4.  **Importante:** En el archivo `.ino`, borra toda la **Sección 6 (Declaración de Funciones FSM)** (el IDE genera los prototipos automáticamente).
5.  En el IDE de Arduino, crea 4 pestañas nuevas (usando `Ctrl+Shift+N` o el menú de pestañas):
    * `ctrltemp.h`
    * `ctrltemp.cpp`
    * `ctrlmpap.h`
    * `ctrlmpap.cpp`
6.  Copia el contenido de los archivos correspondientes de la carpeta `lib/` de este proyecto en cada una de esas pestañas.
7.  Verifica y sube. La librería `<avr/wdt.h>` es parte del "core" de Arduino y no necesita instalación.
