// El saco que se balancea (swinggame.h, FUE v3.29).
#include "framework.h"
#include "../swinggame.h"
#include <cmath>

static bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) <= eps; }

static const float PI_F = 3.1415927f;

// ms hasta que la fase llegue a `target` (al ritmo de ahora)
static uint32_t msTo(const SwingState &s, float target) {
  float d = target - s.phase;
  return (uint32_t)std::lround(d * swingPeriodMs(s.score) / (2 * PI_F));
}

// avanza ms de reloj en frames de 20 ms (swingAdvance recorta un frame tardio)
static void adv(SwingState &s, uint32_t ms) {
  while (ms) {
    uint32_t d = ms > 20 ? 20 : ms;
    swingAdvance(s, d);
    ms -= d;
  }
}

// lleva el saco al centro de la pasada en curso (o de la siguiente, si ya lo paso)
static void toCentre(SwingState &s) {
  float k = std::ceil(s.phase / PI_F - 1e-4f);
  adv(s, msTo(s, k * PI_F));
}

// lleva el saco a `off` px del centro, antes de cruzarlo, en la pasada siguiente a la de ahora
static void toOffset(SwingState &s, float off) {
  toCentre(s);
  adv(s, msTo(s, s.phase + PI_F / 2) + 1);  // al extremo y un poco mas: pasada nueva
  toCentre(s);
  // atras desde el centro: angulo cuyo desplazamiento es off, sobre la fase
  float a = std::asin(off / SWING_ROPE_PX) / (SWING_AMP_DEG * 0.017453293f);
  s.phase -= std::fabs(std::asin(a));
}

TEST(swinggame, empieza_en_un_extremo_y_quieto_en_puntos) {
  SwingState s;
  swingStart(s);
  CHECK(near(swingOffsetPx(s), -SWING_ROPE_PX * std::sin(SWING_AMP_DEG * 0.017453293f), 0.01f));
  CHECK_EQ(s.score, (uint16_t)0);
  CHECK_EQ(s.pass, 0);
  CHECK(!swingDone(s));
  CHECK_EQ(swingPassesLeft(s), (uint16_t)SWING_MAX_PASSES);
}

TEST(swinggame, el_vaiven_se_acelera_con_los_puntos_y_tiene_tope) {
  CHECK(near(swingPeriodMs(0), SWING_PERIOD_START_MS));
  CHECK(near(swingPeriodMs(SWING_SPEED_TOP_AT), SWING_PERIOD_MIN_MS));
  CHECK(near(swingPeriodMs(60000), SWING_PERIOD_MIN_MS));
  for (uint16_t p = 0; p < SWING_SPEED_TOP_AT; p++) CHECK(swingPeriodMs(p + 1) < swingPeriodMs(p));
}

TEST(swinggame, notas_segun_la_distancia_al_centro) {
  CHECK_EQ(swingGradeAt(0), (uint8_t)SW_PERFECT);
  CHECK_EQ(swingGradeAt(SWING_PERFECT_PX), (uint8_t)SW_PERFECT);
  CHECK_EQ(swingGradeAt(-SWING_PERFECT_PX - 1), (uint8_t)SW_GOOD);
  CHECK_EQ(swingGradeAt(SWING_GOOD_PX), (uint8_t)SW_GOOD);
  CHECK_EQ(swingGradeAt(SWING_GOOD_PX + 1), (uint8_t)SW_MISS);
}

TEST(swinggame, en_el_centro_es_perfecto_y_un_segundo_toque_no_cuenta) {
  SwingState s;
  swingStart(s);
  toCentre(s);
  CHECK(std::fabs(swingOffsetPx(s)) < 2);
  CHECK_EQ(swingTap(s), (uint8_t)SW_PERFECT);
  CHECK_EQ(s.score, (uint16_t)SWING_PTS_PERFECT);
  CHECK_EQ(s.combo, (uint8_t)1);
  CHECK_EQ(swingTap(s), (uint8_t)SW_NONE);  // aun en la zona: ni bien ni mal (no se aporrea)
  CHECK_EQ(s.score, (uint16_t)SWING_PTS_PERFECT);
  CHECK_EQ(s.misses, (uint8_t)0);
}

TEST(swinggame, tocar_con_el_saco_lejos_es_fallo) {
  SwingState s;
  swingStart(s);  // en el extremo
  CHECK_EQ(swingTap(s), (uint8_t)SW_MISS);
  CHECK_EQ(s.misses, (uint8_t)1);
  CHECK_EQ(s.score, (uint16_t)0);
  // acertar en la pasada y despues tocar ya fuera de la zona: fallo
  toCentre(s);
  CHECK_EQ(swingTap(s), (uint8_t)SW_PERFECT);
  adv(s, msTo(s, s.phase + PI_F / 2) - 5);  // casi en el otro extremo, misma pasada
  CHECK_EQ(swingTap(s), (uint8_t)SW_MISS);
  CHECK_EQ(s.combo, (uint8_t)0);
}

TEST(swinggame, bien_dentro_de_la_zona_pero_lejos_del_centro) {
  SwingState s;
  swingStart(s);
  toCentre(s);
  float mid = (SWING_PERFECT_PX + SWING_GOOD_PX) / 2.0f;
  // atras hasta `mid` px del centro (antes de cruzarlo)
  float a = std::asin(mid / SWING_ROPE_PX) / (SWING_AMP_DEG * 0.017453293f);
  s.phase -= std::asin(a);
  CHECK(near(std::fabs(swingOffsetPx(s)), mid, 0.5f));
  CHECK_EQ(swingTap(s), (uint8_t)SW_GOOD);
  CHECK_EQ(s.score, (uint16_t)SWING_PTS_GOOD);
}

