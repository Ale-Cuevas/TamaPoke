// PWR mantenido en la 1.75C: apagado en deep sleep a los PWR_SOFTOFF_MS (pwrhold.h, v4.28).
#include "framework.h"
#include "../pwrhold.h"

// el loop lee las interrupciones del PMU cada 250 ms
static const uint32_t POLL = 250;

// pulsa en t0, la larga llega a los PWR_LONG_IRQ_MS, se suelta en t0 + holdMs. Devuelve el millis del
// apagado, o 0 si no apaga
static uint32_t hold(PwrHold &h, uint32_t t0, uint32_t holdMs) {
  uint32_t longAt = t0 + PWR_LONG_IRQ_MS, relAt = t0 + holdMs;
  bool pressSeen = false, longSeen = false, relSeen = false;
  for (uint32_t i = 1; i <= 20000 / POLL; i++) {
    uint32_t t = t0 + i * POLL;
    bool press = !pressSeen;
    pressSeen = true;
    bool lg = !longSeen && holdMs >= PWR_LONG_IRQ_MS && (int32_t)(t - longAt) >= 0;
    if (lg) longSeen = true;
    bool rel = !relSeen && (int32_t)(t - relAt) >= 0;
    if (rel) relSeen = true;
    if (h.update(press, rel, lg, t)) return t;
  }
  return 0;
}

TEST(pwrhold, una_pulsacion_corta_no_apaga) {
  PwrHold h;
  CHECK(hold(h, 1000, 200) == 0);
}

TEST(pwrhold, mantenida_menos_del_umbral_no_apaga) {
  PwrHold h;
  CHECK(hold(h, 1000, PWR_SOFTOFF_MS - 2 * POLL) == 0);
  CHECK(!h.held);
}

TEST(pwrhold, mantenida_apaga_a_los_PWR_SOFTOFF_MS_una_vez) {
  PwrHold h;
  uint32_t at = hold(h, 1000, 9000);
  CHECK(at >= 1000 + PWR_SOFTOFF_MS);  // nunca antes de los 4 s
  CHECK(at < 1000 + PWR_SOFTOFF_MS + 2 * POLL);  // una lectura de retraso como mucho (y la de la larga)
  CHECK(!h.update(false, false, false, at + POLL));  // no se repite
}

TEST(pwrhold, soltar_tras_la_larga_cancela_con_cualquier_flanco) {
  // tras la larga, el flanco que llegue es soltar aunque el PMU lo diera como "pulsar"
  PwrHold h;
  CHECK(!h.update(true, false, false, 1250));
  CHECK(!h.update(false, false, true, 2750));
  CHECK(h.held);
  CHECK(!h.update(true, false, false, 3500));
  CHECK(!h.held);
  for (uint32_t t = 3750; t < 9000; t += POLL) CHECK(!h.update(false, false, false, t));
}

TEST(pwrhold, larga_y_soltar_en_la_misma_lectura_no_apaga) {
  // un loop parado guardando junta la larga y el soltar en una lectura
  PwrHold h;
  CHECK(!h.update(false, true, true, 3000));
  for (uint32_t t = 3250; t < 9000; t += POLL) CHECK(!h.update(false, false, false, t));
}

TEST(pwrhold, pulsar_y_larga_en_la_misma_lectura_si_cuenta) {
  PwrHold h;
  CHECK(!h.update(true, false, true, 3000));
  CHECK(h.held);
  CHECK(h.update(false, false, false, 3000 - PWR_LONG_IRQ_MS + PWR_SOFTOFF_MS));
}

TEST(pwrhold, el_reloj_de_millis_puede_dar_la_vuelta) {
  PwrHold h;
  uint32_t t0 = 0xFFFFFFFFu - 2000;
  CHECK(hold(h, t0, 9000) != 0);
}

// ---- encender tras el apagado y la deriva del reloj

// tecla mantenida holdMs desde el arranque: true si enciende
static bool wake(uint32_t holdMs) {
  uint32_t t = 0;
  return pwrOnHeld([&] { return t < holdMs; }, [&] { return t; }, [&] { t += 10; });
}

TEST(pwrhold, un_toque_no_enciende) {
  CHECK(!wake(0));
  CHECK(!wake(200));
  CHECK(!wake(PWR_ON_HOLD_MS - 20));
}

TEST(pwrhold, mantenida_PWR_ON_HOLD_MS_enciende) { CHECK(wake(PWR_ON_HOLD_MS + 20)); }

// por debajo del umbral de la larga, soltar daria una pulsacion corta (salvapantallas)
TEST(pwrhold, encender_exige_mas_que_la_pulsacion_larga_del_pmu) { CHECK(PWR_ON_HOLD_MS >= PWR_LONG_IRQ_MS); }

TEST(pwrhold, la_deriva_del_sueno_se_descuenta) {
  const uint32_t since = 1800000000UL, real = 100000;
  const uint32_t shown = real + (uint32_t)((uint64_t)real * SOFTOFF_DRIFT_PPM / 1000000UL);
  const uint32_t fixed = offClockFix(since, since + shown);
  CHECK(fixed >= since + real - 1 && fixed <= since + real + 1);
}

TEST(pwrhold, sin_hora_al_apagar_no_se_corrige) {
  CHECK(offClockFix(0, 1800000000UL) == 1800000000UL);
  CHECK(offClockFix(1800000000UL, 1800000000UL) == 1800000000UL);
  CHECK(offClockFix(1800000000UL, 0) == 0);
}
