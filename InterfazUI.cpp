/**
 * @file InterfazUI.cpp
 * @brief Implementacion de InterfazUI.h.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "InterfazUI.h"
#include "Config.h"
#include <Keypad.h>
#include <LiquidCrystal.h>

/** @brief LCD en modo paralelo de 4 bits. */
static LiquidCrystal lcd{PIN_LCD_RS, PIN_LCD_E, PIN_LCD_D4, PIN_LCD_D5,
                         PIN_LCD_D6, PIN_LCD_D7};

/** @brief Distribucion de las teclas. */
static char teclas[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
static byte filas[4] = {22, 23, 24, 25};    /**< Pines de filas. */
static byte columnas[4] = {26, 27, 28, 29}; /**< Pines de columnas. */
static Keypad teclado{makeKeymap(teclas), filas, columnas, 4, 4}; /**< Teclado. */

static char visible[2][17]; /**< Copia de lo que hay en pantalla. */

void uiInit() {
  lcd.begin(16, 2);
}

void uiReiniciar() {
  lcd.begin(16, 2);
  visible[0][0] = '\0';
  visible[1][0] = '\0';
}

void uiMostrar(const char *l1, const char *l2) {
  const char *nuevas[2] = {l1, l2};
  for (uint8_t f = 0; f < 2; f++) {
    char buf[17];
    snprintf(buf, sizeof(buf), "%-16s", nuevas[f]);
    if (strcmp(buf, visible[f]) == 0) continue;
    strcpy(visible[f], buf);
    lcd.setCursor(0, f);
    lcd.print(buf);
  }
}

char uiTecla() {
  return teclado.getKey();
}