TEST(swinggame, tres_fallos_acaban) {
  SwingState s;
  swingStart(s);
  for (uint8_t i = 0; i < SWING_LIVES; i++) {
    CHECK(!swingDone(s));
    CHECK_EQ(swingTap(s), (uint8_t)SW_MISS);
  }
  CHECK(swingDone(s));
  CHECK_EQ(swingTap(s), (uint8_t)SW_NONE);
  uint16_t sc = s.score;
  adv(s, 5000);
  CHECK_EQ(s.score, sc);
}

TEST(swinggame, una_pasada_sin_acierto_rompe_el_combo) {
  SwingState s;
  swingStart(s);
  toCentre(s);
  swingTap(s);
  adv(s, msTo(s, s.phase + PI_F / 2) + 1);  // la pasada siguiente, sin tocar
  toCentre(s);
  CHECK_EQ(s.combo, (uint8_t)1);  // aun en la pasada siguiente: el combo sigue hasta que acabe
  adv(s, msTo(s, s.phase + PI_F / 2) + 2);  // acaba sin acierto
  CHECK_EQ(s.combo, (uint8_t)0);
  CHECK_EQ(s.misses, (uint8_t)0);  // pero no quita vida
}

TEST(swinggame, el_combo_suma_de_mas_desde_su_umbral) {
  SwingState s;
  swingStart(s);
  uint16_t want = 0;
  for (uint8_t i = 1; i <= SWING_COMBO_FROM + 2; i++) {
    toCentre(s);
    CHECK_EQ(swingTap(s), (uint8_t)SW_PERFECT);
    want += SWING_PTS_PERFECT + (i >= SWING_COMBO_FROM ? SWING_COMBO_BONUS : 0);
    CHECK_EQ(s.score, want);
    CHECK_EQ(s.combo, i);
    adv(s, msTo(s, s.phase + PI_F / 2) + 1);  // a la pasada siguiente
  }
  CHECK_EQ(s.bestCombo, (uint8_t)(SWING_COMBO_FROM + 2));
  CHECK_EQ(s.perfects, (uint16_t)(SWING_COMBO_FROM + 2));
}

TEST(swinggame, la_sesion_tiene_tope_de_pasadas_y_de_tiempo) {
  SwingState s;
  swingStart(s);
  uint32_t ms = 0;
  while (!swingDone(s) && ms < 600000) {
    swingAdvance(s, 60);
    ms += 60;
  }
  CHECK(swingDone(s));
  CHECK_EQ(s.pass, (int32_t)SWING_MAX_PASSES);
  CHECK_EQ(swingPassesLeft(s), (uint16_t)0);
  // sin tocar, a la velocidad de salida: SWING_MAX_PASSES medias oscilaciones (la 1.a empieza en un extremo)
  CHECK(ms <= (uint32_t)(SWING_MAX_PASSES * SWING_PERIOD_START_MS / 2) + 120);
}

TEST(swinggame, no_depende_del_ritmo_de_frames) {
  SwingState a, b;
  swingStart(a);
  swingStart(b);
  for (int i = 0; i < 100; i++) swingAdvance(a, 10);
  for (int i = 0; i < 20; i++) swingAdvance(b, 50);
  CHECK(near(a.phase, b.phase, 1e-3f));
  SwingState c;  // un frame muy tardio cuenta como mucho SWING_LATE_MAX_MS
  swingStart(c);
  swingAdvance(c, 10000);
  SwingState d;
  swingStart(d);
  swingAdvance(d, SWING_LATE_MAX_MS);
  CHECK(near(c.phase, d.phase));
}

TEST(swinggame, fue_por_puntos_con_tope) {
  CHECK_EQ(swingGain(0), (uint8_t)0);
  CHECK_EQ(swingGain(SWING_PTS_PER_ATK - 1), (uint8_t)0);
  CHECK_EQ(swingGain(SWING_PTS_PER_ATK * 5), (uint8_t)5);
  CHECK_EQ(swingGain(60000), (uint8_t)STR_GAIN_MAX);
}

// Promesa de diseno (no un mecanismo): una sesion entera sin fallar llega al tope de FUE aunque todo sea BIEN, y
// un jugador normal (aciertos BIEN en rachas de 4 y tres fallos tras unas 24 pasadas) se queda lejos, cerca de
// la mitad o menos
TEST(swinggame, un_buen_jugador_llega_al_tope_y_uno_normal_a_la_mitad) {
  SwingState s;
  swingStart(s);
  float mid = (SWING_PERFECT_PX + SWING_GOOD_PX) / 2.0f;
  while (!swingDone(s)) {
    toOffset(s, mid);
    if (swingDone(s)) break;
    CHECK_EQ(swingTap(s), (uint8_t)SW_GOOD);
  }
  CHECK_EQ(s.hits, (uint16_t)(SWING_MAX_PASSES - 1));  // la 1.a pasada se la salta toOffset
  CHECK_EQ(swingGain(s.score), (uint8_t)STR_GAIN_MAX);

  SwingState n;
  swingStart(n);
  uint8_t streak = 0;
  while (!swingDone(n)) {
    toOffset(n, mid);
    if (swingDone(n)) break;
    if (n.pass > 4 && ++streak > 4) {  // tras 4 aciertos, uno a destiempo
      streak = 0;
      adv(n, msTo(n, n.phase + PI_F / 2) - 5);  // casi en el extremo
      swingTap(n);
    } else {
      swingTap(n);
    }
  }
  CHECK_EQ(n.misses, (uint8_t)SWING_LIVES);
  uint8_t g = swingGain(n.score);
  CHECK(g >= STR_GAIN_MAX / 4 && g <= STR_GAIN_MAX * 2 / 3);
}
