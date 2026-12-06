#pragma once
#include <math.h>
#include <stdint.h>
#include "tuning.h"  // GUARD_* y DEF_GAIN_MAX: los sectores, el ritmo, las ventanas, los puntos y lo que da

// Bloqueo (DEF, v4.11; docs/NEW_GAMES.md "Second DEF game", concepto A). El bicho esta en el centro dentro de un
// anillo-escudo. Los disparos salen del borde de la pantalla hacia el bicho por uno de N sectores (4, luego 6,
// luego 8); el borde parpadea GUARD_WARN_MS antes de que salga cada uno. Tocar un sector levanta ahi el arco del
// escudo GUARD_SHIELD_MS. Un disparo que llega a un arco levantado queda bloqueado: PERFECTO si el arco se levanto
// a menos de GUARD_PERFECT_MS del impacto, si no BIEN. Uno que llega al bicho es un fallo (una vida). Solo hay un
// arco a la vez (un toque nuevo lo mueve), y un arco que no bloquea nada rompe el combo (sin quitar vida): aporrear
// todos los sectores no sirve, el arco se va del disparo de verdad. GUARD_LIVES fallos o GUARD_MAX_SHOTS disparos
// acaban la sesion; perder las vidas tambien paga lo ganado (como los juegos de FUE).
//
// Pasos fijos de GUARD_STEP_MS avanzados por el reloj de verdad (guardAdvance), asi el dibujo (60 ms) no cambia las
// reglas; un frame tardio cuenta como mucho GUARD_LATE_MAX_MS. Los angulos van en grados enteros, 0 arriba y
// creciendo en el sentido del reloj. Logica pura, con tests en test/test_guardgame.cpp: el sketch solo dibuja y lee
// el dedo.

// geometria y capacidad (no es equilibrio): el centro del bicho y del escudo en el lienzo de 466, el radio del borde
// donde aparecen los disparos y el del escudo, y el centro donde un toque no cuenta
#define GUARD_CX 233
#define GUARD_CY 233
#define GUARD_RIM_R 212
#define GUARD_SHIELD_R 96
#define GUARD_TAP_MIN_R 30
#define GUARD_STEP_MS 10u
#define GUARD_SLOTS 6  // disparos vivos a la vez como mucho (con los huecos minimos no pasan de 3)

enum : uint8_t { GG_NONE = 0, GG_MISS, GG_GOOD, GG_PERFECT };

struct GuardShot {
  bool live = false;
  uint8_t n = 4;        // sectores de la fase en que salio
  int16_t ang = 0;      // grados (centro de su sector)
  uint16_t idx = 0;     // n.o de disparo en la sesion (0..)
  uint32_t t0 = 0;      // empieza el aviso (antes, ni se ve)
  uint32_t flight = 0;  // ms del borde al escudo
};

struct GuardState {
  GuardShot shots[GUARD_SLOTS];
  uint32_t t = 0;             // ms de juego
  uint32_t acc = 0;           // ms pendientes de pasos fijos
  uint32_t rng = 1;
  uint32_t nextSpawn = GUARD_FIRST_SPAWN_MS;
  uint16_t spawned = 0;       // disparos ya lanzados (o programados, el segundo de una pareja)
  // el escudo: un arco a la vez
  bool shieldUp = false, shieldHit = false;
  int16_t shieldAng = 0;
  uint8_t shieldN = 4;
  uint32_t shieldAt = 0;
  // la sesion
  uint16_t score = 0, blocks = 0, perfects = 0, whiffs = 0;
  uint8_t combo = 0, bestCombo = 0, misses = 0;
  // lo ultimo que paso (para el dibujo): la nota, cuando y donde
  uint8_t lastGrade = GG_NONE;
  uint32_t lastGradeT = 0;
  int16_t lastGradeAng = 0;
  uint32_t lastWhiffT = 0;    // el ultimo arco que no bloqueo nada (gris un momento)
  int16_t lastWhiffAng = 0;
  uint8_t lastWhiffN = 4;
  // v4.12: el cambio de sectores (4 -> 6 -> 8): los de la fase en curso y la pausa que lo anuncia
  uint8_t secN = 4;
  uint32_t pauseStart = 0, pauseUntil = 0;
};

