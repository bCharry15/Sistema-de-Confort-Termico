/**
 * @file Sensores.h
 * @brief Lectura del DHT11, KY-024, LDR opcional y boton con antirrebote.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef SENSORES_H
#define SENSORES_H

#include <Arduino.h>

/** @brief Ultimos valores leidos. */
struct Lecturas {
  float temperatura;   /**< Grados Celsius. */
  float humedad;       /**< Porcentaje. */
  bool hayDato;        /**< Ya hubo al menos una lectura buena. */
  bool falloDHT;       /**< Varias lecturas malas seguidas. */
  int magnetico;       /**< Valor analogico del KY-024. */
  int digitalHall;     /**< Salida digital del KY-024. */
  bool puertaAbierta;  /**< Estado filtrado de la puerta. */
  unsigned long desdeAbierta; /**< millis() en que se abrio. */
  int luz;             /**< Lectura del LDR, 0 si no se usa. */
};

/** @brief Configura pines e inicia el DHT11. */
void sensoresInit();

/** @brief Tarea del DHT11, se llama cada ::T_DHT. */
void sensoresLeerDHT();

/**
 * @brief Marca la puerta como abierta e inicia su cronometro. Se llama al
 * conceder un acceso; la puerta vuelve a cerrarse con un contacto del iman.
 */
void sensoresAbrirPuerta();

/** @brief Tarea del KY-024 y el LDR, se llama cada ::T_HALL. */
void sensoresLeerHall();

/**
 * @brief Antirrebote del boton sin bloquear.
 * @return true una sola vez por cada pulsacion.
 */
bool botonPresionado();

/**
 * @brief Acceso a las lecturas.
 * @return Referencia de solo lectura.
 */
const Lecturas &lecturas();

#endif
