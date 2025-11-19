#include "ctrlmpap.h"

// * Define la secuencia de medio paso (8 pasos)
const int CtrlMPAP::_pasoSecuencia[8][4] = {
    {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}};

CtrlMPAP::CtrlMPAP(int pin1, int pin2, int pin3, int pin4)
{
    // Almacena los pines
    _pin1 = pin1;
    _pin2 = pin2;
    _pin3 = pin3;
    _pin4 = pin4;
}

void CtrlMPAP::begin()
{
    // Configura los pines como salida
    pinMode(_pin1, OUTPUT);
    pinMode(_pin2, OUTPUT);
    pinMode(_pin3, OUTPUT);
    pinMode(_pin4, OUTPUT);

    // Inicializa el estado
    _pasosRestantes = 0;
    _intervaloPaso_us = 1000; // Velocidad por defecto
    _tiempoUltimoPaso_us = 0;
    _steps = 0;
    _direction = true; // Dirección por defecto
}

/**
 * * Esta es la función principal del driver no bloqueante.
 * * Llama a esta función en cada loop().
 */
void CtrlMPAP::run()
{
    // 1. Si no hay pasos que mover, no hacer nada.
    if (_pasosRestantes <= 0)
    {
        return;
    }

    // 2. Verificar si ya pasó el tiempo para el siguiente paso
    if (micros() - _tiempoUltimoPaso_us >= _intervaloPaso_us)
    {
        _tiempoUltimoPaso_us = micros(); // Reiniciar el temporizador
        _stepper();                      // Dar un paso
        _pasosRestantes--;               // Decrementar los pasos pendientes
        if (_pasosRestantes <= 0)
        {
            digitalWrite(_pin1, LOW); // Apagar motor en reposo
            digitalWrite(_pin2, LOW);
            digitalWrite(_pin3, LOW);
            digitalWrite(_pin4, LOW);
            return;
        }
    }
}

// --- API Pública ---

/**
 * * Carga el número de pasos que el motor debe mover.
 * * La función run() se encargará de ejecutarlos.
 */
void CtrlMPAP::move(long numPasos)
{
    _pasosRestantes = numPasos;
}

/**
 * * Ajusta el tiempo entre pasos (velocidad).
 */
void CtrlMPAP::setSpeed(unsigned long intervalo_us)
{
    _intervaloPaso_us = intervalo_us;
}

/**
 * * Le informa a la FSM si el motor terminó su tarea.
 */
bool CtrlMPAP::isFinished()
{
    return (_pasosRestantes <= 0);
}

// --- Funciones Privadas del Driver ---

/**
 * * Escribe la secuencia de paso actual en los pines de salida.
 */
void CtrlMPAP::_stepper()
{
    digitalWrite(_pin1, _pasoSecuencia[_steps][0]);
    digitalWrite(_pin2, _pasoSecuencia[_steps][1]);
    digitalWrite(_pin3, _pasoSecuencia[_steps][2]);
    digitalWrite(_pin4, _pasoSecuencia[_steps][3]);
    _setDirection();
}

/**
 * * Avanza el índice de la secuencia de pasos.
 */
void CtrlMPAP::_setDirection()
{
    if (_direction)
        _steps++;
    else
        _steps--;

    _steps = (_steps + 8) % 8; // Mantiene el índice entre 0 y 7
}