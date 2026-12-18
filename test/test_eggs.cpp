// Huevos limitados (v1.39): solo se encuentran caminando (uno cada EGG_MIN..EGG_MAX pasos, ~3 a la
// semana con 5000 pasos al dia), van a la mochila y pasan a casa cuando queda libre; sin ninguno, la
// casa se queda vacia. Los cortes de luz de la caja con la casa vacia estan en test_box.cpp.
// v1.40/v1.41: un final (soltar, despedida, escapada) deja siempre la casa vacia, con el boton de abrir
// un huevo si hay; la despedida deja un huevo de premio y, sin huevos ni nadie en la caja, llega uno de
// regalo (a la mochila).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "store_pull.h"

static const uint32_t DAY = 20000;  // un dia cualquiera (numero de dia unix)

static void hatchIt(Pet &p) {
  p.eggTap();
  p.eggTap();
  p.eggTap();
}

// bicho recien nacido, con reloj y la NVS limpia; la mochila sin huevos
static void born(Pet &p, int16_t dex = 4) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.dbgClearGifts();
  p.items[IT_LURE] = 0;
  hatchIt(p);
  p.setClock(DAY * 86400 + 10 * 3600);
}

// la despedida entera (liberar + los 10 s de la ceremonia)
static void releaseAndWait(Pet &p) {
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

static void farewellAndWait(Pet &p) {
  p.startFarewell();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

// alguien en la caja (una copia del bicho activo con otro uid): sin huevos, un final deja la casa
// vacia en vez de traer el huevo de regalo
static void boxSomeone(Pet &p, uint8_t k = 5) { CHECK(p.boxPut(k, p.toRecord())); }

// v4.18: un huevo intercambiado a la caja 0 (sin incubadora oculta)
static void holdAnEgg(Pet &p) {
  p.items[IT_EGG] = 1;
  CHECK(storePull(p, 0));
  CHECK(p.wake(0));
  CHECK(!p.eggHeld());
  CHECK(p.boxIsEgg(0));
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
}

// el primer aviso de la cola (sin sacarlo)
static bool firstNoticeIsGiftEgg(Pet &p) {
  bool gift = false;
  return p.hasFound() && p.peekFound(nullptr, &gift) == IT_EGG && gift;
}

static void minutes(Pet &p, uint32_t n) {
  for (uint32_t i = 0; i < n; i++) {
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

// cuantos huevos hay en la cola de avisos (sin vaciarla)
static int eggNotices(Pet &p) {
  int n = 0;
  while (p.hasFound()) {
    if (p.peekFound() == IT_EGG) n++;
    p.popFound();
  }
  return n;
}

// ---------------------------------------------------------------- el ritmo
TEST(eggs, cinco_mil_pasos_al_dia_dan_unos_3_huevos_a_la_semana) {
  Pet p;
  born(p);
  randomSeed(777);
  const int WEEKS = 300;
  int total = 0, minWeek = 99, maxWeek = 0;
  for (int w = 0; w < WEEKS; w++) {
    int week = 0;
    for (int d = 0; d < 7; d++) {
      uint32_t day = DAY + w * 7 + d;
      for (int i = 0; i < 100; i++) p.addSteps(50, day);  // 5000 pasos en trozos, como llegan del IMU
      week += eggNotices(p);
      p.items[IT_EGG] = 0;  // los que se encuentran se van usando: la mochila nunca se llena
    }
    total += week;
    if (week < minWeek) minWeek = week;
    if (week > maxWeek) maxWeek = week;
  }
  double mean = (double)total / WEEKS;
  CHECK_MSG(mean >= 2.8 && mean <= 3.3, "media semanal " + std::to_string(mean));
  CHECK_MSG(minWeek >= 2, "una semana con " + std::to_string(minWeek));  // 35000 / 15000 = 2,3
  CHECK_MSG(maxWeek <= 5, "una semana con " + std::to_string(maxWeek));  // 35000 / 8000 = 4,4
}

TEST(eggs, nunca_antes_de_8000_pasos_ni_despues_de_15000) {
  for (unsigned seed = 1; seed <= 40; seed++) {
    Pet p;
    born(p);
    randomSeed(seed * 101);
    uint32_t steps = 0;
    while (!p.items[IT_EGG] && !p.giftEggs() && steps < EGG_MAX_STEPS + 10) {
      p.addSteps(1, DAY);
      steps++;
    }
    CHECK_MSG(steps >= EGG_MIN_STEPS && steps <= EGG_MAX_STEPS, "semilla " + std::to_string(seed) + ": " +
                                                                  std::to_string(steps) + " pasos");
  }
}

TEST(eggs, cuentan_dormido_y_con_un_huevo_en_casa) {
  Pet p;
  born(p);
  p.toggleLight();  // dormido: los hallazgos y la felicidad no, los huevos si
  CHECK(p.sleeping);
  p.addSteps(EGG_MAX_STEPS, DAY);
  CHECK_EQ(p.giftEggs(), (uint8_t)1);  // v1.55: envuelto, espera a que despierte
  CHECK_EQ(p.findsToday, (uint8_t)0);
  CHECK(!p.canOpenGift());

  Pet q;  // un huevo en casa, sin tocar: el que se encuentra llega envuelto (v1.55)
  mockNvsReset();
  q.begin();
  q.chooseStarter(1);
  q.dbgClearGifts();
  q.addSteps(EGG_MAX_STEPS, DAY);
  CHECK(q.isEgg() && !q.isVacant());
  CHECK_EQ(q.giftEggs(), (uint8_t)1);
  CHECK(!q.canOpenGift());  // con un huevo en casa no hay quien lo abra
}

TEST(eggs, el_contador_sigue_tras_un_reinicio) {
  Pet p;
  born(p);
  p.addSteps(5000, DAY);
  uint32_t left = p.eggStepsLeft();
  CHECK(left > 0 && left <= EGG_MAX_STEPS - 5000);
  p.flushSave();
  Pet q;
  q.begin();
  CHECK_EQ(q.eggStepsLeft(), left);
  CHECK_EQ(q.eggStepsAt(), p.eggStepsAt());
}

// v1.55: ya no se pierde: se queda envuelto en casa hasta que haya sitio
TEST(eggs, con_la_mochila_llena_espera_envuelto) {
  Pet p;
  born(p);
  p.items[IT_EGG] = EGG_MAX;
  p.addSteps(EGG_MAX_STEPS, DAY);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
  CHECK_EQ(p.giftEggs(), (uint8_t)1);
  bool full = false;
  while (p.giftCount() > 1) p.openGift();  // lo demas del camino cabe y se abre antes (v1.57)
  CHECK_EQ(p.giftItem(0), (uint8_t)IT_EGG);
  CHECK_EQ(p.openGift(&full), (uint8_t)IT_EGG);
  CHECK(full);
  CHECK_EQ(p.giftEggs(), (uint8_t)1);
}

TEST(eggs, el_huevo_no_se_usa_a_mano) {
  Pet p;
  born(p);
  p.items[IT_EGG] = 2;
  CHECK(!p.canUseItem(IT_EGG));
  CHECK(!p.useItem(IT_EGG));
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK(!p.isEgg());
}

// ---------------------------------------------------------------- la casa vacia
TEST(eggs, un_final_sin_huevos_deja_la_casa_vacia) {
  Pet p;
  born(p);
  boxSomeone(p);
  int16_t dex = p.speciesId;
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK(p.isEgg());  // sin bicho nacido: todo lo que lo exige lo descarta
  CHECK_EQ(p.uid, (uint32_t)0);
  CHECK(!p.awaitingStarter());
  CHECK(p.isRegistered(dex));  // la Pokedex se queda
  // nada eclosiona ni envejece, ni tocando ni con el tiempo
  hatchIt(p);
  minutes(p, 30);
  CHECK(p.isVacant());
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK(!p.canBattle());
  for (uint8_t k = 0; k < BOX_SLOTS; k++) CHECK(!p.canStore(k));
  p.shaken();
  CHECK_EQ(p.emote(), (uint8_t)EMOTE_NONE);  // no hay huevo que se tambalee
  Pet q;  // se queda vacia tras un reinicio, y tras dos dias apagada
  q.begin();
  CHECK(q.isVacant());
  q.syncClock(DAY * 86400 + 10 * 3600 + 2 * 86400);
  CHECK(q.isVacant());
  CHECK_EQ(q.ageMinutes, (uint32_t)0);
}

// v1.41: con huevos, un final tampoco trae ninguno: la casa vacia tiene el boton para abrirlo
TEST(eggs, un_final_con_huevos_deja_la_casa_vacia_y_los_huevos) {
  Pet p;
  born(p);
  p.items[IT_EGG] = 2;  // sin nadie en la caja: aun asi no hay regalo, hay huevos
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK(!p.hasFound());
  minutes(p, 5);  // ni el tiempo ni un arranque sacan uno
  Pet q;
  q.begin();
  CHECK(q.isVacant());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)2);
  CHECK(q.hatchFromBag());
  CHECK(q.isEgg() && !q.isVacant());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)1);
  hatchIt(q);
  CHECK(!q.isEgg());
}

