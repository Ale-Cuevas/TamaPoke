// Usar los muebles a mano (furn_use.h): el juguete tocado (JOY por nivel y la espera), la sesion de gimnasio (la
// cuenta pura, en vivo, apagada, sus cortes, "gyms" en la NVS) y la caja de toque de los muebles. Los numeros
// salen de tuning.h.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "store_pull.h"
#include "../furn_use.h"
#include "../yard_spots.h"

static const uint32_t FDAY = 21000;  // un dia cualquiera (numero de dia unix)
static uint32_t fat(uint32_t day, int h, int m = 0) { return day * 86400 + h * 3600 + m * 60; }

// bicho recien nacido (Charmander) a las h:00, NVS limpia, azar fijo en 99 (ni cacas ni juguete solo)
static void fBorn(Pet &p, int h = 10) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(0);
  mockSerialSilence(true);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.setClock(fat(FDAY, h));
  mockForceRandom(99);
}

// n minutos en vivo; devuelve cuantos HE_GYM salieron (el gimnasio solo)
static int fLive(Pet &p, uint32_t n, bool keep = false) {
  int gym = 0;
  for (uint32_t i = 0; i < n; i++) {
    if (keep) p.fullness = p.joy = p.energy = 100;
    p.lastSeenEpoch += 60;
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
    HomeEvt e;
    while (p.takeHomeEvt(e))
      if (e.kind == HE_GYM) gym++;
  }
  return gym;
}

static void fSave(Pet &p) { p.setClock(p.lastSeenEpoch); }
static int fSum(const Pet &p) { return p.trAtk + p.trDef + p.trSpe; }

// ------------------------------------------------------------------ la cuenta pura
TEST(furn_use, gymsCheck_techo_antes_que_energia) {
  for (uint8_t t = 1; t <= UPG_TIERS; t++) {
    uint8_t c = GYM_CAP[t];
    CHECK_EQ(gymsCheck(t, c, c, c, 100), (uint8_t)FU_CAP);
    CHECK_EQ(gymsCheck(t, c, c, c, 0), (uint8_t)FU_CAP);  // lo que no se arregla esperando, primero
    CHECK_EQ(gymsCheck(t, c, c, c - 1, GYM_SESSION_ENE), (uint8_t)FU_OK);
    CHECK_EQ(gymsCheck(t, 0, 0, 0, GYM_SESSION_ENE - 1), (uint8_t)FU_TIRED);
    CHECK_EQ(gymsCheck(t, c + 10, c + 10, c + 10, 100), (uint8_t)FU_CAP);  // por encima del techo: tampoco
  }
  CHECK_EQ(gymsCheck(0, 0, 0, 0, 100), (uint8_t)FU_NONE);
}

// los puntos y la energia de una sesion de h horas que no topa con nada
static void pureRun(uint8_t h, uint8_t *tr, uint8_t &ene, GymSess &g) {
  uint32_t t0 = fat(FDAY, 10);
  gymsBegin(g, 77, t0, h);
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  for (uint32_t m = 1; m <= (uint32_t)h * 60; m++) gymsAdvance(g, t0 + m * 60, 100, p, ene);
}

TEST(furn_use, una_sesion_da_un_punto_a_cada_entrenamiento_cada_toque_y_GYM_SESSION_ENE_por_hora) {
  for (uint8_t i = 0; i < GYMS_HOUR_N; i++) {
    uint8_t h = GYM_SESSION_HOURS[i], tr[3] = { 0, 0, 0 }, ene = 100;
    GymSess g;
    pureRun(h, tr, ene, g);
    for (int k = 0; k < 3; k++) CHECK_EQ((int)tr[k], (int)h * GYMS_TICKS_H);  // +1 a cada uno por toque
    CHECK_EQ((int)gymsTotal(g), 3 * (int)h * GYMS_TICKS_H);
    CHECK_EQ((int)ene, 100 - (int)h * GYM_SESSION_ENE);  // exacto: el resto se acumula
    CHECK_EQ(g.state, (uint8_t)GS_DONE);
    CHECK_EQ(g.why, (uint8_t)GSE_TIME);
    CHECK_EQ(g.eneAcc, (uint8_t)0);
  }
}

