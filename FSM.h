/**
 * @file FSM.h
 * @brief Maquina de estados (StateMachineLib de Luis Llamas) que coordina el sistema.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 *
 * @dot
 * digraph FSM {
 *   rankdir=LR; node [shape=box, style=rounded];
 *   INICIO -> ESPERA_RFID [label="2 s"];
 *   INICIO -> BLOQUEADO [label="bloqueo pendiente"];
 *   ESPERA_RFID -> PEDIR_CLAVE [label="tarjeta valida"];
 *   ESPERA_RFID -> ACCESO_DENEGADO [label="tarjeta invalida"];
 *   ESPERA_RFID -> BLOQUEADO [label="3 tarjetas invalidas"];
 *   PEDIR_CLAVE -> BIENVENIDA [label="clave correcta"];
 *   PEDIR_CLAVE -> ESPERA_RFID [label="cancela sin sesion"];
 *   PEDIR_CLAVE -> MONITOREO_CONFORT [label="cancela con sesion"];
 *   PEDIR_CLAVE -> BLOQUEADO [label="3 claves malas"];
 *   PEDIR_CLAVE -> ALARMA [label="alarma"];
 *   BIENVENIDA -> MONITOREO_CONFORT [label="2 s"];
 *   ACCESO_DENEGADO -> ESPERA_RFID [label="2 s sin sesion"];
 *   ACCESO_DENEGADO -> MONITOREO_CONFORT [label="2 s con sesion"];
 *   MONITOREO_CONFORT -> PEDIR_CLAVE [label="otra valida"];
 *   MONITOREO_CONFORT -> ACCESO_DENEGADO [label="invalida"];
 *   MONITOREO_CONFORT -> BLOQUEADO [label="3 tarjetas invalidas"];
 *   MONITOREO_CONFORT -> CONFIRMAR [label="misma tarjeta"];
 *   MONITOREO_CONFORT -> MENU_CONFIG [label="#"];
 *   MONITOREO_CONFORT -> ALARMA [label="alarma"];
 *   MENU_CONFIG -> MONITOREO_CONFORT [label="salir sin cambios"];
 *   MENU_CONFIG -> CONFIRMAR [label="salir con cambios"];
 *   MENU_CONFIG -> PRUEBAS_MANUALES [label="*"];
 *   MENU_CONFIG -> ALARMA [label="alarma"];
 *   CONFIRMAR -> MONITOREO_CONFORT [label="guardar o cancelar"];
 *   CONFIRMAR -> ESPERA_RFID [label="cierre confirmado"];
 *   CONFIRMAR -> PRUEBAS_MANUALES [label="venia de *"];
 *   CONFIRMAR -> ALARMA [label="alarma"];
 *   PRUEBAS_MANUALES -> MONITOREO_CONFORT [label="# o 60 s"];
 *   ALARMA -> MONITOREO_CONFORT [label="causa resuelta"];
 *   BLOQUEADO -> ESPERA_RFID [label="10 s"];
 * }
 * @enddot
 */
#ifndef FSM_H
#define FSM_H

#include <Arduino.h>

/** @brief Estados del sistema. */
enum Estado {
  INICIO,            /**< Arranque. */
  ESPERA_RFID,       /**< Sin sesion, esperando tarjeta. */
  BIENVENIDA,        /**< Saludo al usuario. */
  ACCESO_DENEGADO,   /**< Tarjeta no registrada. */
  MONITOREO_CONFORT, /**< Control automatico. */
  MENU_CONFIG,       /**< Ajuste del perfil. */
  PRUEBAS_MANUALES,  /**< Prueba de actuadores. */
  ALARMA,            /**< Puerta, calor o falla de sensor. */
  PEDIR_CLAVE,       /**< Espera la clave del usuario. */
  CONFIRMAR,         /**< Espera un si o un no. */
  BLOQUEADO,         /**< Demasiados intentos fallidos. */
  ESTADOS_TOTAL      /**< Cantidad de estados, no es un estado. */
};

/** @brief Eventos que provocan transiciones. */
enum Evento {
  EV_TIEMPO,       /**< Vencio el tiempo del estado. */
  EV_TARJETA_OK,   /**< Tarjeta registrada. */
  EV_TARJETA_MALA, /**< Tarjeta desconocida. */
  EV_CERRAR,       /**< El usuario cierra sesion. */
  EV_MENU,         /**< Abrir el menu. */
  EV_PRUEBAS,      /**< Entrar a pruebas. */
  EV_VOLVER,       /**< Regresar al monitoreo. */
  EV_ALARMA,       /**< Aparecio una alarma. */
  EV_CLAVE_OK,     /**< Clave correcta. */
  EV_CONFIRMAR,    /**< Hay que preguntar antes de seguir. */
  EV_BLOQUEO       /**< Se agotaron los intentos. */
};

/** @brief Entra al estado INICIO. */
void fsmInit();

/** @brief Tarea periodica: tiempos, alarmas y control automatico. */
void fsmActualizar();

/**
 * @brief Atiende una tecla segun el estado.
 * @param tecla Caracter del teclado.
 */
void fsmTecla(char tecla);

/** @brief Atiende el boton: silencia la alarma o prueba el buzzer. */
void fsmBoton();

/**
 * @brief Atiende una tarjeta leida.
 * @param indice Usuario encontrado o -1.
 */
void fsmTarjeta(int8_t indice);

/** @brief Tarea que redibuja el LCD. */
void fsmPantalla();

/**
 * @brief Estado actual.
 * @return Valor de ::Estado.
 */
Estado fsmEstado();

#endif
