/**
 * @file FSM.cpp
 * @brief Maquina de estados con StateMachineLib: transiciones y acciones de cada estado.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "FSM.h"
#include <StateMachineLib.h>
#include "Actuadores.h"
#include "ConfortTermico.h"
#include "Config.h"
#include "InterfazUI.h"
#include "RFIDManager.h"
#include "Seguridad.h"
#include "Sensores.h"

/** @brief Fila de la tabla de transiciones. */
struct Transicion {
  Estado origen;  /**< Estado actual. */
  Evento evento;  /**< Evento recibido. */
  Estado destino; /**< Estado siguiente. */
};

/** @brief Tabla de transiciones permitidas. */
static const Transicion tabla[] = {
  {INICIO, EV_TIEMPO, ESPERA_RFID},
  {INICIO, EV_BLOQUEO, BLOQUEADO},
  {ESPERA_RFID, EV_TARJETA_OK, PEDIR_CLAVE},
  {ESPERA_RFID, EV_TARJETA_MALA, ACCESO_DENEGADO},
  {ESPERA_RFID, EV_BLOQUEO, BLOQUEADO},
  {PEDIR_CLAVE, EV_CLAVE_OK, BIENVENIDA},
  {PEDIR_CLAVE, EV_CERRAR, ESPERA_RFID},
  {PEDIR_CLAVE, EV_VOLVER, MONITOREO_CONFORT},
  {PEDIR_CLAVE, EV_BLOQUEO, BLOQUEADO},
  {PEDIR_CLAVE, EV_ALARMA, ALARMA},
  {BIENVENIDA, EV_TIEMPO, MONITOREO_CONFORT},
  {ACCESO_DENEGADO, EV_TIEMPO, ESPERA_RFID},
  {ACCESO_DENEGADO, EV_VOLVER, MONITOREO_CONFORT},
  {MONITOREO_CONFORT, EV_TARJETA_OK, PEDIR_CLAVE},
  {MONITOREO_CONFORT, EV_TARJETA_MALA, ACCESO_DENEGADO},
  {MONITOREO_CONFORT, EV_BLOQUEO, BLOQUEADO},
  {MONITOREO_CONFORT, EV_CONFIRMAR, CONFIRMAR},
  {MONITOREO_CONFORT, EV_MENU, MENU_CONFIG},
  {MONITOREO_CONFORT, EV_ALARMA, ALARMA},
  {MENU_CONFIG, EV_VOLVER, MONITOREO_CONFORT},
  {MENU_CONFIG, EV_CONFIRMAR, CONFIRMAR},
  {MENU_CONFIG, EV_PRUEBAS, PRUEBAS_MANUALES},
  {MENU_CONFIG, EV_ALARMA, ALARMA},
  {CONFIRMAR, EV_VOLVER, MONITOREO_CONFORT},
  {CONFIRMAR, EV_CERRAR, ESPERA_RFID},
  {CONFIRMAR, EV_PRUEBAS, PRUEBAS_MANUALES},
  {CONFIRMAR, EV_ALARMA, ALARMA},
  {PRUEBAS_MANUALES, EV_VOLVER, MONITOREO_CONFORT},
  {ALARMA, EV_VOLVER, MONITOREO_CONFORT},
  {BLOQUEADO, EV_TIEMPO, ESPERA_RFID},
};

/** @brief Cantidad de transiciones de ::tabla. */
static const uint8_t TOTAL_TRANSICIONES = sizeof(tabla) / sizeof(tabla[0]);

/** @brief Nombres para el puerto serial, en el orden de ::Estado. */
static const char *const nombres[] = {
  "INICIO", "ESPERA_RFID", "BIENVENIDA", "ACCESO_DENEGADO",
  "MONITOREO_CONFORT", "MENU_CONFIG", "PRUEBAS_MANUALES", "ALARMA",
  "PEDIR_CLAVE", "CONFIRMAR", "BLOQUEADO"
};

/** @brief Valor de ::Evento cuando no hay ninguno pendiente. */
static const uint8_t EV_NINGUNO = 255;

