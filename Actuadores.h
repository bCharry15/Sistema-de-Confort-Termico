/**
 * @file Actuadores.h
 * @brief Rele del ventilador, servo de la compuerta, LEDs y buzzer sin delay().
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef ACTUADORES_H
#define ACTUADORES_H

#include <Arduino.h>

/** @brief Que mostrar en los LEDs. */
enum ModoLed {
  LED_APAGADO,     /**< Todos apagados. */
  LED_ESPERA,      /**< Azul: esperando al usuario. */
  LED_BIEN,        /**< Verde: todo en orden. */
  LED_MAL,         /**< Rojo: algo esta fuera de lo normal. */
  LED_PARPADEO,    /**< Rojo parpadeando: alarma o bloqueo. */
  LED_AVISO,       /**< Amarillo (rojo + verde): clave o puerta abierta. */
  LED_CONFIG,      /**< Cian (verde + azul): menu o confirmacion. */
  LED_BLANCO       /**< Blanco (los tres): arranque, prueba de canales. */
};

/** @brief Configura pines y deja todo apagado. */
void actuadoresInit();

/**
 * @brief Enciende o apaga el rele de una vez.
 * @param encender true para encender el ventilador.
 */
void releFijar(bool encender);

/**
 * @brief Cambia el rele respetando el tiempo minimo entre conmutaciones.
 * @param encender Estado pedido por el control automatico.
 */
void releAutomatico(bool encender);

/**
 * @brief Estado actual del rele.
 * @return true si esta encendido.
 */
bool releEncendido();

/**
 * @brief Mueve el servo de la compuerta de ventilacion.
 * Se llama sola desde releFijar(): la compuerta se abre cuando el ventilador
 * enciende y se cierra cuando se apaga. Con ::USAR_SERVO en false solo se
 * actualiza el estado y se informa por el puerto serial.
 * @param abrir true para abrir (::SERVO_ABIERTO), false para cerrar (::SERVO_CERRADO).
 */
void compuertaFijar(bool abrir);

/**
 * @brief Posicion actual de la compuerta.
 * @return true si esta abierta.
 */
bool compuertaEstaAbierta();

/**
 * @brief Selecciona el modo de los LEDs.
 * @param modo Valor de ::ModoLed.
 */
void ledsFijar(ModoLed modo);

/**
 * @brief Programa pitidos que se reproducen sin detener el programa.
 * @param ms Duracion de cada pitido.
 * @param veces Cantidad de pitidos.
 */
void pitar(unsigned int ms, uint8_t veces = 1);

/** @brief Calla el buzzer y borra los pitidos pendientes. */
void buzzerSilenciar();

/** @brief Tarea que avanza los pitidos y el parpadeo. */
void actuadoresActualizar();

#endif