TEST(furn_use, la_energia_se_reparte_hora_a_hora) {
  // a cada hora entera ha gastado justo GYM_SESSION_ENE por hora; entre medias nunca mas de lo debido
  uint8_t tr[3] = { 0, 0, 0 }, ene = 100;
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  GymSess g;
  uint32_t t0 = fat(FDAY, 10);
  gymsBegin(g, 1, t0, 3);
  for (uint32_t k = 1; k <= 3 * GYMS_TICKS_H; k++) {
    gymsAdvance(g, t0 + k * GYM_SESSION_EVERY_MIN * 60, 100, p, ene);
    int spent = 100 - ene;
    CHECK(spent * GYMS_TICKS_H <= (int)k * GYM_SESSION_ENE);
    CHECK(spent * GYMS_TICKS_H > (int)k * GYM_SESSION_ENE - GYMS_TICKS_H);
    if (k % GYMS_TICKS_H == 0) CHECK_EQ(spent, (int)(k / GYMS_TICKS_H) * GYM_SESSION_ENE);
  }
}

TEST(furn_use, acaba_antes_al_llegar_al_techo) {
  uint8_t cap = GYM_CAP[1], tr[3] = { (uint8_t)(cap - 1), (uint8_t)(cap - 2), cap }, ene = 100;
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  GymSess g;
  uint32_t t0 = fat(FDAY, 10);
  gymsBegin(g, 1, t0, 3);
  for (uint32_t m = 1; m <= 60; m++) gymsAdvance(g, t0 + m * 60, cap, p, ene);
  CHECK_EQ(tr[0], cap);
  CHECK_EQ(tr[1], cap);
  CHECK_EQ(tr[2], cap);
  CHECK_EQ((int)gymsTotal(g), 3);
  CHECK_EQ(g.state, (uint8_t)GS_DONE);
  CHECK_EQ(g.why, (uint8_t)GSE_CAP);
  // acabo en cuanto llego (el segundo toque: el primero sube ATK y DEF, el segundo DEF), no al cumplirse
  CHECK_EQ(g.lastTick, t0 + 2u * GYM_SESSION_EVERY_MIN * 60);
}

TEST(furn_use, un_entrenamiento_en_el_techo_se_salta_y_los_otros_suben_en_el_mismo_toque) {
  uint8_t cap = GYM_CAP[1], tr[3] = { 0, cap, 5 }, ene = 100;
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  GymSess g;
  uint32_t t0 = fat(FDAY, 10);
  gymsBegin(g, 1, t0, 1);
  uint8_t pts = gymsAdvance(g, t0 + GYM_SESSION_EVERY_MIN * 60, cap, p, ene);
  CHECK_EQ((int)pts, 2);  // cuenta cada punto ganado
  CHECK_EQ((int)tr[0], 1);
  CHECK_EQ((int)tr[1], (int)cap);
  CHECK_EQ((int)tr[2], 6);
  CHECK_EQ((int)g.gained[1], 0);
  CHECK_EQ((int)(100 - ene), (int)((GYM_SESSION_ENE) / GYMS_TICKS_H));  // un cobro por toque, no por entrenamiento
}

TEST(furn_use, acaba_antes_sin_energia_para_el_siguiente_toque) {
  uint8_t tr[3] = { 0, 0, 0 }, ene = GYM_SESSION_ENE;
  uint8_t *p[3] = { &tr[0], &tr[1], &tr[2] };
  GymSess g;
  uint32_t t0 = fat(FDAY, 10);
  gymsBegin(g, 1, t0, 3);
  for (uint32_t m = 1; m <= 180; m++) gymsAdvance(g, t0 + m * 60, 100, p, ene);
  CHECK_EQ(g.state, (uint8_t)GS_DONE);
  CHECK_EQ(g.why, (uint8_t)GSE_TIRED);
  CHECK(ene >= GYM_SESSION_ENE_FLOOR);  // nunca por debajo del suelo
  CHECK(!gymsCanPay(g, ene));
  CHECK(gymsTotal(g) > 0);
  CHECK(gymsTotal(g) < 3 * GYMS_TICKS_H);
}