static StateMachine sm{ESTADOS_TOTAL, TOTAL_TRANSICIONES}; /**< Maquina de StateMachineLib. */
static uint8_t eventoActual = EV_NINGUNO; /**< Evento que se esta despachando. */
static Estado anterior = INICIO;    /**< Estado del que se viene, para el serial. */
static unsigned long tEstado = 0;   /**< Inicio del estado o ultima tecla. */
static unsigned long tPito = 0;     /**< Ultimo pitido de alarma. */
static int8_t usuario = -1;         /**< Sesion activa, -1 si no hay. */
static Alarma alarma = SIN_ALARMA;  /**< Alarma vigente. */
static bool silenciada = false;     /**< El boton callo la alarma. */
static bool vistaDetalle = false;   /**< Segunda vista del monitoreo. */
static int8_t pendiente = -1;       /**< Usuario que debe dar la clave. */
static char clave[LARGO_CLAVE + 1]; /**< Digitos escritos. */
static uint8_t nClave = 0;          /**< Cantidad de digitos escritos. */
static int nuevoClo10 = 0;          /**< Clo por 10 sin guardar del menu. */
static int nuevoLim10 = 0;          /**< Limite de PMV por 10 sin guardar del menu. */
static bool preguntaCierre = false; /**< true cerrar sesion, false guardar. */
static bool vaAPruebas = false;     /**< Tras confirmar se entra a pruebas. */
static const char *aviso1 = nullptr; /**< Aviso temporal, linea 1. */
static const char *aviso2 = nullptr; /**< Aviso temporal, linea 2. */
static unsigned long tAviso = 0;     /**< Inicio del aviso. */
static bool avisoError = false;      /**< El aviso es de un error. */

/**
 * @brief Estado actual de la maquina.
 * @return Valor de ::Estado.
 */
static Estado est() {
  return (Estado)sm.GetState();
}

/**
 * @brief Condicion de una transicion: se cumple si el evento despachado es E.
 * @tparam E Evento que dispara la transicion.
 * @return true si es el evento pendiente.
 */
template <Evento E>
static bool esEvento() {
  return eventoActual == E;
}

/** @brief Condiciones de StateMachineLib, en el orden de ::Evento. */
static bool (*const condiciones[])() = {
  esEvento<EV_TIEMPO>, esEvento<EV_TARJETA_OK>, esEvento<EV_TARJETA_MALA>, esEvento<EV_CERRAR>,
  esEvento<EV_MENU>, esEvento<EV_PRUEBAS>, esEvento<EV_VOLVER>, esEvento<EV_ALARMA>,
  esEvento<EV_CLAVE_OK>, esEvento<EV_CONFIRMAR>, esEvento<EV_BLOQUEO>
};

/**
 * @brief Muestra un mensaje corto con un pitido, sin cambiar de estado.
 * @param l1 Linea superior.
 * @param l2 Linea inferior.
 * @param error true si es un error (LED rojo y dos pitidos).
 */
static void avisar(const char *l1, const char *l2, bool error = true) {
  avisoError = error;
  aviso1 = l1;
  aviso2 = l2;
  tAviso = millis();
  pitar(60, error ? 2 : 1);
  fsmPantalla();
}

/**
 * @brief Escribe un PMV con signo, por ejemplo "+0.3".
 * @param b Buffer de al menos 8 bytes.
 * @param v Valor.
 */
static void textoPMV(char *b, float v) {
  b[0] = v < -0.05 ? '-' : '+';
  dtostrf(fabs(v), 1, 1, b + 1);
}

/**
 * @brief Escribe un valor dado en decimas, por ejemplo 7 como "0.7".
 * @param b Buffer de al menos 6 bytes.
 * @param d10 Valor por 10.
 */
static void textoDecimas(char *b, int d10) {
  snprintf(b, 6, "%u.%u", (unsigned)(d10 / 10) % 10, (unsigned)(d10 % 10));
}

