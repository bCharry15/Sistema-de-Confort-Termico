/**
 * @file ConfortTermico.h
 * @brief Calculo del PMV, control del ventilador y deteccion de alarmas.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef CONFORTTERMICO_H
#define CONFORTTERMICO_H

#include "Sensores.h"

/** @brief Perfil de confort de un usuario, base del calculo del PMV. */
struct Perfil {
  float clo;    /**< Aislamiento de la ropa, en clo (0.5 verano, 1.0 invierno). */
  float met;    /**< Actividad, en met (1.0 sentado, 1.6 caminando). */
  float limite; /**< El PMV puede ir de -limite a +limite sin actuar. */
};

/** @brief Zona termica segun el perfil. */
enum Zona {
  ZONA_FRIO,    /**< Bajo el rango. */
  ZONA_CONFORT, /**< Dentro del rango. */
  ZONA_CALOR    /**< Sobre el rango. */
};

/** @brief Causas de alarma, de menor a mayor prioridad. */
enum Alarma {
  SIN_ALARMA,    /**< Todo normal. */
  ALARMA_PUERTA, /**< Puerta o ventana abierta mucho tiempo. */
  ALARMA_CALOR,  /**< Temperatura critica. */
  ALARMA_SENSOR  /**< El DHT11 no responde. */
};

/**
 * @brief Revisa que los valores de un perfil esten dentro de lo permitido.
 * @param p Perfil a revisar.
 * @return true si sirve.
 */
bool perfilValido(const Perfil &p);

/**
 * @brief Reemplaza por valores seguros lo que venga mal en un perfil.
 * @param p Perfil a corregir.
 */
void normalizarPerfil(Perfil &p);

/**
 * @brief Voto medio previsto (PMV) de Fanger, segun ISO 7730.
 * @param ta Temperatura del aire en grados C.
 * @param hr Humedad relativa en %.
 * @param clo Aislamiento de la ropa.
 * @param met Actividad.
 * @param va Velocidad del aire en m/s.
 * @param tr Temperatura radiante media en grados C.
 * @return PMV entre -3 (mucho frio) y +3 (mucho calor).
 */
float calcularPMV(float ta, float hr, float clo, float met, float va, float tr);

/**
 * @brief PMV con las lecturas del sistema y el perfil del usuario.
 * @param l Lecturas actuales. Con sol fuerte sube la temperatura radiante.
 * @param p Perfil activo.
 * @return PMV, o 0 si todavia no hay lectura buena.
 */
float pmvActual(const Lecturas &l, const Perfil &p);

/**
 * @brief Clasifica el PMV contra el limite del perfil.
 * @param l Lecturas actuales.
 * @param p Perfil activo.
 * @return Zona termica.
 */
Zona zonaTermica(const Lecturas &l, const Perfil &p);

/**
 * @brief Decide si el ventilador debe estar encendido segun el PMV.
 * @param l Lecturas actuales.
 * @param p Perfil activo.
 * @param encendido Estado actual, necesario para la histeresis.
 * @return true si debe quedar encendido.
 */
bool decidirVentilador(const Lecturas &l, const Perfil &p, bool encendido);

/**
 * @brief Busca la alarma de mayor prioridad.
 * @param l Lecturas actuales.
 * @param actual Alarma anterior, para la histeresis de calor.
 * @return Alarma vigente.
 */
Alarma evaluarAlarma(const Lecturas &l, Alarma actual);

#endif
