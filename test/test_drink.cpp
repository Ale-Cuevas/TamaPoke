// La Bebida energetica (v3.33, drink.h): la ENE al maximo, DRINK_FULL_MIN sin bajar y DRINK_SLOW_MIN bajando
// DRINK_SLOW_DIV veces mas lento (con el resto guardado). La cuenta pura (fases, el resto, el reloj hacia atras), el
// cobro de la sesion de gimnasio, el uso en Pet (en vivo, apagada, guardada en "edrk"), el tope y la tienda. Los
// numeros salen de tuning.h.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "store_pull.h"
#include "../drink.h"
#include "../furn_use.h"
#include "../shop.h"

static const uint32_t DDAY = 21100;  // un dia cualquiera (numero de dia unix)
static uint32_t dat(uint32_t day, int h, int m = 0) { return day * 86400 + h * 3600 + m * 60; }
static const uint32_t FULL_MIN = DRINK_FULL_MIN, END_MIN = DRINK_FULL_MIN + DRINK_SLOW_MIN;

// bicho recien nacido (Charmander) a las h:00, NVS limpia, azar fijo en 99 (ni cacas ni juguete solo), sin sobrepeso
static void dBorn(Pet &p, int h = 9) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(0);
  mockSerialSilence(true);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.dbgClearGifts();
  p.items[IT_LURE] = 0;
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.setClock(dat(DDAY, h));
  mockForceRandom(99);
  p.weight = 0;
}

