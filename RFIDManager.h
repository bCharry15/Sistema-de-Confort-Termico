/**
 * @file RFIDManager.h
 * @brief Lector MFRC522 y usuarios (tarjeta, nombre, clave y perfil) guardados en EEPROM.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef RFIDMANAGER_H
#define RFIDMANAGER_H

#include "ConfortTermico.h"
#include "Config.h"

/** @brief Cantidad de usuarios del sistema. */
const uint8_t TOTAL_USUARIOS = 3;

/** @brief Usuario autorizado. Todo esto vive en la EEPROM. */
struct Usuario {
  uint8_t uid[7];                 /**< UID de la tarjeta. */
  uint8_t largo;                  /**< Bytes validos del UID (4 o 7). */
  char nombre[LARGO_NOMBRE + 1];  /**< Nombre corto. */
  char clave[LARGO_CLAVE + 1];    /**< Clave de 4 digitos. */
  Perfil perfil;                  /**< Clo, met y limite de PMV. */
};

/** @brief Inicia SPI y el lector, y carga los usuarios de la EEPROM. */
void rfidInit();

/**
 * @brief Revisa si hay una tarjeta nueva.
 * @param indice Queda con la posicion del usuario, o -1 si no esta registrado.
 * @return true si se leyo una tarjeta.
 */
bool rfidLeer(int8_t &indice);

/** @brief Reinicia el lector si dejo de responder. */
void rfidVigilar();

/**
 * @brief Datos de un usuario.
 * @param indice Posicion devuelta por rfidLeer(). Fuera de rango usa la 0.
 * @return Referencia modificable.
 */
Usuario &rfidUsuario(int8_t indice);

/**
 * @brief Guarda en EEPROM el registro completo de un usuario.
 * @param indice Posicion del usuario.
 */
void rfidGuardarUsuario(int8_t indice);

#endif
