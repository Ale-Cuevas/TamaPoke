#pragma once
#include <stdint.h>
#include "tuning.h"  // COMBO_* y STR_GAIN_MAX: las rondas, los tiempos y lo que da

// Combos (FUE, v3.29): un "Simon" de golpes. Hay tres zonas grandes: jab izquierdo (a la izquierda), jab derecho
// (a la derecha) y gancho (abajo en el centro). Cada ronda el bicho ensena la serie (las zonas se iluminan en
// orden) y el jugador la repite. La serie es siempre la misma y crece un golpe por ronda (la 1.a tiene
// COMBO_START_LEN). Un golpe equivocado, o COMBO_INPUT_MS sin tocar, cuesta una vida (COMBO_LIVES): se ve la
// cruz COMBO_FAIL_MS (la entrada se ignora) y, si queda vida, se ensena OTRA VEZ la misma ronda desde el
// principio; sin vidas acaba la sesion. Tras COMBO_MAX_ROUNDS rondas tambien acaba (completa). Puntos =
// golpes acertados en total, pero un golpe de una ronda solo puntua la primera vez (repetir la ronda tras
// perder una vida no da puntos por lo ya acertado). Logica pura, con tests en
// test/test_combogame.cpp: el sketch solo dibuja, suena y lee el dedo.

enum : uint8_t { PUNCH_LEFT = 0, PUNCH_RIGHT, PUNCH_UPPER, PUNCH_KINDS };
enum : uint8_t { CB_PAUSE = 0, CB_DEMO, CB_INPUT, CB_OVER, CB_FAIL };
// lo que paso al avanzar el reloj o al tocar (para el sonido y los avisos)
enum : uint8_t { CBE_NONE = 0, CBE_DEMO_LIT, CBE_YOUR_TURN, CBE_TIMEOUT, CBE_OK, CBE_ROUND, CBE_WRONG, CBE_CLEAR, CBE_RETRY, CBE_OVER };

// geometria (no es equilibrio): las tres zonas dibujadas (centro y radio) en el lienzo de 466 (centro 233, 233),
// dentro del circulo util (radio 221)
#define COMBO_SEQ_MAX (COMBO_START_LEN + COMBO_MAX_ROUNDS - 1)
#define COMBO_ZONE_R 58
#define COMBO_LEFT_X 98
#define COMBO_RIGHT_X 368
#define COMBO_SIDE_Y 236
#define COMBO_UPPER_X 233
#define COMBO_UPPER_Y 372
// donde cuenta el toque (mas que el circulo): por debajo de UPPER_TOP_Y y a menos de UPPER_HALF_W del centro,
// gancho; si no, a la izquierda o la derecha de la franja del bicho (SIDE_GAP px a cada lado del centro)
#define COMBO_UPPER_TOP_Y 300
#define COMBO_UPPER_HALF_W 110
#define COMBO_SIDE_GAP 50
#define COMBO_CX 233

struct ComboState {
  uint8_t seq[COMBO_SEQ_MAX];
  uint8_t round = 1;     // 1..COMBO_MAX_ROUNDS
  uint8_t phase = CB_PAUSE;
  uint8_t idx = 0;       // CB_DEMO: golpe que se ensena; CB_INPUT: el siguiente que hay que dar
  uint32_t t = 0;        // ms en la fase (CB_DEMO: en el golpe idx; CB_INPUT: desde el ultimo golpe)
  uint16_t score = 0;    // golpes acertados en total
  uint8_t misses = 0;    // vidas perdidas
  uint8_t scoredInRound = 0;  // golpes de esta ronda que ya puntuaron (al repetirla no vuelven a puntuar)
  bool cleared = false;  // completo todas las rondas
  bool timedOut = false;
  uint8_t wrong = PUNCH_KINDS;  // la zona del golpe equivocado (para dibujarla en rojo), o PUNCH_KINDS
};

