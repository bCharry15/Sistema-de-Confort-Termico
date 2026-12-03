/**
 * @file ConfortTermico.cpp
 * @brief Implementacion de ConfortTermico.h.
 * @author Santiago Maje Bonilla
 * @author Brayan Stiven Charry Vela
 * @author Julian David Narvaez Canchala
 * @date 2026-12-03
 */
#include "ConfortTermico.h"
#include "Config.h"
#include <math.h>

bool perfilValido(const Perfil &p) {
  // las comparaciones sin negar dejan pasar NaN, por eso se escribe asi
  return p.clo >= CLO_MIN && p.clo <= CLO_MAX && p.met >= MET_MIN && p.met <= MET_MAX &&
         p.limite >= LIM_PMV_MIN && p.limite <= LIM_PMV_MAX;
}

void normalizarPerfil(Perfil &p) {
  if (!(p.clo >= CLO_MIN && p.clo <= CLO_MAX)) p.clo = 0.5;
  if (!(p.met >= MET_MIN && p.met <= MET_MAX)) p.met = 1.0;
  if (!(p.limite >= LIM_PMV_MIN && p.limite <= LIM_PMV_MAX)) p.limite = 0.5;
}

float calcularPMV(float ta, float hr, float clo, float met, float va, float tr) {
  // presion del vapor de agua en Pa
  float pa = hr * 10.0 * exp(16.6536 - 4030.183 / (ta + 235.0));
  float icl = 0.155 * clo;
  float m = met * 58.15;
  float mw = m;  // sin trabajo externo
  float fcl = icl <= 0.078 ? 1.0 + 1.29 * icl : 1.05 + 0.645 * icl;
  float hcf = 12.1 * sqrt(va);
  float taa = ta + 273.0;
  float tra = tr + 273.0;
  float tcla = taa + (35.5 - ta) / (3.5 * icl + 0.1);
  float p1 = icl * fcl;
  float p2 = p1 * 3.96;
  float p3 = p1 * 100.0;
  float p4 = p1 * taa;
  float rad = tra / 100.0;
  float p5 = 308.7 - 0.028 * mw + p2 * rad * rad * rad * rad;
  float xn = tcla / 100.0;
  float xf = tcla / 50.0;
  float hc = hcf;
  // iteracion de la temperatura de la ropa, con tope para no colgarse
  for (uint8_t n = 0; n < 150 && fabs(xn - xf) > 0.00015; n++) {
    xf = (xf + xn) / 2.0;
    float hcn = 2.38 * pow(fabs(100.0 * xf - taa), 0.25);
    hc = hcf > hcn ? hcf : hcn;
    xn = (p5 + p4 * hc - p2 * xf * xf * xf * xf) / (100.0 + p3 * hc);
  }
  float tcl = 100.0 * xn - 273.0;
  float hl1 = 0.00305 * (5733.0 - 6.99 * mw - pa);
  float hl2 = mw > 58.15 ? 0.42 * (mw - 58.15) : 0.0;
  float hl3 = 0.000017 * m * (5867.0 - pa);
  float hl4 = 0.0014 * m * (34.0 - ta);
  float xn4 = xn * xn * xn * xn;
  float hl5 = 3.96 * fcl * (xn4 - rad * rad * rad * rad);
  float hl6 = fcl * hc * (tcl - ta);
  float ts = 0.303 * exp(-0.036 * m) + 0.028;
  float pmv = ts * (mw - hl1 - hl2 - hl3 - hl4 - hl5 - hl6);
  if (isnan(pmv)) return 0.0;
  return pmv < -3.0 ? -3.0 : pmv > 3.0 ? 3.0 : pmv;
}

/**
 * @brief Indica si el LDR marca sol fuerte.
 * @param luz Lectura del LDR.
 * @return true con sol fuerte.
 */
static bool solFuerte(int luz) {
#if USAR_SENSOR_LUZ
  return LUZ_SUBE_CON_SOL ? luz >= LUZ_FUERTE : luz <= LUZ_FUERTE;
#else
  (void)luz;
  return false;
#endif
}

float pmvActual(const Lecturas &l, const Perfil &p) {
  if (!l.hayDato) return 0.0;
  // el calculo es pesado para un Arduino, se repite solo si cambia algo
  static float ult[5] = {-1000, 0, 0, 0, 0};
  static float res = 0.0;
  float tr = l.temperatura + (solFuerte(l.luz) ? TR_SOL_EXTRA : 0.0);
  if (ult[0] != l.temperatura || ult[1] != l.humedad || ult[2] != p.clo || ult[3] != p.met ||
      ult[4] != tr) {
    ult[0] = l.temperatura;
    ult[1] = l.humedad;
    ult[2] = p.clo;
    ult[3] = p.met;
    ult[4] = tr;
    res = calcularPMV(l.temperatura, l.humedad, p.clo, p.met, VEL_AIRE, tr);
  }
  return res;
}

Zona zonaTermica(const Lecturas &l, const Perfil &p) {
  float pmv = pmvActual(l, p);
  if (pmv < -p.limite) return ZONA_FRIO;
  if (pmv > p.limite) return ZONA_CALOR;
  return ZONA_CONFORT;
}

bool decidirVentilador(const Lecturas &l, const Perfil &p, bool encendido) {
  if (!l.hayDato || l.falloDHT) return false;
  float pmv = pmvActual(l, p);
  // con frio no se ventila
  if (pmv < -p.limite) return false;
  if (pmv > p.limite) return true;
  if (pmv <= p.limite - PMV_HIST) return false;
  return encendido;
}

Alarma evaluarAlarma(const Lecturas &l, Alarma actual) {
  if (l.falloDHT) return ALARMA_SENSOR;

  float limite = T_CRITICA;
  if (actual == ALARMA_CALOR) limite -= HIST_CRITICA;
  if (l.hayDato && l.temperatura >= limite) return ALARMA_CALOR;

  if (l.puertaAbierta && millis() - l.desdeAbierta >= DUR_PUERTA) {
    return ALARMA_PUERTA;
  }
  return SIN_ALARMA;
}
