/**
 * @file Config.h
 * @brief Pines, tiempos y limites del sistema de confort termico.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

/** @brief Poner en false solo si el LDR no esta conectado en A0. */
#define USAR_SENSOR_LUZ true

/** @brief Poner en false si el servo de la compuerta no esta conectado. */
#define USAR_SERVO true

/** @name LCD 16x2 en modo paralelo
 *  @{ */
const uint8_t PIN_LCD_RS = 30; /**< Seleccion de registro. */
const uint8_t PIN_LCD_E = 31;  /**< Enable. */
const uint8_t PIN_LCD_D4 = 32;  /**< Dato 4. */
const uint8_t PIN_LCD_D5 = 33;  /**< Dato 5. */
const uint8_t PIN_LCD_D6 = 34;  /**< Dato 6. */
const uint8_t PIN_LCD_D7 = 35;  /**< Dato 7. */
/** @} */

/** @name Actuadores
 *  @{ */
const uint8_t PIN_LED_VERDE = 4; /**< Todo en orden. */
const uint8_t PIN_LED_AZUL = 5;  /**< Esperando al usuario. */
const uint8_t PIN_LED_ROJO = 6;  /**< Algo esta mal o alarma.
 * En este modulo RGB las letras no coinciden con los colores: medido con el modo
 * de pruebas, el pin 4 enciende verde, el 5 azul y el 6 rojo. */
const uint8_t PIN_BUZZER = 8;    /**< Buzzer (activo o pasivo, se maneja con tone()). */
/**
 * @brief true si el modulo del buzzer suena con LOW (los que traen transistor PNP).
 * Con estos modulos el pin debe quedar en HIGH en reposo; si quedara en LOW,
 * el buzzer sonaria todo el tiempo.
 */
const bool BUZZER_ACTIVO_LOW = true;
const unsigned int FREC_BUZZER = 2000; /**< Frecuencia de los pitidos en Hz. */
const uint8_t PIN_RELE = 9;      /**< Rele del ventilador. */
const bool RELE_ACTIVO_LOW = false; /**< El Keyes SRly se activa con HIGH. */
const uint8_t PIN_SERVO = 10;     /**< Senal del servo de la compuerta de ventilacion. */
const uint8_t SERVO_CERRADO = 0;  /**< Angulo de la compuerta cerrada (grados). */
const uint8_t SERVO_ABIERTO = 90; /**< Angulo de la compuerta abierta (grados). */
/** @} */

/** @name Sensores y boton
 *  @{ */
const uint8_t PIN_BOTON = 3;        /**< Boton, HIGH al presionar. */
const uint8_t PIN_HALL_AO = A1;      /**< KY-024 salida analogica. */
const uint8_t PIN_HALL_DO = 2;      /**< KY-024 salida digital. */
const uint8_t PIN_DHT = 7;          /**< Datos del DHT11. */
const uint8_t PIN_LUZ = A0;          /**< LDR opcional. */
// medido en el montaje: unos 510 sin iman y 400 con el iman pegado
const int MAG_CERRADA = 437;         /**< Por debajo la puerta esta cerrada. */
const int MAG_ABIERTA = 473;         /**< Referencia sin iman (ya no se usa: la puerta queda enclavada). */
/** @} */

/** @name RFID MFRC522
 *  @{ */
const uint8_t PIN_RFID_SS = 53;  /**< Chip select SPI. */
const uint8_t PIN_RFID_RST = 49; /**< Reset. */
/** @} */

/** @name Periodos de las tareas en milisegundos
 *  @{ */
const unsigned long T_BOTON = 5;       /**< Lectura del boton. */
const unsigned long T_BUZZER = 10;     /**< Patrones de buzzer y LED. */
const unsigned long T_TECLADO = 20;    /**< Teclado matricial. */
const unsigned long T_FSM = 50;        /**< Maquina de estados. */
const unsigned long T_HALL = 100;      /**< Sensor magnetico y luz. */
const unsigned long T_RFID = 150;      /**< Busqueda de tarjetas. */
const unsigned long T_LCD = 250;       /**< Refresco de pantalla. */
const unsigned long T_DHT = 2000;      /**< El DHT11 no da mas de 1 Hz. */
const unsigned long T_REPORTE = 5000;  /**< Reporte por el puerto serial. */
/** @} */

