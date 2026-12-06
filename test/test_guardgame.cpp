// El bloqueo (guardgame.h, DEF v4.11): sectores, ritmo, parejas, notas, escudo, final de la sesion y lo que da.
#include "framework.h"
#include "../guardgame.h"
#include <cstdlib>
#include <vector>

// avanza hasta el ms de juego T en frames de `frame` ms (el ultimo, lo que falte)
static void advTo(GuardState &g, uint32_t T, uint32_t frame) {
  while (g.t < T && !guardDone(g)) {
    uint32_t d = T - g.t;
    guardAdvance(g, d < frame ? d : frame);
  }
}

// un estado con un solo disparo (sin mas que salgan): angulo `ang` con n sectores, el aviso empieza en t0
static GuardState oneShot(int16_t ang, uint8_t n, uint32_t t0, uint32_t flight = 1000) {
  GuardState g;
  guardStart(g, 1);
  g.spawned = GUARD_MAX_SHOTS;  // no salen mas
  g.shots[0].live = true;
  g.shots[0].n = n;
  g.shots[0].ang = ang;
  g.shots[0].idx = 0;
  g.shots[0].t0 = t0;
  g.shots[0].flight = flight;
  return g;
}

// el jugador perfecto: levanta el arco en el sector de cada disparo `lead` ms antes del impacto
static GuardState perfectPlayer(uint32_t seed, uint32_t frame, uint32_t lead = 60) {
  GuardState g;
  guardStart(g, seed);
  std::vector<bool> done(GUARD_MAX_SHOTS, false);
  while (!guardDone(g)) {
    int best = -1;
    for (uint8_t k = 0; k < GUARD_SLOTS; k++) {
      const GuardShot &s = g.shots[k];
      if (s.live && !done[s.idx] && (best < 0 || guardImpactAt(s) < guardImpactAt(g.shots[best]))) best = k;
    }
    if (best < 0) {
      advTo(g, g.t + frame, frame);
      continue;
    }
    const GuardShot s = g.shots[best];
    uint32_t tapAt = guardImpactAt(s) - lead;
    if (g.t < tapAt) {
      advTo(g, tapAt, frame);
      continue;  // puede haber salido otro mientras tanto: se vuelve a mirar
    }
    done[s.idx] = true;
    if (g.t <= tapAt) guardTapAngle(g, s.ang);
  }
  return g;
}

// el que aporrea: toca los sectores por turno cada `every` ms, sin mirar los disparos
static GuardState masher(uint32_t seed, uint32_t every) {
  GuardState g;
  guardStart(g, seed);
  uint32_t k = 0;
  while (!guardDone(g)) {
    uint8_t n = guardCurSectors(g);
    guardTapAngle(g, (int)((k++ % n) * (360 / n)));
    advTo(g, g.t + every, 20);
  }
  return g;
}

TEST(guardgame, angulo_y_sector_de_un_toque) {
  CHECK_EQ(guardAngleAt(GUARD_CX, GUARD_CY), -1);                        // el centro no cuenta
  CHECK_EQ(guardAngleAt(GUARD_CX + GUARD_TAP_MIN_R - 1, GUARD_CY), -1);
  CHECK_EQ(guardAngleAt(GUARD_CX, GUARD_CY - 100), 0);                    // arriba
  CHECK_EQ(guardAngleAt(GUARD_CX + 100, GUARD_CY), 90);                   // derecha
  CHECK_EQ(guardAngleAt(GUARD_CX, GUARD_CY + 100), 180);                  // abajo
  CHECK_EQ(guardAngleAt(GUARD_CX - 100, GUARD_CY), 270);                  // izquierda
  CHECK_EQ(guardAngleAt(GUARD_CX + 100, GUARD_CY - 100), 45);
  // los bordes de los sectores: 4 de 90 (centrados en 0, 90...), 6 de 60 y 8 de 45
  CHECK_EQ(guardSectorOfAng(0, 4), 0);
  CHECK_EQ(guardSectorOfAng(44, 4), 0);
  CHECK_EQ(guardSectorOfAng(45, 4), 1);
  CHECK_EQ(guardSectorOfAng(315, 4), 0);
  CHECK_EQ(guardSectorOfAng(314, 4), 3);
  CHECK_EQ(guardSectorOfAng(29, 6), 0);
  CHECK_EQ(guardSectorOfAng(30, 6), 1);
  CHECK_EQ(guardSectorOfAng(330, 6), 0);
  CHECK_EQ(guardSectorOfAng(329, 6), 5);
  CHECK_EQ(guardSectorOfAng(22, 8), 0);
  CHECK_EQ(guardSectorOfAng(23, 8), 1);
  CHECK_EQ(guardSectorOfAng(337, 8), 7);
  CHECK_EQ(guardSectorOfAng(338, 8), 0);
}

