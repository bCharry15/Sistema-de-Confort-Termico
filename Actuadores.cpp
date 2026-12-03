/**
 * @file Actuadores.cpp
 * @brief Implementacion de Actuadores.h.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "Actuadores.h"
#include "Config.h"
#if USAR_SERVO
#include <Servo.h>
static Servo compuerta;                    /**< Servo de la compuerta de ventilacion. */
#endif

static bool compuertaAbierta = false;      /**< Posicion actual de la compuerta. */

static bool rele = false;                  /**< Estado del rele. */
static bool yaConmuto = false;             /**< Hubo algun cambio del rele. */
static unsigned long ultimoCambio = 0;     /**< millis() del ultimo cambio. */
static ModoLed modoLed = LED_APAGADO;      /**< Modo activo de los LEDs. */
static unsigned int durPito = 0;           /**< Duracion del pitido actual. */
static uint8_t fases = 0;                  /**< Medios ciclos pendientes. */
static unsigned long tPito = 0;            /**< Inicio de la fase actual. */

/**
 * @brief Escribe los tres LEDs.
 * @param verde Estado del verde.
 * @param azul Estado del azul.
 * @param rojo Estado del rojo.
 */
static void escribirLeds(bool verde, bool azul, bool rojo) {
  digitalWrite(PIN_LED_VERDE, verde);
  digitalWrite(PIN_LED_AZUL, azul);
  digitalWrite(PIN_LED_ROJO, rojo);
}

/**
 * @brief Enciende o apaga el buzzer con una onda cuadrada.
 * tone() hace sonar tanto un buzzer pasivo como uno activo, asi que sirve para
 * cualquiera de los dos modulos (con HIGH fijo, uno pasivo no suena).
 * @param on true para sonar.
 */
static void buzzer(bool on) {
  if (on) {
    tone(PIN_BUZZER, FREC_BUZZER);
  } else {
    noTone(PIN_BUZZER);
    // en reposo el pin queda en el nivel que mantiene el modulo callado
    digitalWrite(PIN_BUZZER, BUZZER_ACTIVO_LOW ? HIGH : LOW);
  }
}

/**
 * @brief Pone el pin del rele segun su logica.
 * @param encender Estado logico.
 */
static void escribirRele(bool encender) {
  digitalWrite(PIN_RELE, encender != RELE_ACTIVO_LOW ? HIGH : LOW);
}

void actuadoresInit() {
  // se escribe antes del pinMode para que el rele no salte al arrancar
  escribirRele(false);
  pinMode(PIN_RELE, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_AZUL, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);
  // primero el nivel de reposo y luego la salida, para que no suene al arrancar
  digitalWrite(PIN_BUZZER, BUZZER_ACTIVO_LOW ? HIGH : LOW);
  pinMode(PIN_BUZZER, OUTPUT);
  escribirLeds(false, false, false);
  modoLed = LED_APAGADO;
  rele = false;
#if USAR_SERVO
  compuerta.attach(PIN_SERVO);
  compuerta.write(SERVO_CERRADO);
#endif
  compuertaAbierta = false;
}

void compuertaFijar(bool abrir) {
  if (abrir == compuertaAbierta) return;
  compuertaAbierta = abrir;
#if USAR_SERVO
  compuerta.write(abrir ? SERVO_ABIERTO : SERVO_CERRADO);
#endif
  Serial.println(abrir ? F("COMPUERTA ABIERTA") : F("COMPUERTA CERRADA"));
}

bool compuertaEstaAbierta() {
  return compuertaAbierta;
}

void releFijar(bool encender) {
  if (encender == rele) return;
  rele = encender;
  yaConmuto = true;
  ultimoCambio = millis();
  escribirRele(rele);
  Serial.println(rele ? F("RELE ACTIVADO") : F("RELE DESACTIVADO"));
  // la compuerta acompana al ventilador: se abre al ventilar y se cierra al parar
  compuertaFijar(rele);
}

void releAutomatico(bool encender) {
  if (yaConmuto && millis() - ultimoCambio < MIN_CAMBIO_RELE) return;
  releFijar(encender);
}

bool releEncendido() {
  return rele;
}

void ledsFijar(ModoLed modo) {
  // repetir el mismo modo no debe cortar el parpadeo
  if (modo == modoLed) return;
  modoLed = modo;
  bool verde = modo == LED_BIEN || modo == LED_AVISO || modo == LED_CONFIG || modo == LED_BLANCO;
  bool azul = modo == LED_ESPERA || modo == LED_CONFIG || modo == LED_BLANCO;
  bool rojo = modo == LED_MAL || modo == LED_PARPADEO || modo == LED_AVISO || modo == LED_BLANCO;
  escribirLeds(verde, azul, rojo);
}

void pitar(unsigned int ms, uint8_t veces) {
  durPito = ms;
  fases = veces * 2 - 1;
  tPito = millis();
  buzzer(true);
}

void buzzerSilenciar() {
  fases = 0;
  buzzer(false);
}

void actuadoresActualizar() {
  if (fases > 0 && millis() - tPito >= durPito) {
    tPito = millis();
    fases--;
    // fases impares suenan despues de la pausa, las pares callan
    buzzer(fases > 0 && fases % 2 == 1);
  }
  if (modoLed == LED_PARPADEO) {
    escribirLeds(false, false, (millis() / 300) % 2);
  }
}