/**
 * @brief Unico sitio donde se escogen los colores segun el estado.
 *
 * | Situacion                                   | Color              |
 * |---------------------------------------------|--------------------|
 * | Arranque (prueba de los 3 canales)          | Blanco             |
 * | Esperando tarjeta                           | Azul               |
 * | Escribiendo la clave                        | Amarillo           |
 * | Acceso concedido / confort y puerta cerrada | Verde              |
 * | Puerta abierta, contando los 60 s           | Rojo fijo + pitido c/1 s |
 * | Fuera de confort (calor o frio)             | Rojo fijo          |
 * | Menu de configuracion o pregunta si/no      | Cian               |
 * | Acceso denegado o aviso de error            | Rojo fijo          |
 * | Alarma (puerta, calor, sensor) o bloqueo    | Rojo parpadeando   |
 */
static void pintarLeds() {
  Estado e = est();
  // en pruebas los LEDs los maneja el teclado
  if (e == PRUEBAS_MANUALES) return;
  if (e == ALARMA || e == BLOQUEADO) {
    ledsFijar(LED_PARPADEO);
    return;
  }
  if (aviso1 != nullptr && millis() - tAviso < DUR_AVISO) {
    ledsFijar(avisoError ? LED_MAL : LED_BIEN);
    return;
  }
  // puerta abierta: rojo fijo (el verde de BIENVENIDA se respeta 2 s: acceso permitido)
  if (lecturas().puertaAbierta && e != BIENVENIDA) {
    ledsFijar(LED_MAL);
    return;
  }
  switch (e) {
    case INICIO:
      ledsFijar(LED_BLANCO);
      break;
    case BIENVENIDA:
      ledsFijar(LED_BIEN);
      break;
    case ACCESO_DENEGADO:
      ledsFijar(LED_MAL);
      break;
    case PEDIR_CLAVE:
      ledsFijar(LED_AVISO);
      break;
    case MENU_CONFIG:
    case CONFIRMAR:
      ledsFijar(LED_CONFIG);
      break;
    case MONITOREO_CONFORT: {
      const Lecturas &l = lecturas();
      if (!l.hayDato) {
        ledsFijar(LED_ESPERA);
      } else {
        bool confort = zonaTermica(l, rfidUsuario(usuario).perfil) == ZONA_CONFORT;
        ledsFijar(confort ? LED_BIEN : LED_MAL);
      }
      break;
    }
    default:
      ledsFijar(LED_ESPERA);
      break;
  }
}

/** @brief Acciones de salida del rele y buzzer segun la alarma. */
static void aplicarAlarma() {
  // con calor critico se ventila, en los otros casos se pausa
  releFijar(alarma == ALARMA_CALOR);
  silenciada = false;
  tPito = millis();
  pitar(200, 3);
}

/**
 * @brief Acciones propias de cada estado al entrar.
 * @param nuevo Estado al que se entra.
 */
static void alEntrar(Estado nuevo) {
  switch (nuevo) {
    case ESPERA_RFID:
      uiReiniciar();
      usuario = -1;
      releFijar(false);
      break;
    case BIENVENIDA:
      // acceso permitido: LED verde, pitido y se abre la puerta
      pitar(150, 2);
      sensoresAbrirPuerta();
      break;
    case ACCESO_DENEGADO:
      pitar(400, 2);
      break;
    case MONITOREO_CONFORT:
      vistaDetalle = false;
      break;
    case PRUEBAS_MANUALES:
      releFijar(false);
      ledsFijar(LED_APAGADO);
      break;
    case ALARMA:
      aplicarAlarma();
      break;
    case PEDIR_CLAVE:
      nClave = 0;
      clave[0] = '\0';
      pitar(100);
      break;
    case MENU_CONFIG:
      nuevoClo10 = (int)(rfidUsuario(usuario).perfil.clo * 10 + 0.5);
      nuevoLim10 = (int)(rfidUsuario(usuario).perfil.limite * 10 + 0.5);
      break;
    case CONFIRMAR:
      pitar(60);
      break;
    case BLOQUEADO:
      // bloqueo: LED rojo parpadeando, pitidos y espera
      usuario = -1;
      releFijar(false);
      silenciada = false;
      tPito = millis();
      pitar(200, 3);
      break;
    default:
      break;
  }
}

