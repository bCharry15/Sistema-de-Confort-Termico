/**
 * @file Seguridad.cpp
 * @brief Implementacion de Seguridad.h.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "Seguridad.h"
#include "Config.h"
#include <EEPROM.h>

static const int DIR_BASE = 500;    /**< Despues de la zona de perfiles. */
static const uint8_t MARCA = 0x5C;  /**< Registro valido. */
static uint8_t intentos[2];         /**< Fallos por tipo. */
static bool bloqueada = false;      /**< Bloqueo pendiente. */

/** @brief Escribe el estado en EEPROM. */
static void guardar() {
  EEPROM.update(DIR_BASE, MARCA);
  EEPROM.update(DIR_BASE + 1, bloqueada);
  EEPROM.update(DIR_BASE + 2, intentos[FALLO_CLAVE]);
  EEPROM.update(DIR_BASE + 3, intentos[FALLO_TARJETA]);
}

void seguridadInit() {
  bloqueada = false;
  intentos[FALLO_CLAVE] = 0;
  intentos[FALLO_TARJETA] = 0;
  if (EEPROM.read(DIR_BASE) != MARCA) return;

  bloqueada = EEPROM.read(DIR_BASE + 1) == 1;
  uint8_t c = EEPROM.read(DIR_BASE + 2);
  uint8_t t = EEPROM.read(DIR_BASE + 3);
  if (c <= MAX_INTENTOS) intentos[FALLO_CLAVE] = c;
  if (t <= MAX_INTENTOS) intentos[FALLO_TARJETA] = t;
}

bool seguridadFallo(Fallo tipo) {
  if (intentos[tipo] < MAX_INTENTOS) intentos[tipo]++;
  if (intentos[tipo] >= MAX_INTENTOS) bloqueada = true;
  guardar();
  return bloqueada;
}

uint8_t seguridadIntentos(Fallo tipo) {
  return intentos[tipo];
}

bool seguridadBloqueada() {
  return bloqueada;
}

void seguridadReiniciar() {
  bloqueada = false;
  intentos[FALLO_CLAVE] = 0;
  intentos[FALLO_TARJETA] = 0;
  guardar();
}