TEST(furn_use, sin_nada_ganado_no_queda_resumen) {
  GymSess g;
  gymsBegin(g, 1, 1000, 1);
  gymsEnd(g, GSE_STOP);
  CHECK_EQ(g.state, (uint8_t)GS_NONE);
  CHECK_EQ(gymsMinLeft(g, 1000), (uint16_t)0);
  gymsBegin(g, 1, 1000, 2);
  CHECK_EQ(gymsMinLeft(g, 1000), (uint16_t)120);
  CHECK_EQ(gymsMinLeft(g, 1001), (uint16_t)120);  // hacia arriba
  CHECK_EQ(gymsMinLeft(g, 1000 + 7200), (uint16_t)0);
  CHECK(!gymsHoursOk(0));
  for (uint8_t i = 0; i < GYMS_HOUR_N; i++) CHECK(gymsHoursOk(GYM_SESSION_HOURS[i]));
}

// ------------------------------------------------------------------ el bicho: empezar o no
TEST(furn_use, sin_sesion_si_todo_llega_al_techo_o_esta_cansado) {
  Pet p;
  fBorn(p, 10);
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_NONE);  // sin gimnasio
  p.dbgSetUpgTier(UPG_GYM, 2);
  p.trAtk = p.trDef = p.trSpe = GYM_CAP[2];
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_CAP);
  CHECK_EQ(p.gymSessOf(0).state, (uint8_t)GS_NONE);
  p.trSpe = 0;
  p.energy = GYM_SESSION_ENE - 1;
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_TIRED);
  CHECK_EQ(p.gymSessOf(0).state, (uint8_t)GS_NONE);
  p.energy = GYM_SESSION_ENE;
  CHECK_EQ(p.gymSessStart(0, 4), (uint8_t)FU_BAD);
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  CHECK(p.gymSessOn(0));
  CHECK_EQ(p.furnPetWhy(0), (uint8_t)FU_TRAINING);
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_TRAINING);  // ya entrena
  CHECK_EQ(p.gymSessMinLeft(0), (uint16_t)60);
}

TEST(furn_use, dormido_o_huevo_no_puede) {
  Pet p;
  fBorn(p, 13);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.dbgSetUpgTier(UPG_TOY, 1);
  CHECK_EQ(p.furnPetWhy(1), (uint8_t)FU_NOPET);  // el hueco 1, vacio
  p.toggleLight();
  CHECK_EQ(p.furnPetWhy(0), (uint8_t)FU_ASLEEP);
  uint8_t j = 9;
  CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_ASLEEP);
  CHECK_EQ(j, (uint8_t)0);
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_ASLEEP);
}

// ------------------------------------------------------------------ en vivo
TEST(furn_use, en_vivo_una_hora_son_los_puntos_y_la_energia_de_una_hora) {
  // dos gemelos, uno entrenando: la diferencia es la sesion (con hambre: el gimnasio solo no cuenta en ninguno).
  // Uno detras de otro: el reloj de las pruebas es uno solo
  Pet a, b;
  for (int k = 0; k < 2; k++) {
    Pet &p = k ? b : a;
    fBorn(p, 10);
    p.dbgSetUpgTier(UPG_GYM, 1);
    p.fullness = 30;
    p.energy = 90;
    p.joy = 90;
    if (k) CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
    fLive(p, 60);
  }
  CHECK_EQ(fSum(b) - fSum(a), 3 * GYMS_TICKS_H);
  CHECK_EQ((int)a.energy - (int)b.energy, GYM_SESSION_ENE);
  CHECK(!b.gymSessOn(0));
  GymSess g;
  CHECK(b.takeGymSummary(0, &g));
  CHECK_EQ((int)gymsTotal(g), 3 * GYMS_TICKS_H);
  CHECK_EQ(g.why, (uint8_t)GSE_TIME);
  CHECK(!b.takeGymSummary(0, &g));  // una vez
}

TEST(furn_use, el_gimnasio_solo_se_pausa_durante_la_sesion) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, UPG_TIERS);
  p.fullness = p.joy = p.energy = 100;
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  int evts = fLive(p, GYM_EVERY_MIN[UPG_TIERS] + 5, true);
  CHECK_EQ(evts, 0);
  CHECK_EQ(p.upgSlotOf(0).gymGains, (uint8_t)0);
  CHECK_EQ(p.gymMinutes(0), (uint8_t)0);
  CHECK(p.gymSessStop(0));
  CHECK(!p.gymSessOn(0));
  evts = fLive(p, GYM_EVERY_MIN[UPG_TIERS], true);
  CHECK_EQ(evts, 1);  // sin sesion, vuelve
}