/**
 * @brief OnEntering de StateMachineLib: bitacora serial y acciones del estado.
 * @tparam E Estado al que se entra.
 */
template <Estado E>
static void entra() {
  Serial.print(F("FSM: "));
  Serial.print(nombres[anterior]);
  Serial.print(F(" > "));
  Serial.println(nombres[E]);
  aviso1 = nullptr;
  tEstado = millis();
  alEntrar(E);
}

/** @brief OnLeaving de ALARMA y BLOQUEADO: calla el buzzer. */
static void alSalirSonando() {
  buzzerSilenciar();
}

/**
 * @brief Entrega un evento a la maquina de StateMachineLib.
 * @param ev Evento recibido.
 */
static void despachar(Evento ev) {
  anterior = est();
  eventoActual = ev;
  bool cambio = sm.Update();
  eventoActual = EV_NINGUNO;
  if (cambio) {
    pintarLeds();
    fsmPantalla();
  }
}

/** @brief Control automatico del ventilador. */
static void controlar() {
  const Perfil &p = rfidUsuario(usuario).perfil;
  releAutomatico(decidirVentilador(lecturas(), p, releEncendido()));
}

void fsmInit() {
  aviso1 = nullptr;
  usuario = -1;
  eventoActual = EV_NINGUNO;
  anterior = INICIO;
  tEstado = millis();
  static bool armada = false;
  if (!armada) {
    armada = true;
    for (const Transicion &t : tabla) sm.AddTransition(t.origen, t.destino, condiciones[t.evento]);
    sm.SetOnEntering(INICIO, entra<INICIO>);
    sm.SetOnEntering(ESPERA_RFID, entra<ESPERA_RFID>);
    sm.SetOnEntering(BIENVENIDA, entra<BIENVENIDA>);
    sm.SetOnEntering(ACCESO_DENEGADO, entra<ACCESO_DENEGADO>);
    sm.SetOnEntering(MONITOREO_CONFORT, entra<MONITOREO_CONFORT>);
    sm.SetOnEntering(MENU_CONFIG, entra<MENU_CONFIG>);
    sm.SetOnEntering(PRUEBAS_MANUALES, entra<PRUEBAS_MANUALES>);
    sm.SetOnEntering(ALARMA, entra<ALARMA>);
    sm.SetOnEntering(PEDIR_CLAVE, entra<PEDIR_CLAVE>);
    sm.SetOnEntering(CONFIRMAR, entra<CONFIRMAR>);
    sm.SetOnEntering(BLOQUEADO, entra<BLOQUEADO>);
    sm.SetOnLeaving(ALARMA, alSalirSonando);
    sm.SetOnLeaving(BLOQUEADO, alSalirSonando);
  }
  sm.SetState(INICIO, false, false);
  pitar(100);
  pintarLeds();
  fsmPantalla();
}

/** @brief Pitido corto cada ::DUR_PITO_PUERTA mientras la puerta siga abierta. */
static void avisarPuerta() {
  static unsigned long tPuerta = 0;
  Estado e = est();
  // en alarma y bloqueo ya suena su propio patron; en pruebas manda el teclado
  if (!lecturas().puertaAbierta || e == ALARMA || e == BLOQUEADO || e == PRUEBAS_MANUALES ||
      e == BIENVENIDA) return;  // en BIENVENIDA suena el doble pitido de acceso permitido
  if (millis() - tPuerta >= DUR_PITO_PUERTA) {
    tPuerta = millis();
    pitar(80);
  }
}

/**
 * @brief Reinicia la LCD despues de mover el rele o el servo, y cada ::DUR_LCD_REFRESCO.
 * El arranque del ventilador y del servo produce picos en la alimentacion que pueden
 * desincronizar la LCD en modo de 4 bits y llenarla de caracteres extranos. Al
 * reiniciarla y redibujar la pantalla, el texto se recupera solo.
 */