// n minutos en vivo (la comida y la alegria llenas: solo cuenta la ENE)
static void dLive(Pet &p, uint32_t n) {
  for (uint32_t i = 0; i < n; i++) {
    p.fullness = p.joy = 100;
    p.weight = 0;
    p.lastSeenEpoch += 60;
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

// ------------------------------------------------------------------ la cuenta pura
TEST(drink, las_fases_en_el_tiempo) {
  const uint32_t t0 = dat(DDAY, 10);
  CHECK_EQ(drinkPhase(0, t0), (uint8_t)DRK_NONE);  // sin bebida
  CHECK_EQ(drinkPhase(t0, 0), (uint8_t)DRK_NONE);  // sin hora
  CHECK_EQ(drinkPhase(t0, t0), (uint8_t)DRK_FULL);
  CHECK_EQ(drinkPhase(t0, t0 + FULL_MIN * 60 - 1), (uint8_t)DRK_FULL);
  CHECK_EQ(drinkPhase(t0, t0 + FULL_MIN * 60), (uint8_t)DRK_SLOW);
  CHECK_EQ(drinkPhase(t0, t0 + END_MIN * 60 - 1), (uint8_t)DRK_SLOW);
  CHECK_EQ(drinkPhase(t0, t0 + END_MIN * 60), (uint8_t)DRK_NONE);
  CHECK_EQ(drinkPhase(t0, t0 - 86400), (uint8_t)DRK_FULL);  // un reloj por detras: recien tomada, no mas
  // los minutos que quedan: a todo y a la fase
  CHECK_EQ(drinkMinLeft(t0, t0), (uint16_t)END_MIN);
  CHECK_EQ(drinkPhaseMinLeft(t0, t0), (uint16_t)FULL_MIN);
  CHECK_EQ(drinkPhaseMinLeft(t0, t0 + FULL_MIN * 60), (uint16_t)DRINK_SLOW_MIN);
  CHECK_EQ(drinkMinLeft(t0, t0 + 30), (uint16_t)END_MIN);  // hacia arriba
  CHECK_EQ(drinkMinLeft(t0, t0 + END_MIN * 60), (uint16_t)0);
  CHECK_EQ(drinkPhaseMinLeft(t0, t0 + END_MIN * 60), (uint16_t)0);
}

TEST(drink, la_fase_lenta_guarda_el_resto) {
  // -1 una y otra vez: 1 de cada DRINK_SLOW_DIV, ni 0 ni 1 siempre
  uint8_t acc = 0;
  int got = 0;
  for (int i = 0; i < 6 * DRINK_SLOW_DIV; i++) got += drinkCut(DRK_SLOW, acc, 1);
  CHECK_EQ(got, 6);
  CHECK_EQ(acc, (uint8_t)0);
  // una bajada grande: el cociente ya, el resto para la siguiente
  acc = 0;
  CHECK_EQ(drinkCut(DRK_SLOW, acc, DRINK_SLOW_DIV * 2 + 1), (uint8_t)2);
  CHECK_EQ(acc, (uint8_t)1);
  CHECK_EQ(drinkPeek(DRK_SLOW, acc, DRINK_SLOW_DIV - 1), (uint8_t)1);  // mirar no gasta
  CHECK_EQ(acc, (uint8_t)1);
  // mezcladas: la suma de lo que baja es la suma de todo / DRINK_SLOW_DIV (por abajo)
  acc = 0;
  const uint8_t ds[] = { 1, 2, 3, 1, 5, 2, 8, 1, 1 };
  int sum = 0;
  got = 0;
  for (uint8_t d : ds) {
    sum += d;
    got += drinkCut(DRK_SLOW, acc, d);
  }
  CHECK_EQ(got, sum / DRINK_SLOW_DIV);
  CHECK_EQ((int)acc, sum % DRINK_SLOW_DIV);
  // la 1.a hora no baja nada (ni toca el resto); sin bebida, todo (y el resto se olvida)
  CHECK_EQ(drinkCut(DRK_FULL, acc, 50), (uint8_t)0);
  CHECK_EQ((int)acc, sum % DRINK_SLOW_DIV);
  CHECK_EQ(drinkCut(DRK_NONE, acc, 7), (uint8_t)7);
  CHECK_EQ(acc, (uint8_t)0);
}

TEST(drink, el_reloj_hacia_atras_no_la_alarga) {
  const uint32_t t0 = dat(DDAY, 10);
  // llevaba 20 min y el reloj vuelve un dia atras: sigue con 20 min hechos
  uint32_t now = t0 + 20 * 60, back = now - 86400;
  uint32_t s = drinkRebase(t0, now, back);
  CHECK_EQ(s, back - 20 * 60);
  CHECK_EQ(drinkMinLeft(s, back), (uint16_t)(END_MIN - 20));
  // hacia delante, o sin bebida: nada
  CHECK_EQ(drinkRebase(t0, now, now + 3600), t0);
  CHECK_EQ(drinkRebase(0, now, back), 0u);
  // una hora anterior al inicio (sin la de antes): empieza ahora, no mas tarde
  CHECK_EQ(drinkRebase(t0, 0, t0 - 500), t0 - 500);
}

// ------------------------------------------------------------------ la sesion de gimnasio (pura)
TEST(drink, la_sesion_no_cobra_la_primera_hora_y_un_tercio_despues) {
  const uint32_t t0 = dat(DDAY, 10);
  uint8_t tr[3] = { 0, 0, 0 }, ene = 100, acc = 0;
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  DrinkRef dk = { t0, &acc };
  GymSess g, ref;
  gymsBegin(g, 5, t0, 3);
  gymsBegin(ref, 5, t0, 3);
  // lo que costaria cada toque sin bebida, de la sesion de referencia
  int raw = 0;
  uint8_t rtr[3] = { 0, 0, 0 }, rene = 100;
  uint8_t *rp[3] = { &rtr[0], &rtr[1], &rtr[2] };
  for (uint32_t m = 1; m <= 3 * 60; m++) {
    uint8_t before = rene;
    gymsAdvance(ref, t0 + m * 60, 100, rp, rene);
    gymsAdvance(g, t0 + m * 60, 100, p, ene, &dk);
    if (m < FULL_MIN) CHECK_EQ((int)ene, 100);  // la 1.a hora: nada
    if (m >= FULL_MIN && m < END_MIN) raw += before - rene;
    if (m == END_MIN - 1) CHECK_EQ((int)ene, 100 - raw / DRINK_SLOW_DIV);
  }
  CHECK_EQ(g.why, (uint8_t)GSE_TIME);
  for (int k = 0; k < 3; k++) CHECK_EQ(tr[k], rtr[k]);  // los mismos puntos
}

TEST(drink, con_poca_energia_la_sesion_sigue_con_la_bebida) {
  const uint32_t t0 = dat(DDAY, 10);
  uint8_t tr[3] = { 0, 0, 0 }, ene = GYM_SESSION_ENE_FLOOR + 1, acc = 0;
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  GymSess a, b;
  gymsBegin(a, 5, t0, 1);
  gymsBegin(b, 5, t0, 1);
  uint8_t ea = ene, eb = ene;
  DrinkRef dk = { t0, &acc };
  uint8_t tb[3] = { 0, 0, 0 };
  uint8_t *pb[3] = { &tb[0], &tb[1], &tb[2] };
  for (uint32_t m = 1; m <= 60; m++) {
    gymsAdvance(a, t0 + m * 60, 100, p, ea);
    gymsAdvance(b, t0 + m * 60, 100, pb, eb, &dk);
  }
  CHECK_EQ(a.why, (uint8_t)GSE_TIRED);  // sin bebida se cansa enseguida
  CHECK_EQ(b.why, (uint8_t)GSE_TIME);   // con ella dura la hora entera
  CHECK_EQ(eb, ene);
}

// ------------------------------------------------------------------ el tope y la tienda
TEST(drink, tope_paquete_y_precio_salen_de_tuning) {
  CHECK_EQ(itemCap(IT_EDRINK), (uint8_t)ENERGY_DRINK_MAX);
  CHECK_EQ(shopPackOf(IT_EDRINK), (uint8_t)ENERGY_DRINK_PACK);
  CHECK_EQ(priceOfItem(IT_EDRINK), (uint16_t)PRICE_ENERGY_DRINK);
  uint8_t cap = itemCap(IT_EDRINK);
  // como las bayas (v3.11): el paquete entra entero o no se compra
  CHECK_EQ(shopCheckItem(IT_EDRINK, 999, ENERGY_DRINK_MAX - ENERGY_DRINK_PACK, cap), SB_OK);
  CHECK_EQ(shopCheckItem(IT_EDRINK, 999, ENERGY_DRINK_MAX - ENERGY_DRINK_PACK + 1, cap), SB_FULL);
  CHECK_EQ(shopCheckItem(IT_EDRINK, PRICE_ENERGY_DRINK - 1, 0, cap), SB_BROKE);
  bool inShop = false;
  for (int k = 0; k < SHOP_ITEMS; k++) inShop |= SHOP_ORDER[k] == IT_EDRINK;
  CHECK(inShop);
}

TEST(drink, comprar_un_paquete_y_el_tope_al_encontrarlas) {
  Pet p;
  dBorn(p);
  p.setCoins(1000);
  CHECK(p.buyItem(IT_EDRINK));
  CHECK_EQ(p.items[IT_EDRINK], (uint8_t)ENERGY_DRINK_PACK);
  CHECK_EQ((int)p.coins, 1000 - PRICE_ENERGY_DRINK);
  p.items[IT_EDRINK] = ENERGY_DRINK_MAX - ENERGY_DRINK_PACK + 1;
  CHECK(!p.buyItem(IT_EDRINK));  // no cabe el paquete entero: ni se compra ni se cobra
  CHECK_EQ((int)p.coins, 1000 - PRICE_ENERGY_DRINK);
  // un regalo con la mochila llena se queda envuelto (giftFits)
  p.items[IT_EDRINK] = ENERGY_DRINK_MAX;
  CHECK(p.addGift(IT_EDRINK));
  bool full = false;
  p.lastSeenEpoch += 60;
  p.openGift(&full);
  CHECK(full);
  CHECK_EQ(p.items[IT_EDRINK], (uint8_t)ENERGY_DRINK_MAX);
  CHECK_EQ(p.giftCount(), (uint8_t)1);
}

TEST(drink, sale_de_los_salvajes_y_de_los_regalos_pero_no_del_jefe) {
  Pet p;
  dBorn(p);
  randomSeed(5);
  mockClearForcedRandom();
  const int N = 20000;
  int wild = 0, boss = 0;
  for (int i = 0; i < N; i++) {
    wild += p.rollWildItem() == IT_EDRINK;
    boss += p.rollBattleItem() == IT_EDRINK;
  }
  CHECK_RANGE(wild * 100.0 / N, WDROP_EDRINK - 1.5, WDROP_EDRINK + 1.5);
  CHECK_EQ(boss, 0);
  int trip = 0;
  for (int i = 0; i < TRV_POOL_N; i++)
    if (TRV_POOL_ID[i] == IT_EDRINK) trip = TRV_POOL_W[i];
  CHECK(trip > 0);
}

// ------------------------------------------------------------------ usarla
TEST(drink, llena_la_ENE_y_se_gasta_una) {
  Pet p;
  dBorn(p);
  p.energy = 20;
  p.items[IT_EDRINK] = 2;
  CHECK(p.canUseItem(IT_EDRINK));
  CHECK(p.useItem(IT_EDRINK));
  CHECK_EQ(p.energy, (uint8_t)DRINK_ENE);
  CHECK_EQ(p.items[IT_EDRINK], (uint8_t)1);
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_FULL);
  CHECK_EQ(p.drinkMinLeftOf(0), (uint16_t)END_MIN);
  CHECK_EQ(p.drinkPhaseOf(1), (uint8_t)DRK_NONE);  // el otro hueco, nada
}

TEST(drink, sin_hora_dormido_huevo_o_sin_ninguna_no) {
  Pet p;
  dBorn(p);
  CHECK_EQ(p.drinkWhy(0), (uint8_t)DRW_NONE);
  CHECK(!p.canUseItem(IT_EDRINK));
  p.items[IT_EDRINK] = 1;
  CHECK_EQ(p.drinkWhy(0), (uint8_t)DRW_OK);
  CHECK_EQ(p.drinkWhy(1), (uint8_t)DRW_NOPET);  // el hueco 1 vacio
  uint32_t t = p.lastSeenEpoch;
  p.lastSeenEpoch = 0;
  CHECK_EQ(p.drinkWhy(0), (uint8_t)DRW_NO_CLOCK);
  CHECK(!p.useItem(IT_EDRINK));
  p.lastSeenEpoch = t;
  p.sleeping = true;
  CHECK_EQ(p.drinkWhy(0), (uint8_t)DRW_ASLEEP);
  CHECK(!p.useItem(IT_EDRINK));
  p.sleeping = false;
  p.dying = true;
  CHECK_EQ(p.drinkWhy(0), (uint8_t)DRW_BUSY);
  p.dying = false;
  CHECK_EQ(p.items[IT_EDRINK], (uint8_t)1);  // nada gastado
}

TEST(drink, entrenando_si_y_la_sesion_no_cuesta_la_primera_hora) {
  Pet p;
  dBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.energy = 60;
  CHECK_EQ(p.gymSessStart(0, 3), (uint8_t)FU_OK);
  p.items[IT_EDRINK] = 1;
  CHECK_EQ(p.drinkWhy(0), (uint8_t)DRW_OK);  // es para esto
  CHECK(p.useItem(IT_EDRINK));
  dLive(p, FULL_MIN - 1);
  CHECK_EQ((int)p.energy, 100);
  CHECK(p.gymSessOn(0));
  // las 2 h siguientes: la sesion y la bajada de siempre, juntas, a un tercio (un solo resto)
  int raw = 0;
  {
    uint8_t acc = 0;  // los cobros de la sesion sin bebida, toque a toque
    for (uint32_t k = 1; k * GYM_SESSION_EVERY_MIN < END_MIN; k++) {
      uint16_t a = acc + GYM_SESSION_ENE;
      if (k * GYM_SESSION_EVERY_MIN >= FULL_MIN) raw += a / GYMS_TICKS_H;
      acc = a % GYMS_TICKS_H;
    }
  }
  static_assert(DRINK_SLOW_MIN % ENE_DRAIN_EVERY == 0, "la prueba cuenta bajadas enteras");
  raw += DRINK_SLOW_MIN / ENE_DRAIN_EVERY * ENE_DRAIN;
  dLive(p, DRINK_SLOW_MIN);  // hasta el minuto END_MIN - 1
  CHECK_EQ((int)p.energy, 100 - raw / DRINK_SLOW_DIV);
  CHECK_EQ(p.focusErrors, 0u);
}

TEST(drink, en_vivo_la_primera_hora_no_baja_y_luego_un_tercio) {
  Pet p;
  dBorn(p, 10);
  p.items[IT_EDRINK] = 1;
  CHECK(p.useItem(IT_EDRINK));
  dLive(p, FULL_MIN - 1);
  CHECK_EQ((int)p.energy, 100);
  // un minijuego tampoco cansa
  p.playResult(30);
  CHECK_EQ((int)p.energy, 100);
  dLive(p, DRINK_SLOW_MIN);  // minutos FULL_MIN .. END_MIN - 1
  int slowRaw = DRINK_SLOW_MIN / ENE_DRAIN_EVERY * ENE_DRAIN;
  CHECK_EQ((int)p.energy, 100 - slowRaw / DRINK_SLOW_DIV);
  // acabada: la de siempre
  uint8_t e = p.energy;
  dLive(p, 2 * ENE_DRAIN_EVERY);
  CHECK_EQ((int)e - (int)p.energy, 2 * ENE_DRAIN);
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_NONE);
}