TEST(furn_use, parar_guarda_lo_ganado) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  CHECK_EQ(p.gymSessStart(0, 3), (uint8_t)FU_OK);
  fLive(p, 25);
  CHECK_EQ(fSum(p), 3 * 2);
  CHECK(p.gymSessStop(0));
  CHECK_EQ(fSum(p), 3 * 2);
  CHECK(!p.gymSessStop(0));
  GymSess g;
  CHECK(p.takeGymSummary(0, &g));
  CHECK_EQ(g.why, (uint8_t)GSE_STOP);
  CHECK_EQ((int)gymsTotal(g), 3 * 2);
}

TEST(furn_use, dormirse_corta_la_sesion) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  CHECK_EQ(p.gymSessStart(0, 2), (uint8_t)FU_OK);
  fLive(p, 20);
  p.toggleLight();
  CHECK(!p.gymSessOn(0));  // al momento, para la interfaz
  fLive(p, 1);
  CHECK_EQ(p.gymSessOf(0).state, (uint8_t)GS_DONE);
  CHECK_EQ(p.gymSessOf(0).why, (uint8_t)GSE_CANCEL);
  int s = fSum(p);
  p.toggleLight();  // despierto: la sesion no vuelve
  fLive(p, 30);
  CHECK_EQ(fSum(p), s);
}

TEST(furn_use, a_la_caja_se_acaba) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.items[IT_EGG] = ITEM_MAX;
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  uint32_t uid = p.uid;
  CHECK(storePull(p, 0, 0));
  CHECK(p.gymSessOf(0).state != GS_RUN);
  CHECK(p.wake(0, 0));  // vuelve el mismo bicho al mismo hueco: sin sesion
  CHECK_EQ(p.uid, uid);
  CHECK(!p.gymSessOn(0));
}

// ------------------------------------------------------------------ apagada
TEST(furn_use, apagada_tres_horas_cuentan_como_en_vivo) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.energy = 100;
  CHECK_EQ(p.gymSessStart(0, 3), (uint8_t)FU_OK);
  fSave(p);
  Pet q;
  q.begin();
  CHECK(q.gymSessOn(0));
  q.syncClock(fat(FDAY, 13, 5));
  CHECK_EQ(fSum(q), 9 * GYMS_TICKS_H);
  CHECK_EQ(q.gymSessOf(0).state, (uint8_t)GS_DONE);
  CHECK_EQ(q.gymSessOf(0).why, (uint8_t)GSE_TIME);
  GymSess g;
  CHECK(q.takeGymSummary(0, &g));
  CHECK_EQ((int)gymsTotal(g), 9 * GYMS_TICKS_H);
}

TEST(furn_use, apagada_de_noche_se_corta_al_dormirse) {
  // una hora empezada a las BED_HOUR-1:30 (la de 1 h siempre vale si queda un toque): cuentan las :40 y las :50; el
  // toque de las BED_HOUR:00 ya es dormido (ese minuto se duerme antes de contar)
  Pet p;
  fBorn(p, 10);
  p.setClock(fat(FDAY, BED_HOUR - 1, 30));
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.energy = 100;
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  fSave(p);
  Pet q;
  q.begin();
  q.syncClock(fat(FDAY + 1, 1));
  CHECK(q.sleeping);
  CHECK_EQ(q.gymSessOf(0).why, (uint8_t)GSE_CANCEL);
  CHECK_EQ(fSum(q), 3 * (30 / GYM_SESSION_EVERY_MIN - 1));
}

