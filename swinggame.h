#pragma once
#include <math.h>
#include <stdint.h>
#include "tuning.h"  // SWING_* y STR_GAIN_MAX: el ritmo, la zona, los puntos y lo que da

// Saco que se balancea (FUE, v3.29; sustituye al saco de aporrear 10 s). El saco cuelga de arriba y va y viene
// como un pendulo; delante del bicho, abajo en el centro, brilla una zona. Hay que tocar (en cualquier sitio
// bajo la cabecera) cuando el saco pasa por ella: cerca del centro PERFECTO, dentro BIEN, fuera fallo. Tocar
// con el saco lejos de la zona es un fallo: aporrear no sirve. Los aciertos seguidos hacen combo (desde
// SWING_COMBO_FROM suman de mas) y el vaiven se acelera con los puntos. SWING_LIVES fallos o SWING_MAX_PASSES
// pasadas acaban la sesion. Logica pura, con tests en test/test_swinggame.cpp: el sketch solo dibuja y lee el
// dedo.
//
// Una "pasada" va de un extremo al otro (media oscilacion): la k-esima cruza el centro con la fase en k*pi. En
// cada pasada se puntua un toque como mucho; un toque de mas mientras el saco sigue en la zona no cuenta (ni
// bien ni mal), fuera de ella es un fallo. Una pasada sin acierto rompe el combo (sin quitar vida).

// geometria (no es equilibrio): el gancho arriba en el centro y la cuerda hasta el centro del saco
#define SWING_PIVOT_X 233
#define SWING_PIVOT_Y 24
#define SWING_ROPE_PX 230

enum : uint8_t { SW_NONE = 0, SW_MISS, SW_GOOD, SW_PERFECT };

struct SwingState {
  float phase = -1.5707963f;  // rad: el angulo es SWING_AMP_DEG * sin(phase); empieza en el extremo izquierdo
  int32_t pass = 0;           // pasada en curso
  int32_t hitPass = -1;       // la ultima pasada con acierto
  uint16_t score = 0;
  uint16_t hits = 0, perfects = 0;
  uint8_t combo = 0, bestCombo = 0;
  uint8_t misses = 0;
};

inline void swingStart(SwingState &s) { s = SwingState(); }

// lo que dura un vaiven entero con `score` puntos: de SWING_PERIOD_START_MS a SWING_PERIOD_MIN_MS en linea recta
// hasta SWING_SPEED_TOP_AT puntos, y ahi se queda
inline float swingPeriodMs(uint16_t score) {
  if (score >= SWING_SPEED_TOP_AT) return SWING_PERIOD_MIN_MS;
  return SWING_PERIOD_START_MS + (SWING_PERIOD_MIN_MS - SWING_PERIOD_START_MS) * (float)score / (float)SWING_SPEED_TOP_AT;
}

// angulo de la cuerda (rad, + a la derecha) y desplazamiento horizontal del centro del saco respecto al centro (px)
inline float swingAngle(const SwingState &s) { return SWING_AMP_DEG * 0.017453293f * sinf(s.phase); }
inline float swingOffsetPx(const SwingState &s) { return SWING_ROPE_PX * sinf(swingAngle(s)); }

// pasada a la que pertenece la fase: cambia en cada extremo
inline int32_t swingPassOf(float phase) { return (int32_t)floorf((phase + 1.5707963f) / 3.1415927f); }

inline bool swingDone(const SwingState &s) { return s.misses >= SWING_LIVES || s.pass >= SWING_MAX_PASSES; }

// pasadas que quedan (para la barra)
inline uint16_t swingPassesLeft(const SwingState &s) {
  return s.pass >= SWING_MAX_PASSES ? 0 : (uint16_t)(SWING_MAX_PASSES - s.pass);
}

// avanza dtMs de reloj (un frame tardio cuenta como mucho SWING_LATE_MAX_MS). Al acabar una pasada sin acierto,
// el combo vuelve a 0
inline void swingAdvance(SwingState &s, uint32_t dtMs) {
  if (swingDone(s)) return;
  if (dtMs > SWING_LATE_MAX_MS) dtMs = SWING_LATE_MAX_MS;
  s.phase += (float)dtMs * 6.2831853f / swingPeriodMs(s.score);
  int32_t p = swingPassOf(s.phase);
  while (s.pass < p && !swingDone(s)) {
    if (s.hitPass != s.pass) s.combo = 0;  // pasada sin acierto
    s.pass++;
  }
}

// la nota de un toque con el saco a `offPx` del centro de la zona, sin mirar el resto
inline uint8_t swingGradeAt(float offPx) {
  float d = fabsf(offPx);
  return d <= SWING_PERFECT_PX ? SW_PERFECT : d <= SWING_GOOD_PX ? SW_GOOD : SW_MISS;
}

// puntos de un acierto con `grade` siendo el acierto n.o seguido (`combo`, ya contado)
inline uint8_t swingPoints(uint8_t grade, uint8_t combo) {
  if (grade != SW_PERFECT && grade != SW_GOOD) return 0;
  return (grade == SW_PERFECT ? SWING_PTS_PERFECT : SWING_PTS_GOOD) + (combo >= SWING_COMBO_FROM ? SWING_COMBO_BONUS : 0);
}

// un toque ahora: devuelve la nota (SW_NONE si no cuenta: la sesion acabo o ya se acerto en esta pasada y el saco
// sigue en la zona)
inline uint8_t swingTap(SwingState &s) {
  if (swingDone(s)) return SW_NONE;
  uint8_t g = swingGradeAt(swingOffsetPx(s));
  if (g != SW_MISS && s.hitPass == s.pass) return SW_NONE;  // segundo toque en la misma pasada
  if (g == SW_MISS) {
    s.misses++;
    s.combo = 0;
    return g;
  }
  if (s.combo < 255) s.combo++;
  if (s.combo > s.bestCombo) s.bestCombo = s.combo;
  s.hits++;
  if (g == SW_PERFECT) s.perfects++;
  s.score += swingPoints(g, s.combo);
  s.hitPass = s.pass;
  return g;
}

// FUE que dan `score` puntos (antes del tope de 100 de la estadistica)
inline uint8_t swingGain(uint16_t score) {
  uint16_t g = score / SWING_PTS_PER_ATK;
  return g > STR_GAIN_MAX ? STR_GAIN_MAX : (uint8_t)g;
}