static void vigilarLcd() {
  static bool releAnt = false, compAnt = false, pendiente = false;
  static unsigned long tCambio = 0, tUltimo = 0;
  bool r = releEncendido();
  bool c = compuertaEstaAbierta();
  if (r != releAnt || c != compAnt) {
    releAnt = r;
    compAnt = c;
    pendiente = true;
    tCambio = millis();
  }
  if ((pendiente && millis() - tCambio >= DUR_LCD_TRAS_CAMBIO) ||
      millis() - tUltimo >= DUR_LCD_REFRESCO) {
    pendiente = false;
    tUltimo = millis();
    uiReiniciar();
    fsmPantalla();
  }
}

void fsmActualizar() {
  pintarLeds();
  avisarPuerta();
  vigilarLcd();
  unsigned long dt = millis() - tEstado;

  switch (est()) {
    case INICIO:
      if (dt >= DUR_INICIO) despachar(seguridadBloqueada() ? EV_BLOQUEO : EV_TIEMPO);
      break;
    case PEDIR_CLAVE:
    case CONFIRMAR:
      if (usuario >= 0) {
        alarma = evaluarAlarma(lecturas(), alarma);
        if (alarma != SIN_ALARMA) {
          despachar(EV_ALARMA);
          break;
        }
        controlar();
      }
      // sin respuesta se cancela y no cambia nada
      if (dt >= (est() == PEDIR_CLAVE ? DUR_CLAVE : DUR_CONFIRMA)) {
        despachar(usuario >= 0 ? EV_VOLVER : EV_CERRAR);
      }
      break;
    case BLOQUEADO:
      if (dt >= DUR_BLOQUEO) {
        seguridadReiniciar();
        despachar(EV_TIEMPO);
      } else if (!silenciada && millis() - tPito >= DUR_REPITE_PITO) {
        tPito = millis();
        pitar(200, 2);
      }
      break;
    case BIENVENIDA:
      if (dt >= DUR_MENSAJE) despachar(EV_TIEMPO);
      break;
    case ACCESO_DENEGADO:
      if (dt >= DUR_MENSAJE) despachar(usuario >= 0 ? EV_VOLVER : EV_TIEMPO);
      break;
    case MONITOREO_CONFORT:
    case MENU_CONFIG:
      alarma = evaluarAlarma(lecturas(), alarma);
      if (alarma != SIN_ALARMA) {
        despachar(EV_ALARMA);
        break;
      }
      controlar();
      // al salir por inactividad los cambios se descartan
      if (est() == MENU_CONFIG && dt >= DUR_INACTIVO) despachar(EV_VOLVER);
      break;
    case PRUEBAS_MANUALES:
      if (dt >= DUR_PRUEBAS) despachar(EV_VOLVER);
      break;
    case ALARMA: {
      Alarma nueva = evaluarAlarma(lecturas(), alarma);
      if (nueva == SIN_ALARMA) {
        alarma = SIN_ALARMA;
        despachar(EV_VOLVER);
      } else if (nueva != alarma) {
        alarma = nueva;
        aplicarAlarma();
      } else if (!silenciada && millis() - tPito >= DUR_REPITE_PITO) {
        tPito = millis();
        pitar(200, 2);
      }
      break;
    }
    default:
      break;
  }
}

/**
 * @brief Cambia el limite de PMV o la ropa sin guardar todavia.
 * @param dLim Cambio del limite, en decimas.
 * @param dClo Cambio de la ropa, en decimas.
 */
static void ajustarPerfil(int dLim, int dClo) {
  int lim = nuevoLim10 + dLim;
  int clo = nuevoClo10 + dClo;
  if (lim < (int)(LIM_PMV_MIN * 10 + 0.5) || lim > (int)(LIM_PMV_MAX * 10 + 0.5)) {
    avisar("Limite PMV", "de 0.2 a 1.5");
    return;
  }
  if (clo < (int)(CLO_MIN * 10 + 0.5) || clo > (int)(CLO_MAX * 10 + 0.5)) {
    avisar("Ropa (clo)", "de 0.3 a 1.5");
    return;
  }
  nuevoLim10 = lim;
  nuevoClo10 = clo;
}

/**
 * @brief Sale del menu, preguntando si hay cambios sin guardar.
 * @param aPruebas true si se pidio el modo de pruebas.
 */