// ------------------------------------------------------------------ la hora de dormir
TEST(furn_use, las_horas_que_pasan_de_la_hora_de_dormir_no_valen) {
  CHECK_EQ(gymsMinToBed(fat(FDAY, BED_HOUR - 2, 15)), (uint16_t)105);
  CHECK_EQ(gymsMinToBed(fat(FDAY, BED_HOUR, 5)), (uint16_t)0);
  CHECK_EQ(gymsMinToBed(fat(FDAY, WAKE_HOUR - 1)), (uint16_t)0);  // de madrugada: de noche
  CHECK_EQ(gymsMinToBed(0), (uint16_t)0);
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.setClock(fat(FDAY, BED_HOUR - 2, 15));  // 105 min: 1 h si, 2 h no
  CHECK(p.gymHourFits(1));
  CHECK(!p.gymHourFits(2));
  CHECK_EQ(p.gymSessStart(0, 2), (uint8_t)FU_LATE);
  CHECK_EQ(p.gymSessStart(0, 3), (uint8_t)FU_LATE);
  CHECK_EQ(p.gymSessOf(0).state, (uint8_t)GS_NONE);
  p.setClock(fat(FDAY, BED_HOUR - 1, 55));  // 5 min: ni la de 1 h
  CHECK_EQ(p.gymSessCan(0), (uint8_t)FU_LATE);
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_LATE);
  p.setClock(fat(FDAY, BED_HOUR, 0) - GYM_SESSION_EVERY_MIN * 60);  // justo un toque: la de 1 h
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
}

// ------------------------------------------------------------------ el reloj hacia atras
TEST(furn_use, el_reloj_hacia_atras_no_para_la_sesion) {
  Pet p;
  fBorn(p, 14);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.energy = 100;
  CHECK_EQ(p.gymSessStart(0, 2), (uint8_t)FU_OK);
  fLive(p, 35);  // 3 toques, quedan 85 min
  CHECK_EQ(fSum(p), 3 * 3);
  p.setClock(fat(FDAY, 11));  // tres horas antes
  const GymSess &g = p.gymSessOf(0);
  CHECK_EQ(g.lastTick, fat(FDAY, 11));
  CHECK_EQ(g.endEpoch, fat(FDAY, 11) + 85 * 60);
  CHECK_EQ(p.gymSessMinLeft(0), (uint16_t)85);
  fLive(p, 85);
  CHECK_EQ(fSum(p), 3 * (3 + 85 / GYM_SESSION_EVERY_MIN));
  CHECK_EQ(p.gymSessOf(0).why, (uint8_t)GSE_TIME);
  CHECK(!p.gymSessOn(0));
}

TEST(furn_use, rtc_hacia_atras_al_arrancar_tambien) {
  Pet p;
  fBorn(p, 14);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.energy = 100;
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  fLive(p, 20);
  fSave(p);
  Pet q;
  q.begin();
  q.syncClock(fat(FDAY, 9, 30));  // la pila del RTC se fue: hora vieja
  CHECK(q.gymSessOn(0));
  CHECK_EQ(q.gymSessOf(0).lastTick, fat(FDAY, 9, 30));
  CHECK_EQ(q.gymSessMinLeft(0), (uint16_t)40);
}

// ------------------------------------------------------------------ el hueco 1
// dos de casa nacidos: el primero a la caja, un huevo de la mochila en el 0, y el de la caja despierta en el 1
static void fTwoPets(Pet &p) {
  fBorn(p, 10);
  p.items[IT_EGG] = ITEM_MAX;
  CHECK(storePull(p, 0, 0));
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK(p.wake(0, 1));
  CHECK(p.home(0).hatched());
  CHECK(p.home(1).hatched());
  p.setClock(fat(FDAY, 10));
  mockForceRandom(99);
}
static int fSumOf(const PetLife &l) { return l.trAtk + l.trDef + l.trSpe; }

TEST(furn_use, sesion_en_el_hueco_1_en_vivo) {
  Pet p;
  fTwoPets(p);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.slotRef(1).energy = 100;
  int s0 = fSumOf(p.home(0)), s1 = fSumOf(p.home(1));
  CHECK_EQ(p.gymSessStart(1, 1), (uint8_t)FU_OK);
  CHECK(p.gymSessOn(1));
  CHECK(!p.gymSessOn(0));
  CHECK_EQ(p.furnPetWhy(1), (uint8_t)FU_TRAINING);
  CHECK(!p.homeCanFight(1));
  CHECK(p.homeCanFight(0));
  for (int m = 0; m < 60; m++) {
    p.slotRef(0).fullness = 30;  // (el gimnasio solo, fuera del 0)
    fLive(p, 1);
  }
  CHECK_EQ(fSumOf(p.home(1)) - s1, 3 * GYMS_TICKS_H);
  CHECK_EQ(fSumOf(p.home(0)), s0);
  CHECK_EQ(p.gymSessOf(1).why, (uint8_t)GSE_TIME);
  CHECK_EQ(p.focusErrors, 0u);
}