TEST(guardgame, sectores_y_rampa_de_velocidad) {
  CHECK_EQ(guardSectors(0), 4);
  CHECK_EQ(guardSectors(GUARD_SECTORS_6_AT - 1), 4);
  CHECK_EQ(guardSectors(GUARD_SECTORS_6_AT), 6);
  CHECK_EQ(guardSectors(GUARD_SECTORS_8_AT - 1), 6);
  CHECK_EQ(guardSectors(GUARD_SECTORS_8_AT), 8);
  CHECK_EQ(guardFlightMs(0), GUARD_FLIGHT_START_MS);
  CHECK_EQ(guardGapMs(0), GUARD_GAP_START_MS);
  CHECK_EQ(guardFlightMs(GUARD_SPEED_TOP_AT), GUARD_FLIGHT_MIN_MS);
  CHECK_EQ(guardGapMs(GUARD_SPEED_TOP_AT), GUARD_GAP_MIN_MS);
  CHECK_EQ(guardFlightMs(GUARD_MAX_SHOTS), GUARD_FLIGHT_MIN_MS);
  CHECK_EQ(guardGapMs(GUARD_MAX_SHOTS), GUARD_GAP_MIN_MS);
  for (uint16_t i = 1; i <= GUARD_SPEED_TOP_AT; i++) {  // solo se acelera
    CHECK(guardFlightMs(i) <= guardFlightMs(i - 1));
    CHECK(guardGapMs(i) <= guardGapMs(i - 1));
  }
  // los vuelos se acortan menos que el hueco minimo: un disparo nunca adelanta al anterior
  CHECK(guardFlightMs(0) - guardFlightMs(1) < GUARD_GAP_MIN_MS);
}

struct ShotRec { uint16_t idx; int16_t ang; uint8_t n; uint32_t t0; };

// el calendario entero de una semilla (sin vidas que lo corten): cada disparo cuando sale
static std::vector<ShotRec> schedule(uint32_t seed) {
  GuardState c;
  guardStart(c, seed);
  std::vector<ShotRec> out;
  while (c.spawned < GUARD_MAX_SHOTS) {
    uint16_t before = c.spawned;
    guardStep(c);
    c.misses = 0;  // que no se acabe
    for (uint8_t k = 0; k < GUARD_SLOTS; k++) {
      const GuardShot &s = c.shots[k];
      if (s.live && s.idx >= before) out.push_back({ s.idx, s.ang, s.n, s.t0 });
    }
  }
  return out;
}

TEST(guardgame, misma_semilla_mismo_calendario_y_parejas_solo_desde_su_disparo) {
  int pairs = 0;
  for (uint32_t seed = 1; seed <= 30; seed++) {
    std::vector<ShotRec> a = schedule(seed), b = schedule(seed);
    CHECK_EQ(a.size(), (size_t)GUARD_MAX_SHOTS);
    CHECK_EQ(a.size(), b.size());
    for (size_t i = 0; i < a.size() && i < b.size(); i++) {
      CHECK_EQ(a[i].idx, (uint16_t)i);  // salen en orden
      CHECK_EQ(a[i].ang, b[i].ang);
      CHECK_EQ(a[i].t0, b[i].t0);
      CHECK_EQ(a[i].ang % (360 / a[i].n), 0);
      bool second = i > 0 && a[i].t0 == a[i - 1].t0 + GUARD_DOUBLE_STAGGER_MS;
      if (second) {  // el segundo de una pareja: desde su disparo, otro sector, los sectores del primero
        pairs++;
        CHECK(a[i - 1].idx >= GUARD_DOUBLE_FROM);
        CHECK(a[i].ang != a[i - 1].ang);
        CHECK_EQ(a[i].n, a[i - 1].n);
      } else {
        CHECK_EQ(a[i].n, guardSectors(a[i].idx));
        if (i > 0) CHECK(a[i].t0 >= a[i - 1].t0 + GUARD_GAP_MIN_MS);
      }
    }
  }
  CHECK(pairs > 0);
  // otra semilla, otro calendario
  std::vector<ShotRec> x = schedule(1), y = schedule(2);
  bool differ = false;
  for (size_t i = 0; i < x.size() && i < y.size(); i++) differ = differ || x[i].ang != y[i].ang;
  CHECK(differ);
}

