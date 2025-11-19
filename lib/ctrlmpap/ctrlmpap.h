#ifndef CTRLMPAP_H
#define CTRLMPAP_H

#include <Arduino.h>

/**
 * * Clase CtrlMPAP (Control Motor Paso a Paso)
 * * Gestiona un motor 28BYJ-48 con driver ULN2003
 * * de forma no bloqueante.
 */
class CtrlMPAP
{
public:
  /**
   * * Constructor
   * * Define los 4 pines de control del driver ULN2003.
   */
  CtrlMPAP(int pin1, int pin2, int pin3, int pin4);

  /**
   * * Inicializa los pines del motor.
   * * Debe llamarse en setup().
   */
  void begin();

  /**
   * * La función de "latido" (Heartbeat).
   * * Debe llamarse en CADA ciclo del loop() principal.
   * * Se encarga de dar los pasos cuando es necesario.
   */
  void run();

  /**
   * * Establece la velocidad del motor.
   * * @param intervalo_us Microsegundos entre cada paso.
   * * (Valor más bajo = más rápido. Ej: 1000)
   */
  void setSpeed(unsigned long intervalo_us);

  /**
   * * Ordena al motor moverse una cantidad de pasos.
   * * @param numPasos El número de pasos a mover.
   */
  void move(long numPasos);

  /**
   * * Verifica si el motor ha completado su movimiento.
   * * @return true si el motor está detenido, false si sigue en movimiento.
   */
  bool isFinished();

private:
  // --- Funciones de driver internas ---
  void _stepper();
  void _setDirection();

  // --- Pines ---
  int _pin1, _pin2, _pin3, _pin4;
  
  // --- Estado del motor ---
  volatile long _pasosRestantes;
  unsigned long _intervaloPaso_us;
  unsigned long _tiempoUltimoPaso_us;
  int _steps; // Paso actual en la secuencia 0-7
  bool _direction; // Dirección (siempre true en tu caso)
  
  // --- Constante de secuencia ---
  static const int _pasoSecuencia[8][4];
};

#endif // CTRLMPAP_H