#pragma once
#include <stdint.h>
#include "wind.h"  // WIND_SIN: la tabla de seno

// Proteccion del AMOLED contra el quemado (v1.28). Logica pura, con tests en
// test/test_burnin.cpp.
//
// 1. Orbita: cada ORBIT_STEP_MS toda la imagen se mueve ORBIT_STEP_PX por una rejilla de
//    3x3 posiciones alrededor de la de siempre, asi ningun borde fijo (la cabecera, las
//    barras, los botones, el horizonte) cae siempre en los mismos pixeles. Los pasos son
//    pares porque el CO5300 solo acepta ventanas que empiezan en pixel par (ui_frame.h).
// 2. Salvapantallas: a los 5 min sin tocar (DIM_OFF, power.h; 2 min de la v1.50 a la v4.0) en vez de la escena entera a
//    brillo 8 se pinta un fondo negro con el bicho pequeno y la hora, que van recorriendo
//    la pantalla despacio (saverPos).

#define ORBIT_STEP_PX 4
#define ORBIT_POSITIONS 9
#define ORBIT_MAX_PX ORBIT_STEP_PX
#define ORBIT_STEP_MS (3UL * 60 * 1000)  // una posicion nueva cada 3 min
static_assert(ORBIT_STEP_PX % 2 == 0, "el CO5300 solo acepta ventanas que empiezan en pixel par");

struct OrbitShift {
  int8_t dx, dy;
};

// posicion `step` de la orbita: el centro y luego las 8 de alrededor, en el sentido de las
// agujas del reloj (cada paso se mueve ORBIT_STEP_PX en un eje, salvo la vuelta al centro)
inline OrbitShift orbitShift(uint32_t step) {
  static const int8_t P[ORBIT_POSITIONS][2] = {
    { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 },
  };
  const int8_t *p = P[step % ORBIT_POSITIONS];
  return { (int8_t)(p[0] * ORBIT_STEP_PX), (int8_t)(p[1] * ORBIT_STEP_PX) };
}

inline uint32_t orbitStepAt(uint32_t ms) { return ms / ORBIT_STEP_MS; }

// --- salvapantallas
#define SAVER_CX 233
#define SAVER_CY 233
#define SAVER_RX 40           // recorrido horizontal a cada lado del centro (v1.29: era 112, con la hora tres
#define SAVER_RY 36           // veces mas grande el bloque es mucho mas ancho; v4.1: 50 y 50, con dos bichos y los pasos)
#define SAVER_PERIOD_X_MS 251000UL  // periodos distintos y sin divisor comun: una figura de
#define SAVER_PERIOD_Y_MS 337000UL  // Lissajous que tarda horas en repetirse
// el bloque alrededor de la posicion (x, y): el bicho encima, con los pies en y - SAVER_PET_GAP,
// y la hora debajo, de y a y + SAVER_CLOCK_H (tamano de texto SAVER_CLOCK_SIZE: "HH:MM" son
// 5 caracteres de 6 px x 8 px por cada punto de tamano)
#define SAVER_CLOCK_SIZE 9
#define SAVER_CLOCK_HALF_W (5 * 6 * SAVER_CLOCK_SIZE / 2)  // 135
#define SAVER_CLOCK_H (8 * SAVER_CLOCK_SIZE)              // 72
#define SAVER_PET_GAP 10
#define SAVER_PET_H 100       // lo mas alto que sale el bicho (PMD x2) sobre sus pies
#define SAVER_PET_HALF_W 60
// v4.1: con dos bichos van lado a lado, el hueco 0 a la izquierda, centrados en x; uno solo, en x. Los anchos son los
// reales de cada sprite (un Onix PMD mide 96 px a x1): el par ocupa como mucho 2 * SAVER_PAIR_HALF_W, con
// SAVER_PAIR_GAP entre los dos; si a x2 no cabe, se dibuja a x1. Debajo de la hora, los pasos de hoy ("12345 pasos",
// hasta 6 cifras) en texto de tamano SAVER_STEPS_SIZE.
#define SAVER_PAIR_HALF_W 135
#define SAVER_PAIR_GAP 12
#define SAVER_STEPS_SIZE 3
#define SAVER_STEPS_GAP 10
#define SAVER_STEPS_Y (SAVER_CLOCK_H + SAVER_STEPS_GAP)         // de y + SAVER_STEPS_Y ...
#define SAVER_STEPS_H (8 * SAVER_STEPS_SIZE)                    // ... a y + SAVER_STEPS_Y + SAVER_STEPS_H
#define SAVER_STEPS_HALF_W (12 * 6 * SAVER_STEPS_SIZE / 2)      // 108: "100000 pasos"
// v4.10: el saldo de monedas, una linea mas bajo los pasos (COIN_MAX = 9999), mismo tamano y gris. v4.12: la moneda
// dibujada (atenuada) y el numero, centrados juntos, en vez de la palabra
#define SAVER_COINS_SIZE 3
#define SAVER_COINS_GAP 8
#define SAVER_COINS_Y (SAVER_STEPS_Y + SAVER_STEPS_H + SAVER_COINS_GAP)  // de y + SAVER_COINS_Y ...
#define SAVER_COINS_H (8 * SAVER_COINS_SIZE)                              // ... a y + SAVER_COINS_Y + SAVER_COINS_H
#define SAVER_COINS_ICON_R (4 * SAVER_COINS_SIZE)                       // 12: la moneda, tan alta como el texto
#define SAVER_COINS_ICON_GAP 8                                            // entre la moneda y el numero
#define SAVER_COINS_HALF_W ((2 * SAVER_COINS_ICON_R + SAVER_COINS_ICON_GAP + 4 * 6 * SAVER_COINS_SIZE) / 2)  // 52: moneda + "9999"
#define SAVER_INNER_R 228     // lo que se ve dentro del marco redondo, con margen