static void salirMenu(bool aPruebas) {
  const Perfil &p = rfidUsuario(usuario).perfil;
  if (nuevoClo10 == (int)(p.clo * 10 + 0.5) && nuevoLim10 == (int)(p.limite * 10 + 0.5)) {
    despachar(aPruebas ? EV_PRUEBAS : EV_VOLVER);
    return;
  }
  preguntaCierre = false;
  vaAPruebas = aPruebas;
  despachar(EV_CONFIRMAR);
}

/** @brief Compara la clave escrita con la del usuario pendiente. */
static void revisarClave() {
  if (nClave < LARGO_CLAVE) {
    avisar("Faltan digitos", "Son 4 numeros");
    return;
  }
  if (strcmp(clave, rfidUsuario(pendiente).clave) == 0) {
    seguridadReiniciar();
    usuario = pendiente;
    despachar(EV_CLAVE_OK);
    return;
  }
  nClave = 0;
  clave[0] = '\0';
  if (seguridadFallo(FALLO_CLAVE)) {
    despachar(EV_BLOQUEO);
    return;
  }
  static char quedan[17];
  snprintf(quedan, sizeof(quedan), "Quedan %d", MAX_INTENTOS - seguridadIntentos(FALLO_CLAVE));
  avisar("Clave incorrecta", quedan);
}

/**
 * @brief Teclas mientras se escribe la clave.
 * @param tecla Caracter recibido.
 */
static void teclaClave(char tecla) {
  if (tecla >= '0' && tecla <= '9') {
    if (nClave >= LARGO_CLAVE) {
      avisar("Solo 4 digitos", "*ok  #borra");
      return;
    }
    clave[nClave++] = tecla;
    clave[nClave] = '\0';
    aviso1 = nullptr;
    fsmPantalla();
  } else if (tecla == '*') {
    revisarClave();
  } else if (tecla == '#') {
    if (nClave > 0) {
      clave[--nClave] = '\0';
      fsmPantalla();
    } else {
      despachar(usuario >= 0 ? EV_VOLVER : EV_CERRAR);
    }
  } else {
    avisar("Solo numeros", "*ok  #borra");
  }
}

/**
 * @brief Teclas de una pregunta de si o no.
 * @param tecla Caracter recibido.
 */
static void teclaConfirmar(char tecla) {
  if (tecla != '*' && tecla != '#') {
    avisar("Tecla no valida", "*=si   #=no");
    return;
  }
  bool si = tecla == '*';
  if (preguntaCierre) {
    despachar(si ? EV_CERRAR : EV_VOLVER);
    if (si) avisar("Sesion cerrada", "Hasta luego", false);
    return;
  }
  if (si) {
    Perfil &p = rfidUsuario(usuario).perfil;
    p.clo = nuevoClo10 / 10.0;
    p.limite = nuevoLim10 / 10.0;
    normalizarPerfil(p);
    rfidGuardarUsuario(usuario);
  }
  despachar(vaAPruebas ? EV_PRUEBAS : EV_VOLVER);
  avisar(si ? "Cambios" : "Sin cambios", si ? "guardados" : "", false);
}

/**
 * @brief Teclas del modo de pruebas.
 * @param tecla Caracter recibido.
 */
static void teclaPruebas(char tecla) {
  switch (tecla) {
    case 'A': ledsFijar(LED_BIEN); break;
    case 'B': ledsFijar(LED_ESPERA); break;
    case 'C': ledsFijar(LED_MAL); break;
    case 'D': ledsFijar(LED_APAGADO); break;
    case '1': releFijar(true); break;
    case '0': releFijar(false); break;
    case '2': pitar(100, 3); break;
    case '3': compuertaFijar(true); break;
    case '4': compuertaFijar(false); break;
    case '#': despachar(EV_VOLVER); break;
    default: avisar("Tecla no valida", "ABCD 0-4 #salir"); break;
  }
}