TEST(drink, otra_con_una_activa_vuelve_a_empezar) {
  Pet p;
  dBorn(p, 10);
  p.items[IT_EDRINK] = 2;
  CHECK(p.useItem(IT_EDRINK));
  dLive(p, FULL_MIN + 30);
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_SLOW);
  CHECK(p.energy < 100);
  CHECK(p.useItem(IT_EDRINK));
  CHECK_EQ((int)p.energy, 100);
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_FULL);
  CHECK_EQ(p.drinkMinLeftOf(0), (uint16_t)END_MIN);
}

TEST(drink, apagada_cuenta_como_en_vivo_y_se_guarda) {
  Pet p;
  dBorn(p, 10);
  p.items[IT_EDRINK] = 1;
  p.energy = 30;
  CHECK(p.useItem(IT_EDRINK));  // (guarda: un toque)
  Pet q;
  q.begin();
  CHECK_EQ(q.drinkSlots[0].start, dat(DDAY, 10));  // "edrk" leida
  CHECK_EQ(q.drinkSlots[0].uid, p.uid);
  q.syncClock(dat(DDAY, 10) + (END_MIN - 1) * 60);
  q.fullness = q.joy = 100;
  int slowRaw = DRINK_SLOW_MIN / ENE_DRAIN_EVERY * ENE_DRAIN;
  // apagada el suelo es OFFLINE_FLOOR, muy por debajo: no cuenta
  CHECK_EQ((int)q.energy, 100 - slowRaw / DRINK_SLOW_DIV);
  CHECK_EQ(q.drinkPhaseOf(0), (uint8_t)DRK_SLOW);
}

