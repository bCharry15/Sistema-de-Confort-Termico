/**
 * @file RFIDManager.cpp
 * @brief Implementacion de RFIDManager.h.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "RFIDManager.h"
#include <EEPROM.h>
#include <MFRC522.h>
#include <SPI.h>

/** @brief Usuario de fabrica, con el perfil en decimas para guardarlo exacto. */
struct Defecto {
  uint8_t uid[7];  /**< UID. */
  uint8_t largo;   /**< Largo del UID. */
  const char *nombre; /**< Nombre. */
  const char *clave;  /**< Clave. */
  uint8_t clo10;   /**< Clo por 10. */
  uint8_t met10;   /**< Met por 10. */
  uint8_t lim10;   /**< Limite de PMV por 10. */
};

/**
 * @brief Usuarios de fabrica. Se copian a la EEPROM la primera vez, o cuando
 * se cambia esta tabla y se vuelve a cargar el programa. Cambiar los UID reales aqui.
 */
static const Defecto defectos[TOTAL_USUARIOS] = {
  {{0x53, 0x2E, 0x7C, 0x2E}, 4, "Admin",  "1234", 6, 10, 7},
  {{0x0A, 0x32, 0xD6, 0x73}, 4, "Operar", "5678", 7, 12, 5},
  {{0xA1, 0xB2, 0xC3, 0xD4}, 4, "Coord",  "9012", 10, 10, 5},
};

static Usuario usuarios[TOTAL_USUARIOS]; /**< Copia de trabajo en RAM. */
static MFRC522 lector{PIN_RFID_SS, PIN_RFID_RST}; /**< Lector RFID. */

static const uint8_t MARCA_CAB = 0xB3;  /**< Cabecera valida en EEPROM. */
static const uint8_t MARCA_REG = 0xA7;  /**< Registro valido en EEPROM. */
static const int DIR_CAB = 0;           /**< Cabecera: marca y huella de la tabla de fabrica. */
static const int DIR_REG = 4;           /**< Primer registro. */
static const uint8_t REGISTRO = 24;     /**< Bytes por usuario. */
static_assert(DIR_REG + TOTAL_USUARIOS * REGISTRO <= 500, "Los usuarios pisan la zona de Seguridad");

/**
 * @brief Huella de la tabla de fabrica, para saber si el programa trae usuarios nuevos.
 * @return Suma de control de 16 bits.
 */
static uint16_t huellaDefectos() {
  uint16_t h = 0x1D0F;
  auto mezclar = [&h](uint8_t b) { h = (h << 5) + h + b; };
  for (const Defecto &d : defectos) {
    for (uint8_t i = 0; i < 7; i++) mezclar(d.uid[i]);
    mezclar(d.largo);
    for (const char *c = d.nombre; *c; c++) mezclar(*c);
    for (const char *c = d.clave; *c; c++) mezclar(*c);
    mezclar(d.clo10);
    mezclar(d.met10);
    mezclar(d.lim10);
  }
  return h;
}

/**
 * @brief Suma de control de un registro.
 * @param base Direccion del registro.
 * @return Suma de control de un byte.
 */
static uint8_t sumaRegistro(int base) {
  uint8_t s = 0x5A;
  for (uint8_t i = 0; i < REGISTRO - 1; i++) s = s * 3 + EEPROM.read(base + i);
  return s;
}

/**
 * @brief Revisa que la clave tenga solo digitos y el largo correcto.
 * @param c Texto de la clave.
 * @return true si sirve.
 */
static bool claveValida(const char *c) {
  if (strlen(c) != LARGO_CLAVE) return false;
  for (uint8_t i = 0; i < LARGO_CLAVE; i++) {
    if (c[i] < '0' || c[i] > '9') return false;
  }
  return true;
}

/**
 * @brief Pasa un valor en decimas a float sin errores de redondeo raros.
 * @param d Valor por 10.
 * @return Valor real.
 */
static float decimas(uint8_t d) {
  return d / 10.0;
}

/**
 * @brief Pasa un float a decimas.
 * @param v Valor real.
 * @return Valor por 10, redondeado.
 */
static uint8_t aDecimas(float v) {
  return (uint8_t)(v * 10.0 + 0.5);
}

/**
 * @brief Carga un usuario de fabrica en la copia de RAM.
 * @param i Posicion.
 */
static void cargarDefecto(uint8_t i) {
  const Defecto &d = defectos[i];
  Usuario &u = usuarios[i];
  memcpy(u.uid, d.uid, sizeof(u.uid));
  u.largo = d.largo;
  strncpy(u.nombre, d.nombre, LARGO_NOMBRE);
  u.nombre[LARGO_NOMBRE] = '\0';
  strncpy(u.clave, d.clave, LARGO_CLAVE);
  u.clave[LARGO_CLAVE] = '\0';
  u.perfil = {decimas(d.clo10), decimas(d.met10), decimas(d.lim10)};
}