void fsmTecla(char tecla) {
  // la clave no se muestra por el puerto serial
  Serial.print(F("Tecla: "));
  Serial.println(est() == PEDIR_CLAVE ? '*' : tecla);
  if (est() != ALARMA && est() != BLOQUEADO) pitar(30);

  switch (est()) {
    case PEDIR_CLAVE:
      tEstado = millis();
      teclaClave(tecla);
      break;
    case CONFIRMAR:
      teclaConfirmar(tecla);
      break;
    case BLOQUEADO:
      avisar("Bloqueado", "Espere");
      break;
    case ESPERA_RFID:
      avisar("Primero pase", "su tarjeta");
      break;
    case MONITOREO_CONFORT:
      if (tecla == '#') despachar(EV_MENU);
      else if (tecla == '*') vistaDetalle = !vistaDetalle;
      else avisar("Tecla no valida", "#menu  *detalle");
      break;
    case MENU_CONFIG:
      tEstado = millis();
      if (tecla == 'A') ajustarPerfil(1, 0);
      else if (tecla == 'B') ajustarPerfil(-1, 0);
      else if (tecla == 'C') ajustarPerfil(0, 1);
      else if (tecla == 'D') ajustarPerfil(0, -1);
      else if (tecla == '*') salirMenu(true);
      else if (tecla == '#') salirMenu(false);
      else avisar("Tecla no valida", "ABCD *prueba #");
      break;
    case PRUEBAS_MANUALES:
      tEstado = millis();
      teclaPruebas(tecla);
      break;
    default:
      break;
  }
}

void fsmBoton() {
  Serial.println(F("BOTON PRESIONADO"));
  if (est() == ALARMA || est() == BLOQUEADO) {
    silenciada = true;
    buzzerSilenciar();
  } else {
    pitar(100);
  }
}

void fsmTarjeta(int8_t indice) {
  if (est() == MENU_CONFIG || est() == PRUEBAS_MANUALES) {
    avisar("Tarjeta en pausa", "salga con #");
    return;
  }
  if (est() == PEDIR_CLAVE) {
    avisar("Primero escriba", "la clave");
    return;
  }
  if (est() == CONFIRMAR) {
    avisar("Primero responda", "*=si   #=no");
    return;
  }
  if (est() != ESPERA_RFID && est() != MONITOREO_CONFORT) return;

  if (indice < 0) {
    despachar(seguridadFallo(FALLO_TARJETA) ? EV_BLOQUEO : EV_TARJETA_MALA);
  } else if (est() == MONITOREO_CONFORT && indice == usuario) {
    preguntaCierre = true;
    despachar(EV_CONFIRMAR);
  } else {
    pendiente = indice;
    despachar(EV_TARJETA_OK);
  }
}

/** @brief Arma la pantalla de monitoreo. */
static void pantallaMonitoreo() {
  const Lecturas &l = lecturas();
  const Usuario &u = rfidUsuario(usuario);
  char l1[17], l2[17], t[8], p[8], a[8], b[8];

  if (vistaDetalle) {
    dtostrf(u.perfil.clo, 1, 1, a);
    dtostrf(u.perfil.met, 1, 1, b);
    snprintf(l1, sizeof(l1), "clo%s met%s", a, b);
    dtostrf(u.perfil.limite, 1, 1, a);
#if USAR_SENSOR_LUZ
    snprintf(l2, sizeof(l2), "Lim%s M%d L%d", a, l.magnetico, l.luz);
#else
    snprintf(l2, sizeof(l2), "Lim%s M%d", a, l.magnetico);
#endif
    uiMostrar(l1, l2);
    return;
  }

  if (l.hayDato) {
    dtostrf(l.temperatura, 4, 1, t);
    snprintf(l1, sizeof(l1), "T:%s%cC H:%d%%", t, 223, (int)l.humedad);
  } else {
    snprintf(l1, sizeof(l1), "Leyendo DHT11");
  }

  if (l.puertaAbierta) {
    // cuenta regresiva antes de la alarma
    unsigned long pasado = millis() - l.desdeAbierta;
    int resta = pasado < DUR_PUERTA ? (DUR_PUERTA - pasado + 999) / 1000 : 0;
    snprintf(l2, sizeof(l2), "PUERTA ABIERTA%2d", resta);
  } else if (l.hayDato) {
    Zona z = zonaTermica(l, u.perfil);
    textoPMV(p, pmvActual(l, u.perfil));
    snprintf(l2, sizeof(l2), "P%s %-4s V:%s", p,
             z == ZONA_FRIO ? "FRIO" : z == ZONA_CALOR ? "CALO" : "OK",
             releEncendido() ? "ON" : "OFF");
  } else {
    snprintf(l2, sizeof(l2), "Sin lectura");
  }
  uiMostrar(l1, l2);
}

