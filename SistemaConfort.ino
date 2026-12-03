/**
 * @file SistemaConfort.ino
 * @brief Programa principal: crea las tareas asincronicas y las ejecuta.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */

/**
 * @mainpage Sistema de Confort Termico con Control de Acceso
 *
 * Proyecto de Arquitectura Computacional, Ingenieria de Sistemas,
 * Facultad de Ingenieria Electronica y Telecomunicaciones, Universidad del Cauca.
 * Corre en un Arduino Mega 2560.
 *
 * @section integrantes Integrantes
 * - Santiago Maje Bonilla
 * - Brayan Stiven Charry Vela
 * - Julian David Narvaez Canchala
 *
 * @section descripcion Descripcion
 * El acceso se hace en dos pasos: tarjeta RFID y clave de 4 digitos por teclado.
 * Hay tres usuarios con perfil propio (ropa, actividad y limite de PMV) guardados
 * en EEPROM. Con la sesion abierta el sistema calcula el PMV (ISO 7730) con el
 * DHT11 y el LDR, y controla la ventilacion: el rele enciende el ventilador y el
 * servo abre la compuerta. La puerta se vigila con un sensor de efecto Hall y el
 * estado se muestra en una LCD 16x2, un LED RGB y un buzzer.
 *
 * @section modulos Modulos
 * Config.h, Sensores.h, Actuadores.h, ConfortTermico.h, RFIDManager.h,
 * Seguridad.h, InterfazUI.h y FSM.h. El diagrama de estados esta en FSM.h.
 *
 * @section librerias Librerias
 * AsyncTaskLib y StateMachineLib (Luis Llamas), DHT sensor library,
 * Adafruit Unified Sensor, Keypad, LiquidCrystal, MFRC522 y Servo.
 *
 * @section base Codigo base
 * Se partio, como apoyo, del codigo de otro grupo del curso. Sobre esa base este
 * grupo reasigno todos los pines al montaje propio, corrigio la asignacion de
 * colores del LED RGB, cambio el buzzer a tone() para que funcione con modulos
 * activos y pasivos, implemento el enclavamiento de la puerta con el sensor Hall,
 * agrego el aviso de puerta abierta (LED rojo y pitido), reorganizo los colores
 * del LED por estado y agrego el servo de la compuerta de ventilacion.
 */
#include <AsyncTaskLib.h>
#include "Actuadores.h"
#include "Config.h"
#include "FSM.h"
#include "InterfazUI.h"
#include "RFIDManager.h"
#include "Seguridad.h"
#include "Sensores.h"

/** @brief Atiende el teclado. */
void tareaTeclado() {
  char tecla = uiTecla();
  if (tecla) fsmTecla(tecla);
}

/** @brief Atiende el boton. */
void tareaBoton() {
  if (botonPresionado()) fsmBoton();
}

/** @brief Atiende el lector RFID. */
void tareaRFID() {
  int8_t indice;
  if (rfidLeer(indice)) fsmTarjeta(indice);
}

/** @brief Envia el estado del sistema por el puerto serial. */
void tareaReporte() {
  const Lecturas &l = lecturas();
  Serial.print(F("T="));
  Serial.print(l.temperatura, 1);
  Serial.print(F(" H="));
  Serial.print(l.humedad, 0);
  Serial.print(F(" mag="));
  Serial.print(l.magnetico);
  Serial.print(F(" puerta="));
  Serial.print(l.puertaAbierta);
  Serial.print(F(" luz="));
  Serial.print(l.luz);
  Serial.print(F(" rele="));
  Serial.println(releEncendido());
}

AsyncTask tBoton{T_BOTON, true, tareaBoton};              /**< Tarea del boton. */
AsyncTask tActuadores{T_BUZZER, true, actuadoresActualizar}; /**< Buzzer y LEDs. */
AsyncTask tTeclado{T_TECLADO, true, tareaTeclado};        /**< Tarea del teclado. */
AsyncTask tFSM{T_FSM, true, fsmActualizar};               /**< Tarea de la FSM. */
AsyncTask tHall{T_HALL, true, sensoresLeerHall};          /**< Tarea del KY-024. */
AsyncTask tRFID{T_RFID, true, tareaRFID};                 /**< Tarea del RFID. */
AsyncTask tLCD{T_LCD, true, fsmPantalla};                 /**< Tarea del LCD. */
AsyncTask tDHT{T_DHT, true, sensoresLeerDHT};             /**< Tarea del DHT11. */
AsyncTask tSerie{T_REPORTE, true, tareaReporte};          /**< Reporte serial. */

AsyncTask tVigila{T_VIGILA, true, rfidVigilar};          /**< Revisa el lector. */

/** @brief Todas las tareas, para iniciarlas y actualizarlas. */
AsyncTask *const tareas[] = {
  &tBoton, &tActuadores, &tTeclado, &tFSM, &tHall,
  &tRFID, &tLCD, &tDHT, &tSerie, &tVigila
};

/** @brief Inicializa los modulos y arranca las tareas. */
void setup() {
  Serial.begin(9600);
  actuadoresInit();
  sensoresInit();
  uiInit();
  rfidInit();
  seguridadInit();
  fsmInit();
  for (AsyncTask *t : tareas) t->Start();
  Serial.println(F("SISTEMA INICIADO"));
}

/** @brief Solo reparte tiempo entre las tareas, sin esperas. */
void loop() {
  for (AsyncTask *t : tareas) t->Update();
}