TEST(eggs, con_la_casa_vacia_el_huevo_encontrado_va_a_casa_sin_escribir) {
  Pet p;
  born(p);
  boxSomeone(p);
  releaseAndWait(p);
  CHECK(p.isVacant());
  long w0 = mockNvsWrites();
  p.addSteps(EGG_MAX_STEPS, DAY);
  // los pasos no hacen un save() (lo vuelca el loop). Backlog #18: como mucho la escritura chica de "enc" si salio un
  // salvaje (16 bytes), nunca el guardado entero
  CHECK(mockNvsWrites() - w0 <= 1);
  CHECK(p.savePending());
  CHECK(p.isEgg());
  CHECK(!p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
  CHECK_EQ(eggNotices(p), 1);  // y se avisa con el hallazgo
  p.flushSave();
  Pet q;
  q.begin();
  CHECK(q.isEgg() && !q.isVacant());
  hatchIt(q);
  CHECK(!q.isEgg());
  CHECK(q.uid != 0);
}

// v1.40: la casa vacia con huevos en la mochila es un estado normal ("Dejar casa vacia"); un
// arranque no saca ninguno, lo hace el boton de la casa
TEST(eggs, un_arranque_con_la_casa_vacia_y_huevos_en_la_mochila_los_deja) {
  Pet p;
  born(p);
  boxSomeone(p);
  releaseAndWait(p);
  {
    Preferences raw;
    raw.begin("tamapoke");
    uint8_t bag[IT_COUNT] = { 0 };
    bag[IT_EGG] = 1;  // (v3.2: "bpack" son 10 bytes)
    raw.putBytes("bpack", bag, PACK_OLD);
  }
  Pet q;
  q.begin();
  CHECK(q.isVacant());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)1);
  CHECK(q.hatchFromBag());
  CHECK(q.isEgg() && !q.isVacant());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)0);
  CHECK(!q.hatchFromBag());  // ya hay un huevo en casa
}