TEST(furn_use, sesion_en_el_hueco_1_apagada_y_guardada) {
  for (int focus1 = 0; focus1 < 2; focus1++) {
    Pet p;
    fTwoPets(p);
    p.dbgSetUpgTier(UPG_GYM, 1);
    p.slotRef(1).energy = 100;
    CHECK_EQ(p.gymSessStart(1, 3), (uint8_t)FU_OK);
    fLive(p, 25);
    int s1 = fSumOf(p.home(1));
    CHECK_EQ(p.gymSessOf(1).gained[0] + p.gymSessOf(1).gained[1] + p.gymSessOf(1).gained[2], 3 * 2);
    fSave(p);
    Pet q;
    q.begin();
    // "hm1" y "gyms" de vuelta: la sesion y los puntos del hueco 1
    CHECK(memcmp(&q.gymSessOf(1), &p.gymSessOf(1), sizeof(GymSess)) == 0);
    CHECK_EQ(fSumOf(q.home(1)), s1);
    CHECK_EQ(q.home(1).uid, p.home(1).uid);
    if (focus1) q.focus(1);
    q.syncClock(fat(FDAY, 13, 30));  // de 10:25 a 13:30: hasta el final (13:00)
    CHECK_EQ(fSumOf(q.home(1)), s1 + 3 * (3 * GYMS_TICKS_H - 2));
    CHECK_EQ(q.gymSessOf(1).why, (uint8_t)GSE_TIME);
    CHECK_EQ(q.gymSessOf(0).state, (uint8_t)GS_NONE);
    CHECK_EQ(q.focusErrors, 0u);
  }
}

TEST(furn_use, otro_uid_al_cargar_no_sigue_la_sesion) {
  Pet p;
  fTwoPets(p);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.slotRef(1).energy = 100;
  CHECK_EQ(p.gymSessStart(1, 1), (uint8_t)FU_OK);
  fSave(p);
  Preferences pr;
  pr.begin("tamapoke", false);
  GymsSave u;
  CHECK_EQ(pr.getBytes("gyms", &u, sizeof(u)), sizeof(u));
  u.s[1].uid ^= 0x55;
  u.crc = gymsCrc(u);
  pr.putBytes("gyms", &u, sizeof(u));
  Pet q;
  q.begin();
  q.setClock(fat(FDAY, 10));
  CHECK(!q.gymSessOn(1));
  int s1 = fSumOf(q.home(1));
  fLive(q, 30);
  CHECK(q.gymSessOf(1).state != GS_RUN);
  CHECK_EQ(fSumOf(q.home(1)), s1);
}

TEST(furn_use, en_vivo_y_luego_syncClock_paga_una_vez) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.energy = 100;
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  fSave(p);  // "seen" = 10:00
  fLive(p, 30);  // 3 toques en vivo, sin guardar
  CHECK_EQ(fSum(p), 3 * 3);
  p.syncClock(fat(FDAY, 10, 30));  // el repaso de 10:00 a 10:30 no los vuelve a pagar
  CHECK_EQ(fSum(p), 3 * 3);
  fLive(p, 30);
  CHECK_EQ(fSum(p), 3 * GYMS_TICKS_H);
}

// ------------------------------------------------------------------ "gyms"
TEST(furn_use, gyms_ida_y_vuelta) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 2);
  CHECK_EQ(p.gymSessStart(0, 2), (uint8_t)FU_OK);
  fLive(p, 30);
  fSave(p);
  Pet q;
  q.begin();
  CHECK(memcmp(&q.gymSessOf(0), &p.gymSessOf(0), sizeof(GymSess)) == 0);
  CHECK(q.gymSessOn(0));
  CHECK_EQ(q.gymSessMinLeft(0), (uint16_t)0);  // (sin hora aun: begin no la pone)
  q.lastSeenEpoch = p.lastSeenEpoch;
  CHECK_EQ(q.gymSessMinLeft(0), (uint16_t)90);
}

