#include "ctrltemp.h"

// * === Implementación del Constructor ===
CtrlTemp::CtrlTemp(int pinNTC, int pinCalefactor)
{
    // * Almacena los pines
    _pinNTC = pinNTC;
    _pinCalefactor = pinCalefactor;

    // * Inicializa variables
    _tempActualC = 0.0;
    _controlActivo = false;
    _tiempoLecturaAnterior = 0;
    _setpoint = 200.0; // Valor por defecto
    _tempTurnOn = 180.0;
    _tempTurnOff = 220.0;
    _sensorOK = true; // * (Idea A) Asumimos que el sensor está OK al iniciar
}

// * === Implementación de begin() ===
void CtrlTemp::begin()
{
    pinMode(_pinNTC, INPUT);
    pinMode(_pinCalefactor, OUTPUT);
    digitalWrite(_pinCalefactor, LOW);

    // * Realiza una primera lectura para no empezar en 0
    _actualizarTemperatura();
}

// * === Implementación de setConfig() ===
void CtrlTemp::setConfig(float setpoint, float porcentajeHist)
{
    _setpoint = setpoint;
    float histValue = _setpoint * (porcentajeHist / 100.0);
    _tempTurnOn = _setpoint - histValue;
    _tempTurnOff = _setpoint + histValue;
}

// * === Implementación de setControlActivo() ===
void CtrlTemp::setControlActivo(bool activo)
{
    _controlActivo = activo;

    // * Seguridad: si se desactiva, apagar el calefactor
    if (!_controlActivo)
    {
        digitalWrite(_pinCalefactor, LOW);
    }
}

// * === Implementación de getTemperaturaC() ===
float CtrlTemp::getTemperaturaC()
{
    return _tempActualC;
}

/**
 * * ¡NUEVO! (Idea A)
 * * Devuelve el estado de salud del sensor.
 */
bool CtrlTemp::isSensorOK()
{
    return _sensorOK;
}


// * === Implementación de update() ===
void CtrlTemp::update()
{
    // * TAREA 1: Monitoreo de Temperatura (Cada 100 ms)
    // ! NOTA: Tu código original decía 1000ms aquí, lo he mantenido.
    // ! Si querías 100ms, cambia 1000 por 100.
    if (millis() - _tiempoLecturaAnterior >= 1000)
    {
        _tiempoLecturaAnterior = millis();
        _actualizarTemperatura();
    }

    // * TAREA 2: Control de Calefactor (Continuo)
    _gestionarControlCalefactor();
}

// * === Implementación de Funciones Privadas ===

/**
 * * ¡MODIFICADO! (Idea A)
 * * Ahora comprueba un rango ADC más seguro y actualiza la bandera _sensorOK.
 */
void CtrlTemp::_actualizarTemperatura()
{
    int lecturaADC = analogRead(_pinNTC);
    
    // * (Idea A) Comprueba si la lectura está fuera de rango (corto o abierto)
    if (lecturaADC < 1 || lecturaADC > 1000) //10 - 1020 para evitar valores extremos
    {
        Serial.println("! Error NTC: Sensor desconectado o en corto.");
        _sensorOK = false; // * Actualiza la bandera de fallo
        // (Mantiene la última lectura válida)
        return;
    }

    _sensorOK = true; // * Si la lectura es válida, marca como OK

    float R_ntc = R_FIJA * (ADC_RESOLUTION / (float)lecturaADC - 1.0);
    float steinhart =
        1.0 / ((1.0 / T_NOMINAL) + (log(R_ntc / R_NOMINAL) / B_COEFFICIENT));
    _tempActualC = steinhart - 273.15;

    Serial.print("-> Temp: ");
    Serial.print(_tempActualC);
    Serial.println(" C");
}

/**
 * * ¡MODIFICADO! (Idea A)
 * * Ahora se apaga si el control está inactivo O si el sensor ha fallado.
 */
void CtrlTemp::_gestionarControlCalefactor()
{
    // * Si el control está desactivado O EL SENSOR FALLÓ, apagar y salir
    if (!_controlActivo || !_sensorOK)
    {
        digitalWrite(_pinCalefactor, LOW); // * Seguridad Failsafe
        return;
    }

    // * Lógica de Histeresis
    if (_tempActualC < _tempTurnOn)
    {
        digitalWrite(_pinCalefactor, HIGH); // * Encender calefactor
    }
    else if (_tempActualC >= _tempTurnOff)
    {
        digitalWrite(_pinCalefactor, LOW); // * Apagar calefactor
    }
}