TEST(eggs, guardar_sin_huevos_deja_la_casa_vacia_y_despertar_la_llena) {
  Pet p;
  born(p, 7);
  uint32_t a = p.uid;
  CHECK(storePull(p, 2));
  CHECK(p.isVacant());
  CHECK(!p.eggHeld());
  CHECK(p.canWake(2));
  CHECK(p.wake(2));
  CHECK(!p.isVacant());
  CHECK(!p.eggHeld());  // no habia huevo que esperara
  CHECK_EQ(p.uid, a);
  CHECK_EQ(p.speciesId, (int16_t)7);
  CHECK_EQ(p.boxState(2), (uint8_t)BOX_EMPTY);
  Pet q;
  q.begin();
  CHECK_EQ(q.uid, a);
  CHECK(!q.isVacant());
}

TEST(eggs, guardar_usa_antes_el_huevo_que_esperaba_que_la_mochila) {
  Pet p;
  born(p, 1);
  p.items[IT_EGG] = 1;
  CHECK(storePull(p, 0));  // A a la caja: sale el huevo de la mochila
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
  int16_t eggT = p.eggSpecies();
  p.eggTap();
  CHECK(p.wake(0));  // v4.18: A vuelve, el huevo pasa a la caja 0
  CHECK(!p.eggHeld());
  CHECK(p.boxIsEgg(0));
  p.items[IT_EGG] = 3;
  CHECK(p.wake(0));  // el huevo vuelve a casa (A a la caja 0), sin tocar la mochila
  CHECK(!p.isVacant());
  CHECK_EQ(p.eggSpecies(), eggT);  // el mismo, con su grieta
  CHECK_EQ(p.eggCracks(), (uint8_t)1);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)3);  // la mochila, sin tocar
}