inline uint32_t guardRand(uint32_t &s) {  // xorshift32
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

inline void guardStart(GuardState &g, uint32_t seed) {
  g = GuardState();
  g.rng = seed ? seed : 1;
  g.secN = 4;
}

// sectores del disparo n.o i
inline uint8_t guardSectors(uint16_t i) { return i >= GUARD_SECTORS_8_AT ? 8 : i >= GUARD_SECTORS_6_AT ? 6 : 4; }

// de `a` a `b` en linea recta hasta el disparo GUARD_SPEED_TOP_AT, y ahi se queda; en pasos enteros (asi cada impacto
// cae justo en un paso y la ventana PERFECTO no depende del redondeo)
inline uint32_t guardRamp(uint16_t i, uint32_t a, uint32_t b) {
  if (i >= GUARD_SPEED_TOP_AT) return b;
  uint32_t v = (uint32_t)((int32_t)a + ((int32_t)b - (int32_t)a) * (int32_t)i / (int32_t)GUARD_SPEED_TOP_AT);
  return v / GUARD_STEP_MS * GUARD_STEP_MS;
}
inline uint32_t guardFlightMs(uint16_t i) { return guardRamp(i, GUARD_FLIGHT_START_MS, GUARD_FLIGHT_MIN_MS); }
inline uint32_t guardGapMs(uint16_t i) { return guardRamp(i, GUARD_GAP_START_MS, GUARD_GAP_MIN_MS); }

// impacto de un disparo: su centro llega al anillo del escudo (v4.12; antes, su borde)
inline uint32_t guardImpactAt(const GuardShot &s) { return s.t0 + GUARD_WARN_MS + s.flight; }

// diferencia de angulos en grados, -180..179
inline int guardAngDiff(int a, int b) { return ((a - b) % 360 + 540) % 360 - 180; }

// el arco de un sector (centro `ang`, N sectores) cubre el angulo `a` (con los bordes: al pasar de 4 a 6 sectores un
// disparo que cae justo en el borde de dos sectores nuevos lo para cualquiera de los dos)
inline bool guardArcCovers(int16_t ang, uint8_t n, int16_t a) {
  int d = guardAngDiff(a, ang);
  if (d < 0) d = -d;
  return d * 2 <= 360 / n;
}

// los sectores que se tocan ahora: los del disparo vivo mas antiguo (asi el cambio de 4 a 6 no mueve los sectores
// con un disparo de antes en el aire); sin ninguno, los del siguiente
inline uint8_t guardCurSectors(const GuardState &g) {
  int best = -1;
  for (uint8_t k = 0; k < GUARD_SLOTS; k++)
    if (g.shots[k].live && (best < 0 || g.shots[k].idx < g.shots[best].idx)) best = k;
  return best >= 0 ? g.shots[best].n : guardSectors(g.spawned);
}

// el sector (0..n-1) de un angulo con n sectores (el 0 centrado arriba)
inline uint8_t guardSectorOfAng(int a, uint8_t n) {
  int w = 360 / n;
  int x = ((a + w / 2) % 360 + 360) % 360;
  return (uint8_t)(x / w);
}

// angulo (grados, 0 arriba, en el sentido del reloj) de un toque en (x, y) del lienzo, o -1 en el centro
inline int guardAngleAt(int x, int y) {
  int dx = x - GUARD_CX, dy = y - GUARD_CY;
  if (dx * dx + dy * dy < GUARD_TAP_MIN_R * GUARD_TAP_MIN_R) return -1;
  float a = atan2f((float)dx, (float)-dy) * 57.29578f;
  int d = (int)lroundf(a);
  return (d % 360 + 360) % 360;
}

inline bool guardAnyLive(const GuardState &g) {
  for (uint8_t k = 0; k < GUARD_SLOTS; k++)
    if (g.shots[k].live) return true;
  return false;
}

inline bool guardDone(const GuardState &g) {
  return g.misses >= GUARD_LIVES || (g.spawned >= GUARD_MAX_SHOTS && !guardAnyLive(g));
}

// disparos que quedan por salir (para la barra)
inline uint16_t guardShotsLeft(const GuardState &g) { return g.spawned >= GUARD_MAX_SHOTS ? 0 : (uint16_t)(GUARD_MAX_SHOTS - g.spawned); }

// puntos de un bloqueo con `grade` siendo el n.o `combo` seguido (ya contado)
inline uint8_t guardPoints(uint8_t grade, uint8_t combo) {
  if (grade != GG_PERFECT && grade != GG_GOOD) return 0;
  return (grade == GG_PERFECT ? GUARD_PTS_PERFECT : GUARD_PTS_GOOD) + (combo >= GUARD_COMBO_FROM ? GUARD_COMBO_BONUS : 0);
}

// el arco se baja (o se mueve) sin haber bloqueado nada: rompe el combo
inline void guardWhiff(GuardState &g) {
  g.whiffs++;
  g.combo = 0;
  g.lastWhiffT = g.t;
  g.lastWhiffAng = g.shieldAng;
  g.lastWhiffN = g.shieldN;
}

inline int8_t guardFreeSlot(const GuardState &g) {
  for (uint8_t k = 0; k < GUARD_SLOTS; k++)
    if (!g.shots[k].live) return (int8_t)k;
  return -1;
}

inline void guardPut(GuardState &g, int8_t k, uint8_t n, uint8_t sector, uint32_t t0) {
  GuardShot &s = g.shots[k];
  s.live = true;
  s.n = n;
  s.ang = (int16_t)(sector * (360 / n));
  s.idx = g.spawned;
  s.t0 = t0;
  s.flight = guardFlightMs(g.spawned);
  g.spawned++;
}

// lanza el disparo siguiente (y, a veces, su pareja)
// v4.12: en la pausa del cambio de sectores (no sale nada y los toques no cuentan)
inline bool guardInSectorPause(const GuardState &g) { return g.pauseUntil && g.t < g.pauseUntil; }

// 0..1 en la animacion del cambio de sectores (el principio de la pausa), o -1 fuera de ella
inline float guardSectorAnim(const GuardState &g) {
  if (!guardInSectorPause(g) || g.t - g.pauseStart >= GUARD_SECTOR_ANIM_MS) return -1.0f;
  return (float)(g.t - g.pauseStart) / (float)GUARD_SECTOR_ANIM_MS;
}

inline void guardSpawn(GuardState &g) {
  // v4.12: el primer disparo con otro numero de sectores espera a que se resuelvan los de antes y a una pausa que
  // anuncia el cambio (GUARD_SECTOR_PAUSE_MS); asi nunca hay dos numeros de sectores a la vez en pantalla
  if (guardSectors(g.spawned) != g.secN) {
    if (guardAnyLive(g)) {
      g.nextSpawn = g.t + GUARD_STEP_MS;
      return;
    }
    g.secN = guardSectors(g.spawned);
    g.pauseStart = g.t;
    g.pauseUntil = g.t + GUARD_SECTOR_PAUSE_MS;
    g.nextSpawn = g.pauseUntil;
    return;
  }
  int8_t k = guardFreeSlot(g);
  if (k < 0) {  // no deberia pasar: se espera un paso
    g.nextSpawn = g.t + GUARD_STEP_MS;
    return;
  }
  uint16_t i = g.spawned;
  uint8_t n = guardSectors(i);
  uint8_t sec = (uint8_t)(guardRand(g.rng) % n);
  guardPut(g, k, n, sec, g.t);
  uint32_t gap = guardGapMs(i);
  if (i >= GUARD_DOUBLE_FROM && g.spawned < GUARD_MAX_SHOTS && guardRand(g.rng) % 100 < GUARD_DOUBLE_PCT) {
    int8_t k2 = guardFreeSlot(g);
    if (k2 >= 0) {  // la pareja: otro sector, un poco despues, con los mismos sectores
      uint8_t sec2 = (uint8_t)((sec + 1 + guardRand(g.rng) % (n - 1)) % n);
      guardPut(g, k2, n, sec2, g.t + GUARD_DOUBLE_STAGGER_MS);
      gap += GUARD_DOUBLE_STAGGER_MS;
    }
  }
  g.nextSpawn = g.t + gap;
}

// un paso fijo
inline void guardStep(GuardState &g) {
  g.t += GUARD_STEP_MS;
  // impactos (por orden de llegada: los vuelos solo se acortan, nadie adelanta a nadie)
  for (;;) {
    int best = -1;
    for (uint8_t k = 0; k < GUARD_SLOTS; k++) {
      const GuardShot &s = g.shots[k];
      if (s.live && guardImpactAt(s) <= g.t && (best < 0 || guardImpactAt(s) < guardImpactAt(g.shots[best]))) best = k;
    }
    if (best < 0) break;
    GuardShot &s = g.shots[best];
    uint32_t imp = guardImpactAt(s);
    s.live = false;
    bool up = g.shieldUp && g.shieldAt <= imp && imp - g.shieldAt < GUARD_SHIELD_MS;
    uint8_t grade;
    if (up && guardArcCovers(g.shieldAng, g.shieldN, s.ang)) {
      grade = imp - g.shieldAt <= GUARD_PERFECT_MS ? GG_PERFECT : GG_GOOD;
      g.shieldHit = true;
      if (g.combo < 255) g.combo++;
      if (g.combo > g.bestCombo) g.bestCombo = g.combo;
      g.blocks++;
      if (grade == GG_PERFECT) g.perfects++;
      g.score += guardPoints(grade, g.combo);
    } else {
      grade = GG_MISS;
      g.misses++;
      g.combo = 0;
    }
    g.lastGrade = grade;
    g.lastGradeT = imp;
    g.lastGradeAng = s.ang;
    if (guardDone(g)) return;
  }
  // el arco se baja solo
  if (g.shieldUp && g.t - g.shieldAt >= GUARD_SHIELD_MS) {
    g.shieldUp = false;
    if (!g.shieldHit) guardWhiff(g);
  }
  if (g.spawned < GUARD_MAX_SHOTS && g.t >= g.nextSpawn) guardSpawn(g);
}

// avanza dtMs de reloj (pasos fijos; un frame tardio cuenta como mucho GUARD_LATE_MAX_MS)
inline void guardAdvance(GuardState &g, uint32_t dtMs) {
  if (dtMs > GUARD_LATE_MAX_MS) dtMs = GUARD_LATE_MAX_MS;
  g.acc += dtMs;
  while (g.acc >= GUARD_STEP_MS && !guardDone(g)) {
    guardStep(g);
    g.acc -= GUARD_STEP_MS;
  }
  if (guardDone(g)) g.acc = 0;
}

// un toque en el angulo `a` (grados) levanta el arco en ese sector; el que habia, si no bloqueo nada, es un fallo de
// escudo (rompe el combo). Devuelve el sector, o -1 si no cuenta (sesion acabada o el centro)
inline int guardTapAngle(GuardState &g, int a) {
  if (guardDone(g) || a < 0 || guardInSectorPause(g)) return -1;  // v4.12: en la pausa del cambio de sectores, nada
  uint8_t n = guardCurSectors(g);
  uint8_t sec = guardSectorOfAng(a, n);
  // al cambiar de 4 a 6 (o de 6 a 8) sectores, el aviso de un disparo nuevo se dibuja con SUS sectores aunque aun
  // vuele uno de antes: un toque dentro de la cuna de un disparo vivo levanta el arco ahi, con sus sectores (el mas
  // cercano al impacto si hay varios); si no, la regla de siempre
  int best = -1;
  for (uint8_t k = 0; k < GUARD_SLOTS; k++) {
    const GuardShot &s = g.shots[k];
    if (s.live && g.t >= s.t0 && guardArcCovers(s.ang, s.n, (int16_t)a) &&
        (best < 0 || guardImpactAt(s) < guardImpactAt(g.shots[best])))
      best = k;
  }
  if (best >= 0) {
    n = g.shots[best].n;
    sec = guardSectorOfAng(g.shots[best].ang, n);
  }
  if (g.shieldUp && !g.shieldHit) guardWhiff(g);
  g.shieldUp = true;
  g.shieldHit = false;
  g.shieldN = n;
  g.shieldAng = (int16_t)(sec * (360 / n));
  g.shieldAt = g.t;
  return sec;
}

inline int guardTapAt(GuardState &g, int x, int y) { return guardTapAngle(g, guardAngleAt(x, y)); }

// DEF que dan `score` puntos (antes del tope de 100 de la estadistica)
inline uint8_t guardGain(uint16_t score) {
  uint16_t v = score / GUARD_PTS_PER_DEF;
  return v > DEF_GAIN_MAX ? DEF_GAIN_MAX : (uint8_t)v;
}

// 0..1: lo que lleva recorrido un disparo en vuelo, del borde (GUARD_RIM_R) a tener el centro en el anillo del escudo
// (GUARD_SHIELD_R: el impacto, v4.12); <0 en el aviso o antes
inline float guardShotProgress(const GuardState &g, const GuardShot &s) {
  uint32_t fly = s.t0 + GUARD_WARN_MS;
  if (g.t < fly) return -1.0f;
  float p = (float)(g.t - fly) / (float)s.flight;
  return p > 1.0f ? 1.0f : p;
}