void rfidGuardarUsuario(int8_t indice) {
  if (indice < 0 || indice >= TOTAL_USUARIOS) return;
  const Usuario &u = usuarios[indice];
  int b = DIR_REG + indice * REGISTRO;
  // update solo escribe si el valor cambio, asi se cuida la EEPROM
  EEPROM.update(b, MARCA_REG);
  for (uint8_t i = 0; i < 7; i++) EEPROM.update(b + 1 + i, u.uid[i]);
  EEPROM.update(b + 8, u.largo);
  for (uint8_t i = 0; i < LARGO_NOMBRE; i++) EEPROM.update(b + 9 + i, u.nombre[i]);
  for (uint8_t i = 0; i < LARGO_CLAVE; i++) EEPROM.update(b + 15 + i, u.clave[i]);
  EEPROM.update(b + 19, aDecimas(u.perfil.clo));
  EEPROM.update(b + 20, aDecimas(u.perfil.met));
  EEPROM.update(b + 21, aDecimas(u.perfil.limite));
  EEPROM.update(b + 22, 0);
  EEPROM.update(b + REGISTRO - 1, sumaRegistro(b));
}

/**
 * @brief Lee un registro de la EEPROM.
 * @param i Posicion del usuario.
 * @return true si el registro estaba entero y con valores razonables.
 */
static bool leerRegistro(uint8_t i) {
  int b = DIR_REG + i * REGISTRO;
  if (EEPROM.read(b) != MARCA_REG || EEPROM.read(b + REGISTRO - 1) != sumaRegistro(b)) return false;

  Usuario u;
  for (uint8_t k = 0; k < 7; k++) u.uid[k] = EEPROM.read(b + 1 + k);
  u.largo = EEPROM.read(b + 8);
  for (uint8_t k = 0; k < LARGO_NOMBRE; k++) u.nombre[k] = EEPROM.read(b + 9 + k);
  u.nombre[LARGO_NOMBRE] = '\0';
  for (uint8_t k = 0; k < LARGO_CLAVE; k++) u.clave[k] = EEPROM.read(b + 15 + k);
  u.clave[LARGO_CLAVE] = '\0';
  u.perfil = {decimas(EEPROM.read(b + 19)), decimas(EEPROM.read(b + 20)),
              decimas(EEPROM.read(b + 21))};

  if (u.largo != 4 && u.largo != 7) return false;
  if (!claveValida(u.clave) || !perfilValido(u.perfil)) return false;
  usuarios[i] = u;
  return true;
}

void rfidInit() {
  SPI.begin();
  lector.PCD_Init();
  lector.PCD_DumpVersionToSerial();

  uint16_t huella = huellaDefectos();
  bool cabeceraOk = EEPROM.read(DIR_CAB) == MARCA_CAB &&
                    EEPROM.read(DIR_CAB + 1) == (huella & 0xFF) &&
                    EEPROM.read(DIR_CAB + 2) == (huella >> 8);

  for (uint8_t i = 0; i < TOTAL_USUARIOS; i++) {
    if (cabeceraOk && leerRegistro(i)) continue;
    // primera vez, tabla de fabrica nueva o registro danado
    cargarDefecto(i);
    rfidGuardarUsuario(i);
    Serial.print(F("EEPROM: usuario de fabrica "));
    Serial.println(usuarios[i].nombre);
  }

  EEPROM.update(DIR_CAB, MARCA_CAB);
  EEPROM.update(DIR_CAB + 1, huella & 0xFF);
  EEPROM.update(DIR_CAB + 2, huella >> 8);
}

bool rfidLeer(int8_t &indice) {
  if (!lector.PICC_IsNewCardPresent() || !lector.PICC_ReadCardSerial()) {
    return false;
  }

  // una tarjeta que se queda pegada no debe abrir y cerrar la sesion
  static uint8_t previo[10];
  static uint8_t largoPrevio = 0;
  static unsigned long visto = 0;
  uint8_t n = lector.uid.size > sizeof(previo) ? sizeof(previo) : lector.uid.size;
  bool repetida = n == largoPrevio && memcmp(previo, lector.uid.uidByte, n) == 0 &&
                  millis() - visto < DUR_REPASO;
  memcpy(previo, lector.uid.uidByte, n);
  largoPrevio = n;
  visto = millis();
  if (repetida) {
    lector.PICC_HaltA();
    lector.PCD_StopCrypto1();
    return false;
  }

  Serial.print(F("UID:"));
  for (uint8_t i = 0; i < lector.uid.size; i++) {
    Serial.print(lector.uid.uidByte[i] < 0x10 ? F(" 0x0") : F(" 0x"));
    Serial.print(lector.uid.uidByte[i], HEX);
  }
  Serial.println();

  indice = -1;
  for (uint8_t i = 0; i < TOTAL_USUARIOS; i++) {
    if (usuarios[i].largo == lector.uid.size &&
        memcmp(usuarios[i].uid, lector.uid.uidByte, lector.uid.size) == 0) {
      indice = i;
      break;
    }
  }

  lector.PICC_HaltA();
  lector.PCD_StopCrypto1();
  return true;
}

void rfidVigilar() {
  uint8_t v = lector.PCD_ReadRegister(MFRC522::VersionReg);
  if (v == 0x00 || v == 0xFF) lector.PCD_Init();
}

Usuario &rfidUsuario(int8_t indice) {
  if (indice < 0 || indice >= TOTAL_USUARIOS) indice = 0;
  return usuarios[indice];
}