TEST(eggs, egg_por_serie_rellena_la_mochila_sin_tocar_la_casa) {
  Pet p;
  born(p);
  boxSomeone(p);
  releaseAndWait(p);
  p.setBagEggs(3);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)3);
  p.setBagEggs(50);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
  p.setBagEggs(0);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
}

TEST(eggs, la_primera_partida_sigue_empezando_con_un_huevo) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.isEgg());
  CHECK(!p.isVacant());
  CHECK(p.awaitingStarter());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
}

TEST(eggs, un_guardado_anterior_conserva_su_bicho_y_empieza_a_contar) {
  Pet p;
  born(p, 25);
  {
    Preferences raw;  // como lo dejaba la v1.38: sin "vac", "eRem" ni "eAt", y la mochila de 6
    raw.begin("tamapoke");
    raw.remove("vac");
    raw.remove("eRem");
    raw.remove("eAt");
    uint8_t six[6] = { 1, 0, 0, 0, 1, 2 };
    raw.putBytes("bpack", six, sizeof(six));
  }
  Pet q;
  q.begin();
  CHECK(!q.isVacant());
  CHECK_EQ(q.speciesId, (int16_t)25);
  CHECK_EQ(q.items[IT_GOLDEN], (uint8_t)1);
  CHECK_EQ(q.items[IT_RARECANDY], (uint8_t)2);
  CHECK_EQ(q.items[IT_EGG], (uint8_t)0);
  CHECK_EQ(q.eggStepsAt(), (uint16_t)0);  // se sortea con el primer paso
  q.addSteps(1, DAY);
  CHECK(q.eggStepsAt() >= EGG_MIN_STEPS && q.eggStepsAt() <= EGG_MAX_STEPS);
}

// ---------------------------------------------------------------- v1.40/v1.41: finales y regalos
TEST(eggs, soltar_sin_huevos_ni_caja_da_un_huevo_de_regalo_a_la_mochila) {
  Pet p;
  born(p);
  CHECK(p.releaseGivesEgg());
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
  CHECK(firstNoticeIsGiftEgg(p));
  Pet q;  // guardado: el boton de la casa lo abre
  q.begin();
  CHECK(q.isVacant());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)1);
  CHECK(q.hatchFromBag());
  CHECK(q.isEgg() && !q.isVacant());
}

TEST(eggs, soltar_sin_huevos_con_alguien_en_la_caja_no_da_regalo) {
  Pet p;
  born(p);
  boxSomeone(p);
  CHECK(!p.releaseGivesEgg());
  CHECK_EQ(p.eggsOwned(), (uint8_t)0);
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
  CHECK(!p.hasFound());
}

