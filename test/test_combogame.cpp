// Los combos (combogame.h, FUE v3.29): el Simon de golpes.
#include "framework.h"
#include "../combogame.h"
#include <cmath>
#include "../yard_ui.h"  // Y_CX, Y_CY, Y_SAFE_R: el circulo util

// avanza el reloj hasta el turno del jugador; devuelve cuantos golpes se iluminaron
static int runDemo(ComboState &c) {
  int lit = 0, guard = 0;
  while (c.phase != CB_INPUT && c.phase != CB_OVER && guard++ < 10000) {
    uint8_t e = comboAdvance(c, 20);
    if (e == CBE_DEMO_LIT) {
      lit++;
      CHECK_EQ(comboDemoLit(c), (int8_t)c.seq[c.idx]);  // se ve la zona del golpe que toca
    }
  }
  return lit;
}

// repite bien la ronda entera; devuelve el ultimo suceso
static uint8_t playRound(ComboState &c) {
  uint8_t e = CBE_NONE;
  uint8_t n = comboLen(c.round);
  for (uint8_t i = 0; i < n; i++) e = comboInput(c, c.seq[i]);
  return e;
}

TEST(combogame, la_serie_es_valida_y_sale_igual_con_la_misma_semilla) {
  for (uint32_t seed = 1; seed < 200; seed++) {
    ComboState a, b;
    comboStart(a, seed);
    comboStart(b, seed);
    for (uint8_t i = 0; i < COMBO_SEQ_MAX; i++) {
      CHECK(a.seq[i] < PUNCH_KINDS);
      CHECK_EQ(a.seq[i], b.seq[i]);
      if (i >= 2) CHECK(!(a.seq[i] == a.seq[i - 1] && a.seq[i] == a.seq[i - 2]));  // nunca tres iguales
    }
    CHECK_EQ(a.round, (uint8_t)1);
    CHECK_EQ(a.phase, (uint8_t)CB_PAUSE);
    CHECK_EQ(a.score, (uint16_t)0);
  }
}

TEST(combogame, cada_ronda_un_golpe_mas_y_la_demostracion_se_acelera) {
  CHECK_EQ(comboLen(1), (uint8_t)COMBO_START_LEN);
  CHECK_EQ(comboLen(2), (uint8_t)(COMBO_START_LEN + 1));
  CHECK_EQ(comboLen(COMBO_MAX_ROUNDS), (uint8_t)COMBO_SEQ_MAX);
  CHECK_EQ(comboDemoOnMs(1), (uint32_t)COMBO_DEMO_ON_MS);
  for (uint8_t r = 1; r < 40; r++) {
    CHECK(comboDemoOnMs(r + 1) <= comboDemoOnMs(r));
    CHECK(comboDemoOnMs(r) >= COMBO_DEMO_ON_MIN_MS);
  }
  CHECK_EQ(comboDemoOnMs(200), (uint32_t)COMBO_DEMO_ON_MIN_MS);
}

TEST(combogame, ensena_la_serie_y_luego_es_el_turno_del_jugador) {
  ComboState c;
  comboStart(c, 7);
  CHECK_EQ(comboAdvance(c, COMBO_ROUND_PAUSE_MS - 1), (uint8_t)CBE_NONE);
  CHECK_EQ(comboDemoLit(c), (int8_t)-1);  // en la pausa no se ilumina nada
  CHECK_EQ(comboInput(c, c.seq[0]), (uint8_t)CBE_NONE);  // tocar antes de tiempo no cuenta
  CHECK_EQ(runDemo(c), (int)COMBO_START_LEN);  // el primer golpe se ilumina al acabar la pausa
  CHECK_EQ(c.phase, (uint8_t)CB_INPUT);
  CHECK_EQ(c.score, (uint16_t)0);
}

TEST(combogame, repetirla_bien_pasa_de_ronda) {
  ComboState c;
  comboStart(c, 9);
  runDemo(c);
  CHECK_EQ(comboInput(c, c.seq[0]), (uint8_t)CBE_OK);
  CHECK_EQ(c.score, (uint16_t)1);
  CHECK_EQ(comboInput(c, c.seq[1]), (uint8_t)CBE_OK);
  CHECK_EQ(comboInput(c, c.seq[2]), (uint8_t)CBE_ROUND);
  CHECK_EQ(c.round, (uint8_t)2);
  CHECK_EQ(c.phase, (uint8_t)CB_PAUSE);
  CHECK_EQ(runDemo(c), (int)comboLen(2));
  CHECK_EQ(playRound(c), (uint8_t)CBE_ROUND);
  CHECK_EQ(c.score, comboScoreAfter(2));
}