/** @name Tiempos de la maquina de estados en milisegundos
 *  @{ */
const unsigned long DUR_INICIO = 2000;      /**< Pantalla de arranque. */
const unsigned long DUR_MENSAJE = 2000;     /**< Bienvenida o rechazo. */
const unsigned long DUR_INACTIVO = 15000;   /**< Salida del menu sin teclas. */
const unsigned long DUR_PRUEBAS = 60000;    /**< Salida de pruebas sin teclas. */
const unsigned long DUR_PUERTA = 60000;     /**< Puerta abierta antes de alarma. */
const unsigned long DUR_REPITE_PITO = 2000; /**< Separacion de pitos en alarma. */
const unsigned long DUR_PITO_PUERTA = 1000; /**< Separacion de pitos con la puerta abierta. */
const unsigned long DUR_LCD_TRAS_CAMBIO = 400;  /**< Espera tras mover rele o servo antes de reiniciar la LCD. */
const unsigned long DUR_LCD_REFRESCO = 15000;   /**< Reinicio preventivo de la LCD con este periodo. */
const unsigned long MIN_CAMBIO_RELE = 5000; /**< Minimo entre conmutaciones. */
/** @} */

/** @name Clave, bloqueo y confirmaciones
 *  @{ */
const uint8_t LARGO_CLAVE = 4;              /**< Digitos de la clave. */
const uint8_t LARGO_NOMBRE = 6;             /**< Letras del nombre de un usuario. */
const uint8_t MAX_INTENTOS = 3;             /**< Fallos antes de bloquear. */
const unsigned long DUR_BLOQUEO = 10000;    /**< Tiempo bloqueado. */
const unsigned long DUR_CLAVE = 15000;      /**< Se cancela la clave sin teclas. */
const unsigned long DUR_CONFIRMA = 10000;   /**< Se cancela la confirmacion. */
/** @} */

/** @name Limites
 *  @{ */
const float T_CRITICA = 35.0;          /**< Alarma de calor, en grados C. */
const float HIST_CRITICA = 1.0;    /**< Histeresis de la alarma de calor. */
const uint8_t MAX_FALLOS_DHT = 3;  /**< Lecturas malas seguidas para fallar. */
const int LUZ_FUERTE = 120;        /**< Lectura del LDR que cuenta como sol. */
const bool LUZ_SUBE_CON_SOL = false; /**< false si el modulo baja el valor con mas luz. */
const float DHT_T_MIN = -10.0;     /**< Lecturas menores se descartan. */
const float DHT_T_MAX = 60.0;      /**< Lecturas mayores se descartan. */
/** @} */

/** @name Confort termico (PMV)
 *  @{ */
const float VEL_AIRE = 0.1;        /**< Velocidad del aire en m/s, con el ventilador apagado. */
const float TR_SOL_EXTRA = 3.0;    /**< Grados que sube la temperatura radiante con sol fuerte. */
const float PMV_HIST = 0.2;        /**< El ventilador apaga cuando el PMV baja esto del limite. */
const float CLO_MIN = 0.3;         /**< Ropa minima aceptada (clo). */
const float CLO_MAX = 1.5;         /**< Ropa maxima aceptada (clo). */
const float MET_MIN = 0.8;         /**< Actividad minima aceptada (met). */
const float MET_MAX = 2.5;         /**< Actividad maxima aceptada (met). */
const float LIM_PMV_MIN = 0.2;     /**< Limite de PMV mas bajo aceptado. */
const float LIM_PMV_MAX = 1.5;     /**< Limite de PMV mas alto aceptado. */
/** @} */

/** @name Proteccion contra errores
 *  @{ */
const unsigned long T_VIGILA = 2000;     /**< Revision del lector RFID. */
const unsigned long DUR_AVISO = 1500;    /**< Aviso temporal en el LCD. */
const unsigned long DUR_REPASO = 1500;   /**< Ignora la misma tarjeta pegada. */
/** @} */

#endif