TEST(guardgame, perfecto_bien_y_fallo_en_los_bordes_de_la_ventana) {
  const uint32_t t0 = 100, flight = 1000;
  const uint32_t imp = t0 + GUARD_WARN_MS + flight;
  struct Case { uint32_t tapBefore; uint8_t grade; };
  const Case cases[] = {
    { 10, GG_PERFECT },
    { GUARD_PERFECT_MS, GG_PERFECT },
    { GUARD_PERFECT_MS + 10, GG_GOOD },
    { GUARD_SHIELD_MS - 10, GG_GOOD },
    { GUARD_SHIELD_MS, GG_MISS },  // el arco ya se habia bajado
  };
  for (const Case &c : cases) {
    GuardState g = oneShot(90, 4, t0, flight);
    advTo(g, imp - c.tapBefore, 10);
    CHECK(guardTapAngle(g, 90) >= 0);
    advTo(g, imp + 10, 10);
    CHECK_EQ(g.lastGrade, c.grade);
    CHECK_EQ(g.lastGradeT, imp);
    CHECK_EQ(g.misses, (uint8_t)(c.grade == GG_MISS ? 1 : 0));
    CHECK_EQ(g.blocks, (uint16_t)(c.grade == GG_MISS ? 0 : 1));
    CHECK_EQ(g.perfects, (uint16_t)(c.grade == GG_PERFECT ? 1 : 0));
    CHECK_EQ(g.score, (uint16_t)guardPoints(c.grade, 1));
  }
  // el sector de al lado no para nada
  GuardState g = oneShot(90, 4, t0, flight);
  advTo(g, imp - 50, 10);
  guardTapAngle(g, 180);
  advTo(g, imp + 10, 10);
  CHECK_EQ(g.lastGrade, GG_MISS);
  // levantado despues del impacto tampoco
  GuardState h = oneShot(90, 4, t0, flight);
  advTo(h, imp, 10);
  guardTapAngle(h, 90);
  advTo(h, imp + 10, 10);
  CHECK_EQ(h.lastGrade, GG_MISS);
}

TEST(guardgame, un_arco_a_la_vez_y_el_que_no_para_nada_rompe_el_combo) {
  GuardState g = oneShot(0, 4, 100);
  g.combo = 4;
  advTo(g, 500, 10);
  guardTapAngle(g, 90);  // arco a la derecha
  CHECK(g.shieldUp);
  CHECK_EQ(g.shieldAng, 90);
  guardTapAngle(g, 270);  // otro toque lo mueve: el de la derecha no paro nada
  CHECK_EQ(g.shieldAng, 270);
  CHECK_EQ(g.whiffs, (uint16_t)1);
  CHECK_EQ(g.combo, (uint8_t)0);
  CHECK_EQ(g.misses, (uint8_t)0);  // sin quitar vida
  advTo(g, 500 + GUARD_SHIELD_MS + 10, 10);  // y el de la izquierda se baja solo, sin parar nada: otro
  CHECK(!g.shieldUp);
  CHECK_EQ(g.whiffs, (uint16_t)2);
  CHECK_EQ(g.misses, (uint8_t)0);
  // un arco que para un disparo no cuenta como fallo de escudo al bajarse ni al moverse
  GuardState h = oneShot(0, 4, 100, 1000);
  uint32_t imp = 100 + GUARD_WARN_MS + 1000;
  advTo(h, imp - 50, 10);
  guardTapAngle(h, 0);
  advTo(h, imp + 10, 10);
  CHECK_EQ(h.blocks, (uint16_t)1);
  guardTapAngle(h, 90);
  CHECK_EQ(h.whiffs, (uint16_t)0);
}

