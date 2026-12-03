/**
 * @file Seguridad.h
 * @brief Conteo de intentos fallidos y bloqueo, guardados en EEPROM.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef SEGURIDAD_H
#define SEGURIDAD_H

#include <Arduino.h>

/** @brief Tipo de intento fallido. */
enum Fallo {
  FALLO_CLAVE,   /**< Clave incorrecta. */
  FALLO_TARJETA  /**< Tarjeta no registrada. */
};

/** @brief Carga de la EEPROM los intentos y el bloqueo. */
void seguridadInit();

/**
 * @brief Suma un intento fallido y lo guarda.
 * @param tipo Valor de ::Fallo.
 * @return true si con este intento el sistema queda bloqueado.
 */
bool seguridadFallo(Fallo tipo);

/**
 * @brief Intentos fallidos acumulados.
 * @param tipo Valor de ::Fallo.
 * @return Cantidad de intentos.
 */
uint8_t seguridadIntentos(Fallo tipo);

/**
 * @brief Indica si hay un bloqueo pendiente.
 * @return true si esta bloqueado.
 */
bool seguridadBloqueada();

/** @brief Borra intentos y bloqueo. */
void seguridadReiniciar();

#endif
