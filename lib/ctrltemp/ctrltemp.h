#ifndef CTRLTEMP_H
#define CTRLTEMP_H

#include <Arduino.h>
#include <math.h>

/**
 * * Clase CtrlTemp
 * * Encapsula toda la lógica para leer un NTC y controlar
 * * un calefactor mediante histeresis.
 */
class CtrlTemp
{
public:
    /**
     * * Constructor
     * * @param pinNTC Pin analógico donde está el NTC
     * * @param pinCalefactor Pin digital que controla el relé/MOSFET del calefactor
     */
    CtrlTemp(int pinNTC, int pinCalefactor);

    /**
     * * Inicializa los pines
     */
    void begin();

    /**
     * * Configura los parámetros de control
     * * @param setpoint Temp. objetivo (ej. 200.0)
     * * @param porcentajeHist Porcentaje de histeresis (ej. 10.0)
     */
    void setConfig(float setpoint, float porcentajeHist);

    /**
     * * Activa o desactiva el control del calefactor
     * * @param activo true para encender, false para apagar
     */
    void setControlActivo(bool activo);

    /**
     * * Debe ser llamado en CADA ciclo del loop() principal.
     * * Gestiona el timer de lectura y el control del calefactor.
     */
    void update();

    /**
     * * Devuelve la última temperatura leída
     * * @return Temperatura en °C
     */
    float getTemperaturaC();

    /**
     * * ¡NUEVO! (Idea A)
     * * Comprueba si la última lectura del sensor fue válida.
     * * @return true si el sensor está OK, false si falló (abierto/corto).
     */
    bool isSensorOK();

private:
    // * Pines
    int _pinNTC;
    int _pinCalefactor;

    // * Variables de estado
    float _tempActualC;
    bool _controlActivo;
    unsigned long _tiempoLecturaAnterior;

    // * ¡NUEVO! (Idea A) - Bandera de estado del sensor
    bool _sensorOK;

    // * Constantes del NTC (privadas)
    const float R_FIJA = 1000.0;
    const float R_NOMINAL = 100000.0;
    const float B_COEFFICIENT = 4100.0;
    const float T_NOMINAL = 298.15;
    const float ADC_RESOLUTION = 1023.0;

    // * Parámetros de control
    float _setpoint;
    float _tempTurnOn;
    float _tempTurnOff;

    // * Funciones de ayuda (privadas)
    void _actualizarTemperatura();
    void _gestionarControlCalefactor();
};

#endif // CTRLTEMP_H