inline uint32_t comboRand(uint32_t &s) {  // xorshift32
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

// la serie entera (no mas de dos golpes iguales seguidos: tres iguales se leen mal) y la primera pausa
inline void comboStart(ComboState &c, uint32_t seed) {
  c = ComboState();
  uint32_t r = seed ? seed : 1;
  for (uint8_t i = 0; i < COMBO_SEQ_MAX; i++) {
    uint8_t p = (uint8_t)(comboRand(r) % PUNCH_KINDS);
    if (i >= 2 && c.seq[i - 1] == p && c.seq[i - 2] == p) p = (uint8_t)((p + 1 + comboRand(r) % 2) % PUNCH_KINDS);
    c.seq[i] = p;
  }
}

inline uint8_t comboLen(uint8_t round) { return (uint8_t)(COMBO_START_LEN + round - 1); }

// lo que se ilumina cada golpe de la demostracion en la ronda `round`
inline uint32_t comboDemoOnMs(uint8_t round) {
  uint32_t cut = (uint32_t)(round - 1) * COMBO_DEMO_ON_STEP_MS;
  return cut + COMBO_DEMO_ON_MIN_MS >= COMBO_DEMO_ON_MS ? COMBO_DEMO_ON_MIN_MS : COMBO_DEMO_ON_MS - cut;
}

inline bool comboDone(const ComboState &c) { return c.phase == CB_OVER; }

// la zona que la demostracion ilumina ahora, o -1
inline int8_t comboDemoLit(const ComboState &c) {
  if (c.phase != CB_DEMO || c.t >= comboDemoOnMs(c.round)) return -1;
  return (int8_t)c.seq[c.idx];
}

// avanza dtMs de reloj; devuelve el suceso (como mucho uno por llamada: con frames de ~60 ms no se salta nada)
inline uint8_t comboAdvance(ComboState &c, uint32_t dtMs) {
  if (c.phase == CB_OVER) return CBE_NONE;
  c.t += dtMs;
  if (c.phase == CB_FAIL) {  // la cruz: tras COMBO_FAIL_MS, otra vez la ronda o el final
    if (c.t < COMBO_FAIL_MS) return CBE_NONE;
    c.t = 0;
    if (c.misses >= COMBO_LIVES) {
      c.phase = CB_OVER;
      return CBE_OVER;
    }
    c.phase = CB_PAUSE;
    c.idx = 0;
    c.wrong = PUNCH_KINDS;
    return CBE_RETRY;
  }
  if (c.phase == CB_PAUSE) {
    if (c.t < COMBO_ROUND_PAUSE_MS) return CBE_NONE;
    c.phase = CB_DEMO;
    c.idx = 0;
    c.t = 0;
    return CBE_DEMO_LIT;
  }
  if (c.phase == CB_DEMO) {
    if (c.t < comboDemoOnMs(c.round) + COMBO_DEMO_GAP_MS) return CBE_NONE;
    c.t = 0;
    if (++c.idx < comboLen(c.round)) return CBE_DEMO_LIT;
    c.phase = CB_INPUT;
    c.idx = 0;
    return CBE_YOUR_TURN;
  }
  // CB_INPUT
  if (c.t < COMBO_INPUT_MS) return CBE_NONE;
  c.timedOut = true;
  c.misses++;
  c.t = 0;
  c.phase = CB_FAIL;
  return CBE_TIMEOUT;
}

// el jugador da el golpe `p` (fuera de su turno no cuenta: CBE_NONE)
inline uint8_t comboInput(ComboState &c, uint8_t p) {
  if (c.phase != CB_INPUT || p >= PUNCH_KINDS) return CBE_NONE;
  if (p != c.seq[c.idx]) {
    c.wrong = p;
    c.misses++;
    c.t = 0;
    c.phase = CB_FAIL;
    return CBE_WRONG;
  }
  if (c.idx >= c.scoredInRound) {
    c.scoredInRound = (uint8_t)(c.idx + 1);
    c.score++;
  }
  c.t = 0;
  if (++c.idx < comboLen(c.round)) return CBE_OK;
  if (c.round >= COMBO_MAX_ROUNDS) {
    c.cleared = true;
    c.phase = CB_OVER;
    return CBE_CLEAR;
  }
  c.round++;
  c.scoredInRound = 0;
  c.phase = CB_PAUSE;
  c.idx = 0;
  return CBE_ROUND;
}

// la zona bajo el dedo (x, y en el lienzo de 466), o -1 (la franja del bicho, arriba en el centro)
inline int8_t comboZoneAt(int x, int y) {
  int dx = x - COMBO_CX;
  if (y >= COMBO_UPPER_TOP_Y && dx >= -COMBO_UPPER_HALF_W && dx <= COMBO_UPPER_HALF_W) return PUNCH_UPPER;
  if (dx < -COMBO_SIDE_GAP) return PUNCH_LEFT;
  if (dx > COMBO_SIDE_GAP) return PUNCH_RIGHT;
  return -1;
}

// FUE que dan `score` golpes acertados (antes del tope de 100 de la estadistica)
inline uint8_t comboGain(uint16_t score) {
  uint16_t g = score / COMBO_PER_ATK;
  return g > STR_GAIN_MAX ? STR_GAIN_MAX : (uint8_t)g;
}

// golpes acertados al completar `rounds` rondas
inline uint16_t comboScoreAfter(uint8_t rounds) {
  uint16_t s = 0;
  for (uint8_t r = 1; r <= rounds; r++) s += comboLen(r);
  return s;
}