TEST(drink, el_reloj_hacia_atras_al_arrancar) {
  Pet p;
  dBorn(p, 14);
  p.items[IT_EDRINK] = 1;
  CHECK(p.useItem(IT_EDRINK));
  dLive(p, 20);
  p.setClock(p.lastSeenEpoch);  // guarda
  Pet q;
  q.begin();
  q.syncClock(dat(DDAY, 9, 30));  // la pila del RTC se fue: hora vieja
  CHECK_EQ(q.drinkPhaseOf(0), (uint8_t)DRK_FULL);
  CHECK_EQ(q.drinkMinLeftOf(0), (uint16_t)(END_MIN - 20));
  // y la hora puesta a mano hacia atras, igual
  q.setClock(dat(DDAY, 8));
  CHECK_EQ(q.drinkMinLeftOf(0), (uint16_t)(END_MIN - 20));
}

TEST(drink, sin_edrk_o_danada_no_hay_bebida) {
  Pet p;
  dBorn(p, 10);
  Pet q;
  q.begin();
  CHECK_EQ(q.drinkPhaseOf(0), (uint8_t)DRK_NONE);
  CHECK(!q.drinkHave);  // sin bebidas, ni se crea la clave
  p.items[IT_EDRINK] = 1;
  CHECK(p.useItem(IT_EDRINK));
  uint8_t junk[sizeof(DrinkSave)] = { 0 };
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.putBytes("edrk", junk, sizeof(junk));
  pr.end();
  Pet r;
  r.begin();
  CHECK_EQ(r.drinkPhaseOf(0), (uint8_t)DRK_NONE);
}