TEST(eggs, un_hueco_danado_no_cuenta_como_alguien_en_la_caja) {
  Pet p;
  born(p);
  boxSomeone(p, 2);
  {
    Preferences raw;  // el hueco 2, ilegible
    raw.begin("tamapoke");
    uint8_t junk[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    raw.putBytes("box2", junk, sizeof(junk));
  }
  p.boxReload();
  CHECK_EQ(p.boxState(2), (uint8_t)BOX_DAMAGED);
  CHECK(!p.boxHasPets());
  CHECK(p.releaseGivesEgg());
}

TEST(eggs, un_final_lleva_el_huevo_que_esperaba_a_la_mochila) {
  Pet p;
  born(p, 1);
  holdAnEgg(p);
  CHECK(p.boxIsEgg(0));
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK(!p.eggHeld());
  CHECK(p.boxIsEgg(0));  // v4.18: sigue intacto en la caja 0
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
  CHECK(!p.hasFound());  // ya tiene un huevo en la caja: sin regalo
  Pet q;
  q.begin();
  CHECK(q.isVacant());
  CHECK(!q.eggHeld());
  CHECK(q.boxIsEgg(0));
}

TEST(eggs, con_la_mochila_llena_el_que_esperaba_no_cabe_y_vuelve_a_casa) {
  Pet p;
  born(p, 1);
  // compatibilidad de un guardado viejo con eggHeldFlag (cuando caja y mochila estan llenas)
  p.eggHeldFlag = true;
  p.eggTarget = 25;
  p.items[IT_EGG] = EGG_MAX;
  releaseAndWait(p);
  CHECK(p.isEgg() && !p.isVacant());
  CHECK_EQ(p.eggSpecies(), (int16_t)25);
  CHECK(!p.eggHeld());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
}

TEST(eggs, la_casa_vacia_con_huevos_tambien_recibe_el_encontrado) {
  Pet p;
  born(p);
  p.items[IT_EGG] = EGG_MAX;  // con la mochila llena tampoco se pierde: va derecho a casa
  releaseAndWait(p);
  CHECK(p.isVacant());
  p.addSteps(EGG_MAX_STEPS, DAY);
  CHECK(p.isEgg() && !p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
  bool full = true;
  CHECK_EQ(p.peekFound(&full), (uint8_t)IT_EGG);
  CHECK(!full);
}

TEST(eggs, la_despedida_deja_un_huevo_de_premio_en_la_mochila) {
  Pet p;
  born(p);
  boxSomeone(p);  // sin el premio no habria nada: con alguien en la caja no hay regalo
  farewellAndWait(p);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
  CHECK(firstNoticeIsGiftEgg(p));
  p.popFound();
  for (int i = 0; i < FAREWELL_LURES; i++) { CHECK_EQ(p.peekFound(nullptr, nullptr), (uint8_t)IT_LURE); p.popFound(); }  // v3.27: y los Cebos
  CHECK(!p.hasFound());

  Pet r;  // sin huevos ni caja: el premio basta, no llega ademas el regalo
  born(r);
  farewellAndWait(r);
  CHECK(r.isVacant());
  CHECK_EQ(r.items[IT_EGG], (uint8_t)1);
  CHECK(firstNoticeIsGiftEgg(r));
  r.popFound();
  for (int i = 0; i < FAREWELL_LURES; i++) { CHECK_EQ(r.peekFound(nullptr, nullptr), (uint8_t)IT_LURE); r.popFound(); }
  CHECK(!r.hasFound());
}

TEST(eggs, la_despedida_con_un_huevo_esperando_deja_los_dos_en_la_mochila) {
  Pet p;
  born(p, 1);
  holdAnEgg(p);  // huevo en caja 0
  farewellAndWait(p);
  CHECK(p.isVacant());
  CHECK(!p.eggHeld());
  CHECK(p.boxIsEgg(0));                   // el de la caja sigue ahi
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);  // y el premio de la despedida en la mochila
  Pet q;
  q.begin();
  CHECK(q.boxIsEgg(0));
  CHECK_EQ(q.items[IT_EGG], (uint8_t)1);
}

TEST(eggs, la_despedida_con_la_mochila_llena_pierde_el_premio_y_lo_dice) {
  Pet p;
  born(p);
  p.items[IT_EGG] = EGG_MAX;
  farewellAndWait(p);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
  bool full = false, gift = false;
  CHECK_EQ(p.peekFound(&full, &gift), (uint8_t)IT_EGG);
  CHECK(full);
  CHECK(gift);
}

TEST(eggs, un_corte_durante_la_despedida_no_da_el_premio) {
  Pet p;
  born(p);
  p.startFarewell();
  mockAdvanceMillis(CEREMONY_MS / 2);
  p.update(millis());
  Pet q;  // la ceremonia no se guarda: vuelve el bicho, sin huevo
  q.begin();
  CHECK(!q.isEgg());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)0);
}