// un estado con un disparo de antes aun en el aire (n0 sectores) y uno nuevo avisando (n1 sectores, angulo ang1): el
// cambio de 4 a 6 o de 6 a 8. Tocar dentro de la cuna dibujada del nuevo lo tiene que parar
static GuardState transition(int16_t ang0, uint8_t n0, int16_t ang1, uint8_t n1) {
  GuardState g;
  guardStart(g, 1);
  g.spawned = GUARD_MAX_SHOTS;
  g.t = 1000;
  GuardShot &a = g.shots[0];
  a.live = true; a.n = n0; a.ang = ang0; a.idx = 5; a.t0 = 0; a.flight = 1500;  // impacto en 1750
  GuardShot &b = g.shots[1];
  b.live = true; b.n = n1; b.ang = ang1; b.idx = 6; b.t0 = 900; b.flight = 1000;  // impacto en 2150
  return g;
}

TEST(guardgame, al_cambiar_de_sectores_el_toque_sigue_la_cuna_del_disparo) {
  // 6 -> 8: el viejo (6 sectores) abajo; el nuevo a 45 grados avisa sobre 22,5-67,5. Un toque a 25 grados (con la regla
  // del mas antiguo, la cuna de 0 de 6 sectores) levanta el arco del nuevo
  GuardState g = transition(180, 6, 45, 8);
  CHECK_EQ(guardCurSectors(g), 6);
  CHECK(guardTapAngle(g, 25) >= 0);
  CHECK_EQ(g.shieldAng, 45);
  CHECK_EQ(g.shieldN, 8);
  advTo(g, 1750, 10);  // el viejo llega sin arco: fallo
  CHECK_EQ(g.misses, (uint8_t)1);
  GuardState h = transition(180, 6, 45, 8);
  advTo(h, 2150 - 60, 10);
  guardTapAngle(h, 25);
  advTo(h, 2160, 10);
  CHECK_EQ(h.lastGrade, GG_PERFECT);
  CHECK_EQ(h.blocks, (uint16_t)1);
  // 4 -> 6: el nuevo a 60 grados (cuna 30-90), un toque a 35 (con 4 sectores, la cuna de 0)
  GuardState k = transition(270, 4, 60, 6);
  advTo(k, 2150 - 60, 10);
  CHECK(guardTapAngle(k, 35) >= 0);
  CHECK_EQ(k.shieldAng, 60);
  CHECK_EQ(k.shieldN, 6);
  advTo(k, 2160, 10);
  CHECK_EQ(k.blocks, (uint16_t)1);
  // fuera de cualquier cuna viva: la regla de siempre (los sectores del mas antiguo)
  GuardState m = transition(180, 6, 45, 8);
  guardTapAngle(m, 300);
  CHECK_EQ(m.shieldN, 6);
  CHECK_EQ(m.shieldAng, 300);
  // dentro de la cuna del viejo, con sus sectores
  GuardState o = transition(180, 6, 45, 8);
  guardTapAngle(o, 200);
  CHECK_EQ(o.shieldAng, 180);
  CHECK_EQ(o.shieldN, 6);
}

// v4.12: al pasar a 6 y a 8 sectores, primero se resuelve lo que vuela; despues una pausa de GUARD_SECTOR_PAUSE_MS sin
// disparos, que no cuesta vidas ni rompe el combo ni cambia los 40 disparos
TEST(guardgame, el_cambio_de_sectores_espera_y_hace_una_pausa) {
  for (uint32_t seed : { 4u, 21u, 333u }) {
    for (uint32_t frame : { 10u, 60u }) {
      GuardState g;
      guardStart(g, seed);
      std::vector<bool> done(GUARD_MAX_SHOTS, false);
      int pauses = 0;
      uint32_t lastPause = 0;
      while (!guardDone(g)) {
        // el jugador perfecto, a pasos de 10 ms para ver cada paso de la pausa
        int best = -1;
        for (uint8_t k = 0; k < GUARD_SLOTS; k++)
          if (g.shots[k].live && !done[g.shots[k].idx] && (best < 0 || guardImpactAt(g.shots[k]) < guardImpactAt(g.shots[best]))) best = k;
        if (best >= 0 && g.t == guardImpactAt(g.shots[best]) - 60) {
          done[g.shots[best].idx] = true;
          guardTapAngle(g, g.shots[best].ang);
        }
        uint16_t before = g.spawned;
        advTo(g, g.t + 10, frame);
        if (guardInSectorPause(g)) {
          CHECK(!guardAnyLive(g));             // nada en el aire durante la pausa
          CHECK_EQ(g.spawned, before);         // y no sale nada
          CHECK_EQ(guardTapAngle(g, 90), -1);  // los toques no cuentan
          if (g.pauseStart != lastPause) {
            pauses++;
            lastPause = g.pauseStart;
            CHECK_EQ(g.pauseUntil - g.pauseStart, (uint32_t)GUARD_SECTOR_PAUSE_MS);
            CHECK(g.spawned == GUARD_SECTORS_6_AT || g.spawned == GUARD_SECTORS_8_AT || g.spawned == GUARD_SECTORS_8_AT + 1);
            CHECK_EQ(g.secN, guardSectors(g.spawned));
            CHECK(guardSectorAnim(g) >= 0.0f);
          }
        }
        if (g.pauseUntil && g.t >= g.pauseStart + GUARD_SECTOR_ANIM_MS) CHECK(guardSectorAnim(g) < 0.0f);
      }
      CHECK_EQ(pauses, 2);
      CHECK_EQ(g.spawned, (uint16_t)GUARD_MAX_SHOTS);
      CHECK_EQ(g.misses, (uint8_t)0);
      CHECK_EQ(g.bestCombo, (uint8_t)GUARD_MAX_SHOTS);  // la pausa no rompe el combo
      CHECK_EQ(g.whiffs, (uint16_t)0);
    }
  }
}