TEST(drink, a_la_caja_se_acaba_y_otro_bicho_no_la_hereda) {
  Pet p;
  dBorn(p, 10);
  p.items[IT_EDRINK] = 1;
  p.items[IT_EGG] = 1;
  CHECK(p.useItem(IT_EDRINK));
  uint32_t uid = p.uid;
  CHECK(storePull(p, 0, 0));
  CHECK_EQ(p.drinkSlots[0].uid, 0u);
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_NONE);
  // vuelve de la caja: sin bebida
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK(p.wake(0, 1));
  CHECK_EQ(p.home(1).uid, uid);
  CHECK_EQ(p.drinkPhaseOf(1), (uint8_t)DRK_NONE);
  // un uid que no es el del hueco no cuenta (un guardado de otro bicho)
  p.drinkSlots[0].uid = 0xDEAD;
  p.drinkSlots[0].start = p.lastSeenEpoch;
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_NONE);
}

TEST(drink, en_el_hueco_1_solo_ese_bicho) {
  Pet p;
  dBorn(p, 10);
  p.items[IT_EGG] = ITEM_MAX;
  CHECK(storePull(p, 0, 0));
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK(p.wake(0, 1));
  p.setClock(dat(DDAY, 10));
  mockForceRandom(99);
  p.items[IT_EDRINK] = 1;
  bool ok = false;
  p.slotRef(1).energy = 40;
  p.onSlot(1, [&] { ok = p.useItem(IT_EDRINK); });
  CHECK(ok);
  CHECK_EQ((int)p.home(1).energy, 100);
  CHECK_EQ(p.drinkPhaseOf(1), (uint8_t)DRK_FULL);
  CHECK_EQ(p.drinkPhaseOf(0), (uint8_t)DRK_NONE);
  p.slotRef(0).energy = 100;
  p.slotRef(0).weight = 0;
  p.slotRef(1).weight = 0;
  for (uint32_t i = 0; i < 30; i++) {
    p.slotRef(0).fullness = p.slotRef(0).joy = 100;
    p.slotRef(1).fullness = p.slotRef(1).joy = 100;
    p.lastSeenEpoch += 60;
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
  CHECK_EQ((int)p.home(1).energy, 100);
  CHECK((int)p.home(0).energy < 100);  // el otro se cansa como siempre
  CHECK_EQ(p.focusErrors, 0u);
}