// un bicho del par: w1 = su ancho a x1 (PMD: el del lienzo de su accion) o, si fixed, el ancho ya fijo con que se
// dibuja (huevo, miniatura, mapa de bits: no cambian con la escala)
struct SaverBody {
  int w1;
  bool fixed;
};
inline int saverBodyW(const SaverBody &b, int scale) { return b.fixed ? b.w1 : b.w1 * scale; }
// escala del par (2 o 1): x2 si los dos caben juntos dentro de 2 * SAVER_PAIR_HALF_W, si no x1
inline int saverPairScale(const SaverBody &a, const SaverBody &b) {
  return saverBodyW(a, 2) + saverBodyW(b, 2) + SAVER_PAIR_GAP <= 2 * SAVER_PAIR_HALF_W ? 2 : 1;
}
// centros x de los dos bichos del par centrado en x, a la escala dada
inline void saverPairX(int x, const SaverBody &a, const SaverBody &b, int scale, int *xa, int *xb) {
  int wa = saverBodyW(a, scale), wb = saverBodyW(b, scale);
  int left = x - (wa + SAVER_PAIR_GAP + wb) / 2;
  *xa = left + wa / 2;
  *xb = left + wa + SAVER_PAIR_GAP + wb / 2;
}

// seno * 127 con 1024 pasos por vuelta, interpolando la tabla de 64
inline int saverSin(uint32_t phase1024) {
  uint32_t i = (phase1024 >> 4) & 63, f = phase1024 & 15;
  int a = WIND_SIN[i], b = WIND_SIN[(i + 1) & 63];
  return a + (b - a) * (int)f / 16;
}

// centro del bloque del salvapantallas en el instante ms
inline void saverPos(uint32_t ms, int *x, int *y) {
  uint32_t px = (uint32_t)((uint64_t)(ms % SAVER_PERIOD_X_MS) * 1024 / SAVER_PERIOD_X_MS);
  uint32_t py = (uint32_t)((uint64_t)(ms % SAVER_PERIOD_Y_MS) * 1024 / SAVER_PERIOD_Y_MS);
  *x = SAVER_CX + saverSin(px) * SAVER_RX / 127;
  *y = SAVER_CY + saverSin(py) * SAVER_RY / 127;
}