// v4.12: el impacto es cuando el CENTRO del disparo llega al anillo: el progreso dibujado es 1 justo entonces
TEST(guardgame, el_impacto_es_con_el_centro_en_el_anillo) {
  GuardState g = oneShot(0, 4, 100, 1000);
  uint32_t imp = 100 + GUARD_WARN_MS + 1000;
  advTo(g, imp - 10, 10);
  CHECK(guardShotProgress(g, g.shots[0]) < 1.0f);
  CHECK_EQ(g.misses, (uint8_t)0);
  advTo(g, imp, 10);
  CHECK_EQ(g.misses, (uint8_t)1);
  CHECK_EQ(g.lastGradeT, imp);
  // la velocidad de antes (1600 ms del borde a tocar el anillo con el borde, 8 px antes) se mantiene: los vuelos son los
  // de antes por (GUARD_RIM_R - GUARD_SHIELD_R) / (GUARD_RIM_R - GUARD_SHIELD_R - 8), con un paso de margen
  CHECK(std::abs((int)GUARD_FLIGHT_START_MS - (int)(1600 * (GUARD_RIM_R - GUARD_SHIELD_R) / (GUARD_RIM_R - GUARD_SHIELD_R - 8))) <= 10);
  CHECK(std::abs((int)GUARD_FLIGHT_MIN_MS - (int)(750 * (GUARD_RIM_R - GUARD_SHIELD_R) / (GUARD_RIM_R - GUARD_SHIELD_R - 8))) <= 10);
}

TEST(guardgame, el_combo_suma_desde_su_bloqueo) {
  CHECK_EQ(guardPoints(GG_PERFECT, 1), (uint8_t)GUARD_PTS_PERFECT);
  CHECK_EQ(guardPoints(GG_GOOD, GUARD_COMBO_FROM - 1), (uint8_t)GUARD_PTS_GOOD);
  CHECK_EQ(guardPoints(GG_GOOD, GUARD_COMBO_FROM), (uint8_t)(GUARD_PTS_GOOD + GUARD_COMBO_BONUS));
  CHECK_EQ(guardPoints(GG_MISS, 9), (uint8_t)0);
  CHECK(GUARD_PTS_PERFECT > GUARD_PTS_GOOD);  // parar en la ultima ventana vale mas
}

TEST(guardgame, tres_fallos_acaban_y_lo_ganado_se_queda) {
  GuardState g = perfectPlayer(5, 20);
  CHECK(guardDone(g));
  // a medias: bloquea unos cuantos y luego deja de tocar
  GuardState h;
  guardStart(h, 9);
  std::vector<bool> done(GUARD_MAX_SHOTS, false);
  while (!guardDone(h)) {
    int best = -1;
    for (uint8_t k = 0; k < GUARD_SLOTS; k++)
      if (h.shots[k].live && !done[h.shots[k].idx] && (best < 0 || guardImpactAt(h.shots[k]) < guardImpactAt(h.shots[best]))) best = k;
    if (best < 0 || h.blocks >= 6) { advTo(h, h.t + 20, 20); continue; }
    const GuardShot s = h.shots[best];
    uint32_t tapAt = guardImpactAt(s) - 60;
    if (h.t < tapAt) { advTo(h, tapAt, 20); continue; }
    done[s.idx] = true;
    guardTapAngle(h, s.ang);
  }
  CHECK_EQ(h.misses, (uint8_t)GUARD_LIVES);
  CHECK(h.spawned < GUARD_MAX_SHOTS);  // acabo antes de los 40
  CHECK_EQ(h.blocks, (uint16_t)6);
  CHECK(h.score >= 6 * GUARD_PTS_GOOD);  // lo ganado sigue ahi: el premio sale de score (Pet::guardResult)
  uint16_t sc = h.score;
  guardAdvance(h, 5000);  // acabada, ni avanza ni cambia
  CHECK_EQ(h.score, sc);
  CHECK_EQ(guardTapAngle(h, 0), -1);
}