void fsmPantalla() {
  char l1[17], l2[17], t[6], t2[6];

  if (aviso1 != nullptr) {
    if (millis() - tAviso < DUR_AVISO) {
      uiMostrar(aviso1, aviso2);
      return;
    }
    aviso1 = nullptr;
  }

  switch (est()) {
    case INICIO:
      uiMostrar("CONFORT TERMICO", "Iniciando...");
      break;
    case ESPERA_RFID:
      uiMostrar("Acerque su", "tarjeta RFID");
      break;
    case BIENVENIDA:
      dtostrf(rfidUsuario(usuario).perfil.limite, 1, 1, t);
      snprintf(l2, sizeof(l2), "%-6.6s lim%s", rfidUsuario(usuario).nombre, t);
      uiMostrar("BIENVENIDO", l2);
      break;
    case ACCESO_DENEGADO:
      uiMostrar("ACCESO DENEGADO", "No registrada");
      break;
    case MONITOREO_CONFORT:
      pantallaMonitoreo();
      break;
    case MENU_CONFIG:
      textoDecimas(t, nuevoLim10);
      textoDecimas(t2, nuevoClo10);
      snprintf(l1, sizeof(l1), "Lim:%s Clo:%s", t, t2);
      uiMostrar(l1, "AB:lim CD:clo *P");
      break;
    case PRUEBAS_MANUALES:
      snprintf(l1, sizeof(l1), "PRUEBAS Mag:%d", lecturas().magnetico);
      snprintf(l2, sizeof(l2), "V%d S%d DO%d #salir", releEncendido(), compuertaEstaAbierta(), lecturas().digitalHall);
      uiMostrar(l1, l2);
      break;
    case PEDIR_CLAVE: {
      char ocultos[LARGO_CLAVE + 1];
      for (uint8_t i = 0; i < LARGO_CLAVE; i++) ocultos[i] = i < nClave ? '*' : '_';
      ocultos[LARGO_CLAVE] = '\0';
      snprintf(l1, sizeof(l1), "Clave %-9.9s", rfidUsuario(pendiente).nombre);
      snprintf(l2, sizeof(l2), "%s *ok #borra", ocultos);
      uiMostrar(l1, l2);
      break;
    }
    case CONFIRMAR:
    {
      unsigned long pasado = millis() - tEstado;
      int resta = pasado < DUR_CONFIRMA ? (DUR_CONFIRMA - pasado + 999) / 1000 : 0;
      snprintf(l2, sizeof(l2), "*=si #=no   %2ds", resta);
      if (preguntaCierre) snprintf(l1, sizeof(l1), "Cerrar sesion?");
      else snprintf(l1, sizeof(l1), "Guardar cambios?");
      uiMostrar(l1, l2);
      break;
    }
    case BLOQUEADO: {
      unsigned long pasado = millis() - tEstado;
      int resta = pasado < DUR_BLOQUEO ? (DUR_BLOQUEO - pasado + 999) / 1000 : 0;
      snprintf(l2, sizeof(l2), "Espere %d s", resta);
      uiMostrar("!! BLOQUEADO !!", l2);
      break;
    }
    case ALARMA:
      if (alarma == ALARMA_PUERTA) uiMostrar("! PUERTA ABIERTA", "Cierre la puerta");
      else if (alarma == ALARMA_CALOR) uiMostrar("! CALOR CRITICO", "Ventilando");
      else uiMostrar("! FALLA SENSOR", "Revise DHT11");
      break;
    default:
      break;
  }
}

Estado fsmEstado() {
  return est();
}
