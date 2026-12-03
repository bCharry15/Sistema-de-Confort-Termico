/**
 * @file InterfazUI.h
 * @brief LCD sin parpadeo y teclado matricial.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef INTERFAZUI_H
#define INTERFAZUI_H

#include <Arduino.h>

/** @brief Inicia el LCD. */
void uiInit();

/** @brief Reinicia el LCD por si el ruido dejo caracteres raros. */
void uiReiniciar();

/**
 * @brief Muestra dos lineas. Solo escribe la que haya cambiado.
 * @param l1 Linea superior, se recorta o rellena a 16.
 * @param l2 Linea inferior.
 */
void uiMostrar(const char *l1, const char *l2);

/**
 * @brief Lee el teclado sin bloquear.
 * @return Tecla presionada o 0 si no hay.
 */
char uiTecla();

#endif