TEST(combogame, un_golpe_equivocado_acaba_con_lo_acertado) {
  ComboState c;
  comboStart(c, 3);
  runDemo(c);
  comboInput(c, c.seq[0]);
  uint8_t bad = (uint8_t)((c.seq[1] + 1) % PUNCH_KINDS);
  CHECK_EQ(comboInput(c, bad), (uint8_t)CBE_WRONG);
  CHECK(comboDone(c));
  CHECK_EQ(c.wrong, bad);
  CHECK_EQ(c.score, (uint16_t)1);
  CHECK_EQ(comboInput(c, c.seq[1]), (uint8_t)CBE_NONE);
  CHECK_EQ(comboAdvance(c, 10000), (uint8_t)CBE_NONE);
}

TEST(combogame, sin_tocar_se_acaba_el_tiempo) {
  ComboState c;
  comboStart(c, 5);
  runDemo(c);
  comboInput(c, c.seq[0]);
  CHECK_EQ(comboAdvance(c, COMBO_INPUT_MS - 1), (uint8_t)CBE_NONE);
  CHECK_EQ(comboInput(c, c.seq[1]), (uint8_t)CBE_OK);  // cada golpe reinicia el reloj
  CHECK_EQ(comboAdvance(c, COMBO_INPUT_MS - 1), (uint8_t)CBE_NONE);
  CHECK_EQ(comboAdvance(c, 1), (uint8_t)CBE_TIMEOUT);
  CHECK(comboDone(c));
  CHECK(c.timedOut);
  CHECK_EQ(c.score, (uint16_t)2);
}

TEST(combogame, tras_la_ultima_ronda_se_acaba_completo) {
  ComboState c;
  comboStart(c, 11);
  for (uint8_t r = 1; r <= COMBO_MAX_ROUNDS; r++) {
    runDemo(c);
    CHECK_EQ(playRound(c), (uint8_t)(r == COMBO_MAX_ROUNDS ? CBE_CLEAR : CBE_ROUND));
  }
  CHECK(comboDone(c));
  CHECK(c.cleared);
  CHECK_EQ(c.score, comboScoreAfter(COMBO_MAX_ROUNDS));
}

TEST(combogame, zonas_de_toque) {
  CHECK_EQ(comboZoneAt(COMBO_LEFT_X, COMBO_SIDE_Y), (int8_t)PUNCH_LEFT);
  CHECK_EQ(comboZoneAt(COMBO_RIGHT_X, COMBO_SIDE_Y), (int8_t)PUNCH_RIGHT);
  CHECK_EQ(comboZoneAt(COMBO_UPPER_X, COMBO_UPPER_Y), (int8_t)PUNCH_UPPER);
  CHECK_EQ(comboZoneAt(COMBO_CX, 200), (int8_t)-1);  // el bicho, en el centro: nada
  // todo el circulo dibujado de cada zona cuenta como esa zona
  const int Z[3][2] = { { COMBO_LEFT_X, COMBO_SIDE_Y }, { COMBO_RIGHT_X, COMBO_SIDE_Y }, { COMBO_UPPER_X, COMBO_UPPER_Y } };
  for (int k = 0; k < 3; k++)
    for (int dy = -COMBO_ZONE_R; dy <= COMBO_ZONE_R; dy += 4)
      for (int dx = -COMBO_ZONE_R; dx <= COMBO_ZONE_R; dx += 4)
        if (dx * dx + dy * dy <= COMBO_ZONE_R * COMBO_ZONE_R)
          CHECK_EQ(comboZoneAt(Z[k][0] + dx, Z[k][1] + dy), (int8_t)k);
  // y queda dentro del circulo util de la pantalla
  for (int k = 0; k < 3; k++) {
    float d = std::sqrt((float)((Z[k][0] - Y_CX) * (Z[k][0] - Y_CX) + (Z[k][1] - Y_CY) * (Z[k][1] - Y_CY)));
    CHECK(d + COMBO_ZONE_R <= Y_SAFE_R);
  }
}

TEST(combogame, fue_por_golpes_con_tope) {
  CHECK_EQ(comboGain(0), (uint8_t)0);
  CHECK_EQ(comboGain(COMBO_PER_ATK * 4), (uint8_t)4);
  CHECK_EQ(comboGain(60000), (uint8_t)STR_GAIN_MAX);
  CHECK_EQ(comboScoreAfter(1), (uint16_t)COMBO_START_LEN);
}

// Promesa de diseno (no un mecanismo): el tope de FUE llega entre la 6.a y la 8.a ronda
TEST(combogame, el_tope_llega_entre_la_ronda_6_y_la_8) {
  CHECK(comboGain(comboScoreAfter(5)) < STR_GAIN_MAX);
  CHECK_EQ(comboGain(comboScoreAfter(8)), (uint8_t)STR_GAIN_MAX);
}
