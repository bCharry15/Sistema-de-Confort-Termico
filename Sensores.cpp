/**
 * @file Sensores.cpp
 * @brief Implementacion de Sensores.h.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "Sensores.h"
#include "Config.h"
#include <DHT.h>

static DHT dht{PIN_DHT, DHT11};           /**< Objeto del DHT11. */
static Lecturas datos;                    /**< Ultimas lecturas. */
static uint8_t fallos = 0;                /**< Errores seguidos del DHT11. */
static const unsigned long REBOTE = 30;   /**< Antirrebote del boton, ms. */
static const uint8_t MUESTRAS_PUERTA = 2; /**< Muestras con iman para cerrar (2 x 100 ms). */

void sensoresInit() {
  pinMode(PIN_BOTON, INPUT);
  pinMode(PIN_HALL_DO, INPUT);
  dht.begin();
}

void sensoresLeerDHT() {
  // la libreria detiene el micro unos 25 ms mientras habla con el sensor
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // tambien se descartan valores imposibles por ruido o mal contacto
  if (isnan(t) || isnan(h) || t < DHT_T_MIN || t > DHT_T_MAX || h < 0 || h > 100) {
    if (fallos < MAX_FALLOS_DHT) fallos++;
    if (fallos >= MAX_FALLOS_DHT) datos.falloDHT = true;
    Serial.println(F("Error leyendo DHT11"));
    return;
  }
  fallos = 0;
  datos.falloDHT = false;
  datos.hayDato = true;
  datos.temperatura = t;
  datos.humedad = h;
}

void sensoresAbrirPuerta() {
  datos.puertaAbierta = true;
  datos.desdeAbierta = millis();
  Serial.println(F("Puerta abierta"));
}

void sensoresLeerHall() {
  static uint8_t cuenta = 0;

  datos.magnetico = analogRead(PIN_HALL_AO);
  datos.digitalHall = digitalRead(PIN_HALL_DO);

  // La puerta queda enclavada: basta un contacto del iman para cerrarla y sigue
  // cerrada aunque el iman se retire. Solo se vuelve a abrir con un acceso
  // concedido (sensoresAbrirPuerta). Con el iman el valor analogico baja.
  bool iman = datos.magnetico < MAG_CERRADA;
  if (!datos.puertaAbierta || !iman) {
    cuenta = 0;
  } else if (++cuenta >= MUESTRAS_PUERTA) {
    datos.puertaAbierta = false;
    cuenta = 0;
    Serial.println(F("Puerta cerrada"));
  }

#if USAR_SENSOR_LUZ
  datos.luz = analogRead(PIN_LUZ);
#endif
}

bool botonPresionado() {
  static bool estable = false;
  static bool anterior = false;
  static unsigned long cambio = 0;

  bool actual = digitalRead(PIN_BOTON) == HIGH;
  if (actual != anterior) {
    anterior = actual;
    cambio = millis();
  }
  if (actual != estable && millis() - cambio >= REBOTE) {
    estable = actual;
    return estable;
  }
  return false;
}

const Lecturas &lecturas() {
  return datos;
}