TEST(furn_use, sin_gyms_o_danado_no_hay_sesion) {
  for (int k = 0; k < 5; k++) {
    Pet p;
    fBorn(p, 10);
    p.dbgSetUpgTier(UPG_GYM, 1);
    CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
    fSave(p);
    Preferences pr;
    pr.begin("tamapoke", false);
    GymsSave u;
    CHECK_EQ(pr.getBytes("gyms", &u, sizeof(u)), sizeof(u));
    if (k == 0) {
      u.s[0].hours ^= 1;  // CRC malo
      pr.putBytes("gyms", &u, sizeof(u));
    } else if (k == 1) {
      u.ver = GYMS_VER + 1;
      u.crc = gymsCrc(u);
      pr.putBytes("gyms", &u, sizeof(u));
    } else if (k == 2) {
      u.s[0].state = GS_DONE + 1;
      u.crc = gymsCrc(u);
      pr.putBytes("gyms", &u, sizeof(u));
    } else if (k == 3) {
      pr.putBytes("gyms", &u, sizeof(u) - 1);  // corto
    } else {
      pr.remove("gyms");
    }
    Pet q;
    q.begin();
    CHECK_EQ(q.gymSessOf(0).state, (uint8_t)GS_NONE);
    CHECK(!q.gymSessOn(0));
    CHECK_EQ(q.upgTier(UPG_GYM), (uint8_t)1);  // "upg" sigue igual
  }
}

TEST(furn_use, sin_sesiones_no_se_crea_la_clave) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_GYM, 1);
  fLive(p, 5);
  fSave(p);
  Preferences pr;
  pr.begin("tamapoke", false);
  CHECK(!pr.isKey("gyms"));
}

// ------------------------------------------------------------------ el juguete
TEST(furn_use, el_juguete_tocado_da_JOY_por_nivel_y_espera) {
  for (uint8_t t = 1; t <= UPG_TIERS; t++) {
    Pet p;
    fBorn(p, 10);
    uint8_t j = 0;
    CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_NONE);
    p.dbgSetUpgTier(UPG_TOY, t);
    p.joy = 40;
    CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_OK);
    CHECK_EQ(j, TOY_TAP_JOY[t]);
    CHECK_EQ(p.joy, (uint8_t)(40 + TOY_TAP_JOY[t]));
    mockAdvanceMillis((uint32_t)TOY_TAP_WAIT_MIN * 60000UL - 1);
    CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_WAIT);
    CHECK_EQ(j, (uint8_t)0);
    CHECK_EQ(p.joy, (uint8_t)(40 + TOY_TAP_JOY[t]));
    mockAdvanceMillis(1);
    CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_OK);  // sin tope diario
    CHECK_EQ(p.joy, (uint8_t)(40 + 2 * TOY_TAP_JOY[t]));
  }
}

TEST(furn_use, el_juguete_no_pasa_de_100_y_no_lo_usa_el_que_entrena) {
  Pet p;
  fBorn(p, 10);
  p.dbgSetUpgTier(UPG_TOY, 3);
  p.dbgSetUpgTier(UPG_GYM, 1);
  p.joy = 95;
  uint8_t j = 0;
  CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_OK);
  CHECK_EQ(p.joy, (uint8_t)100);
  CHECK_EQ(j, (uint8_t)5);
  mockAdvanceMillis((uint32_t)TOY_TAP_WAIT_MIN * 60000UL);
  CHECK_EQ(p.gymSessStart(0, 1), (uint8_t)FU_OK);
  CHECK_EQ(p.toyTap(0, millis(), &j), (uint8_t)FU_TRAINING);
}

// ------------------------------------------------------------------ la caja de toque
TEST(furn_use, la_caja_de_toque_es_la_del_sprite) {
  for (uint8_t m = 0; m <= YARD_MAPS; m++)
    for (uint8_t k = YOBJ_GYM; k <= YOBJ_TOY; k++) {
      int x, y;
      yardObjFoot(m, k, &x, &y);
      CHECK(yardFurnHit(m, k, x, y - 20));
      CHECK(yardFurnHit(m, k, x - 30, y - 55));
      CHECK(!yardFurnHit(m, k, x, y + 30));
      CHECK(!yardFurnHit(m, k, x + 60, y - 20));
      CHECK(!yardFurnHit(m, k, x, y - 80));
    }
}