TEST(guardgame, los_40_disparos_acaban_la_sesion) {
  GuardState g = perfectPlayer(31, 10);
  CHECK(guardDone(g));
  CHECK_EQ(g.spawned, (uint16_t)GUARD_MAX_SHOTS);
  CHECK_EQ(g.misses, (uint8_t)0);
  CHECK_EQ(g.blocks, (uint16_t)GUARD_MAX_SHOTS);
  CHECK_EQ(guardShotsLeft(g), (uint16_t)0);
  // promesa de diseno (docs/NEW_GAMES.md, GUARD: "~45-50 s for a good player"; con los numeros de v4.11 sale ~40 s):
  // una sesion entera dura entre 30 y 55 s. Si cambia el ritmo (GUARD_GAP_*, GUARD_FLIGHT_*), revisar la promesa
  CHECK_RANGE(g.t, 30000u, 55000u);
}

TEST(guardgame, igual_a_10ms_que_a_60ms_por_frame) {
  for (uint32_t seed : { 3u, 17u, 99u }) {
    GuardState a = perfectPlayer(seed, 10, 100), b = perfectPlayer(seed, 60, 100);
    CHECK_EQ(a.t, b.t);
    CHECK_EQ(a.score, b.score);
    CHECK_EQ(a.blocks, b.blocks);
    CHECK_EQ(a.perfects, b.perfects);
    CHECK_EQ(a.misses, b.misses);
  }
}

TEST(guardgame, un_frame_tardio_cuenta_como_mucho_250ms) {
  GuardState g;
  guardStart(g, 1);
  guardAdvance(g, 5000);
  CHECK_EQ(g.t, (uint32_t)GUARD_LATE_MAX_MS);
}

TEST(guardgame, def_por_puntos_con_tope) {
  CHECK_EQ(guardGain(0), (uint8_t)0);
  CHECK_EQ(guardGain(GUARD_PTS_PER_DEF - 1), (uint8_t)0);
  CHECK_EQ(guardGain(GUARD_PTS_PER_DEF), (uint8_t)1);
  CHECK_EQ(guardGain(10 * GUARD_PTS_PER_DEF), (uint8_t)10);
  CHECK_EQ(guardGain(60000), (uint8_t)DEF_GAIN_MAX);
}

// promesa de diseno (docs/NEW_GAMES.md, decisiones 2026-12-06): un jugador que para cada disparo a tiempo llega al tope
// de DEF por sesion (18), y uno que aporrea los sectores por turno se queda por debajo de un tercio
TEST(guardgame, el_perfecto_llega_al_tope_y_el_que_aporrea_no) {
  for (uint32_t seed = 1; seed <= 20; seed++) {
    GuardState g = perfectPlayer(seed * 7919, 20);
    CHECK_EQ(g.misses, (uint8_t)0);
    CHECK_EQ(g.perfects, (uint16_t)GUARD_MAX_SHOTS);
    CHECK_EQ(guardGain(g.score), (uint8_t)DEF_GAIN_MAX);
    // solo BIEN (levantado pronto) tambien bloquea todo, con menos puntos
    GuardState h = perfectPlayer(seed * 7919, 20, GUARD_PERFECT_MS + 60);
    CHECK_EQ(h.blocks, (uint16_t)GUARD_MAX_SHOTS);
    CHECK_EQ(h.perfects, (uint16_t)0);
    CHECK(h.score < g.score);
    for (uint32_t every : { 90u, 150u, 250u }) {
      GuardState m = masher(seed * 7919, every);
      CHECK_EQ(m.misses, (uint8_t)GUARD_LIVES);
      CHECK(guardGain(m.score) < DEF_GAIN_MAX / 3);
    }
  }
}