static void dieAndWait(Pet &p) {
  p.startDying();
  p.letGo();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

TEST(eggs, la_muerte_sin_huevos_ni_caja_tambien_da_el_regalo) {
  Pet p;
  born(p);
  dieAndWait(p);
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
  CHECK(firstNoticeIsGiftEgg(p));

  Pet r;  // con alguien en la caja, nada
  born(r);
  boxSomeone(r);
  dieAndWait(r);
  CHECK(r.isVacant());
  CHECK_EQ(r.items[IT_EGG], (uint8_t)0);
}

// v1.60/v4.18: el huevo que deja al morir va a casa; un huevo guardado en la caja sigue en la caja
TEST(eggs, el_huevo_de_la_muerte_va_a_casa_y_el_que_esperaba_a_la_mochila) {
  Pet p;
  born(p, 4);
  holdAnEgg(p);  // huevo en caja 0
  p.setLevel(DEATH_EGG_LEVEL);
  mockForceRandom(0);
  p.startDying();
  mockClearForcedRandom();
  int16_t heir = p.deathEggSpecies();
  CHECK(heir > 0);
  p.letGo();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(!p.isVacant());
  CHECK(!p.eggHeld());
  CHECK_EQ(p.eggSpecies(), heir);
  CHECK(p.boxIsEgg(0));  // el de la caja sigue intacto
  CHECK(!p.hasFound());
}

// v4.16 (decision del usuario, 2026-12-06): guardar deja la casa vacia aunque haya huevos en la mochila (antes sacaba
// uno); nunca da el huevo de regalo (el guardado esta en la caja: alguien a quien despertar)
TEST(eggs, guardar_deja_la_casa_vacia_y_nunca_regalo) {
  Pet p;
  born(p);
  CHECK(p.store(0));  // sin huevos: vacia (la caja tiene al guardado: alguien a quien despertar)
  CHECK(p.isVacant());
  CHECK(!p.hasFound());

  Pet r;  // con huevos: la casa vacia y los dos en la mochila (se elige con "Abrir un huevo")
  born(r);
  r.items[IT_EGG] = 2;
  CHECK(r.store(0));
  CHECK(r.isVacant());
  CHECK_EQ(r.items[IT_EGG], (uint8_t)2);
  CHECK(!r.hasFound());
  Pet q;
  q.begin();
  CHECK(q.isVacant());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)2);
}

// un final con el huevo que esperaba: un corte tras cualquier escritura nunca pierde el huevo (en
// casa, en la mochila o esperando); como mucho deja uno de mas
TEST(eggs, un_final_con_un_huevo_esperando_y_un_corte_tras_cada_escritura) {
  Pet base;
  born(base, 1);
  holdAnEgg(base);
  base.flushSave();
  mockNvsSnapshot();
  long total = 0;
  {
    Pet p;
    p.begin();
    long w0 = mockNvsWrites();
    releaseAndWait(p);
    total = mockNvsWrites() - w0;
  }
  CHECK(total > 3);
  for (long n = 0; n <= total; n++) {
    mockNvsRestore();
    {
      Pet p;
      p.begin();
      mockNvsCutAfter(n);
      releaseAndWait(p);
      mockNvsCutAfter(-1);
    }
    Pet q;
    q.begin();
    int eggs = q.eggsOwned() + ((q.isEgg() && !q.isVacant()) ? 1 : 0) + (q.boxIsEgg(0) ? 1 : 0);
    std::string at = "corte tras " + std::to_string(n) + " de " + std::to_string(total);
    CHECK_MSG(eggs >= 1, at + ": se perdio el huevo");
    CHECK_MSG(eggs <= 2, at + ": " + std::to_string(eggs) + " huevos");
    CHECK_MSG(!(q.isEgg() && q.eggHeld()), at + ": un huevo activo no espera a otro");
  }
}
