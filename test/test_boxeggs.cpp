// Huevos en la caja, v4.16 (docs/EGGS_V2.md §5): el registro de un huevo (version 2 + REC_EGG), los tres movimientos
// (guardar el huevo del patio, meter uno de la mochila, despertar uno a un hueco vacio) con un corte de luz tras cada
// escritura, el tiempo que se congela y sigue, que nunca se vuelve a sortear, y que lo que busca bichos no los ve.
#include <string>
#include <functional>
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../box.h"

static const uint32_t T0 = 20000u * 86400 + 10 * 3600;  // un dia cualquiera a las 10:00

static void hatchIt(Pet &p) {
  p.eggTap();
  p.eggTap();
  p.eggTap();
}

static Pet *boot(Pet &p) {
  p.timedEggs = true;
  p.begin();
  return &p;
}

// partida con el patio: el inicial nace, A guardado en la caja (hueco 5) para que soltar no traiga el regalo
static void game(Pet &p, int16_t dex = 4) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(0);
  boot(p);
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.dbgClearGifts();
  p.items[IT_LURE] = 0;
  p.setClock(T0);
  hatchIt(p);
}

// la casa vacia (hueco 0; el 1 ya lo esta), la mochila sin huevos y la caja vacia
static void vacantHome(Pet &p) {
  game(p);
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  while (p.hasFound()) p.popFound();
  p.setBagEggs(0);
  CHECK(p.isVacant());
}

// un huevo del patio en el hueco 0 (Charmander de captura o el que se pida), puesto hace `elapsed` minutos y con
// `saved` minutos de sacudidas
static void yardEgg(Pet &p, uint32_t elapsed, uint8_t saved, uint8_t origin = EGO_HEIR, int16_t dex = 25) {
  vacantHome(p);
  CHECK(p.addKnownEgg(dex, origin));
  CHECK(p.hatchFromBag(0));
  CHECK(p.yardEgg());
  p.dbgEggElapsed(elapsed);
  p.dbgEggSaved(saved);
  p.flushSave();
}

// lo que le falta al huevo del hueco h a T0 (al arrancar aun no hay reloj: lastSeenEpoch 0)
static uint16_t leftAt(const PetLife &h, uint32_t epoch = T0) {
  return ::eggMinutesLeft(h.eggPlacedEpoch(), epoch, h.eggSavedMinutes(), h.eggIsCaptured());
}

// los huevos que hay en total: mochila, casa (no vacia), incubadoras y caja
static int eggsEverywhere(const Pet &p) {
  int n = p.items[IT_EGG];
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    if (p.home(s).isEgg() && !p.home(s).isVacant()) n++;
    if (p.home(s).eggHeld()) n++;
  }
  for (uint8_t k = 0; k < BOX_SLOTS; k++) n += p.boxIsEgg(k);
  return n;
}

// Corta la luz tras cada escritura de move (0..todas), arranca y llama a check; un segundo arranque no cambia nada
static void cutSweep(const std::function<void(Pet &)> &move, const std::function<void(Pet &, const std::string &)> &check) {
  mockNvsSnapshot();
  long total = 0;
  {
    Pet p;
    boot(p);
    long w0 = mockNvsWrites();
    move(p);
    total = mockNvsWrites() - w0;
  }
  CHECK_MSG(total >= 3, "el movimiento escribe en la NVS");
  for (long n = 0; n <= total; n++) {
    mockNvsRestore();
    {
      Pet p;
      boot(p);
      mockNvsCutAfter(n);
      move(p);
      mockNvsCutAfter(-1);
    }
    Pet q;
    boot(q);
    std::string at = "corte tras " + std::to_string(n) + " de " + std::to_string(total) + ": ";
    CHECK_MSG(!q.home(0).eggHeld() && !q.home(1).eggHeld(), at + "un huevo espera sin bicho");
    check(q, at);
    int e1 = eggsEverywhere(q);
    Pet r;
    boot(r);
    CHECK_MSG(eggsEverywhere(r) == e1, at + "el segundo arranque cambio los huevos");
    Preferences nv;
    nv.begin("tamapoke", true);
    CHECK_MSG(!nv.isKey("boxE"), at + "queda boxE");
    CHECK_MSG(!nv.isKey("boxT"), at + "queda boxT");
    nv.end();
  }
}

// ---------------------------------------------------------------- el registro

TEST(boxeggs, el_registro_de_un_huevo_ida_y_vuelta) {
  PetRecord r = eggRecordOf(0x1234, 25, true, EGO_CAP, 17, 2, 10, 99);
  CHECK_EQ(sizeof(PetRecord), (size_t)55);  // el formato guardado no cambia de tamano
  CHECK_EQ(r.ver, (uint8_t)PET_RECORD_VER_EGG);
  CHECK(r.flags & REC_EGG);
  CHECK(recordValid(r));
  CHECK(recordIsEgg(r));
  CHECK_EQ(eggRecordOrigin(r), (uint8_t)EGO_CAP);
  CHECK_EQ(eggRecordMinutesLeft(r), 17u);
  CHECK_EQ(r.trAtk, (uint8_t)2);
  CHECK_EQ(r.trDef, (uint8_t)10);
  CHECK(eggRecordNamed(r));
  // el misterioso: especie 0 (solo vale en un huevo), sin shiny aunque se pida
  PetRecord m = eggRecordOf(0x99, 0, true, 0, 0, 0, 0, 1);
  CHECK(recordValid(m));
  CHECK(!(m.flags & REC_SHINY));
  CHECK(!eggRecordNamed(m));
  // un huevo del patio sin origen: tiene especie pero no nombre
  CHECK(!eggRecordNamed(eggRecordOf(0x98, 25, false, 0, 30, 0, 0, 1)));
  // un bicho con especie 0, o un huevo sin REC_EGG / sin uid / con otra version, no valen
  PetRecord bad = m;
  bad.flags &= (uint8_t)~REC_EGG;
  bad.crc = recordCrc(bad);
  CHECK(!recordValid(bad));
  bad = m;
  bad.ver = PET_RECORD_VER;
  bad.crc = recordCrc(bad);
  CHECK(!recordValid(bad));  // version 1 con especie 0
  bad = m;
  bad.uid = 0;
  bad.crc = recordCrc(bad);
  CHECK(!recordValid(bad));
  bad = m;
  bad.speciesId = DEX_COUNT + 1;
  bad.crc = recordCrc(bad);
  CHECK(!recordValid(bad));
  // los bichos siguen en la version 1 (un firmware de antes los carga; el huevo lo ve danado y no lo pisa)
  PetRecord pet;
  memset(&pet, 0, sizeof(pet));
  pet.uid = 7;
  pet.speciesId = 4;
  recordSeal(pet);
  CHECK_EQ(pet.ver, (uint8_t)PET_RECORD_VER);
  CHECK(!recordIsEgg(pet));
}

// ---------------------------------------------------------------- guardar el huevo del patio

TEST(boxeggs, guardar_el_huevo_del_patio_congela_su_tiempo_y_despertarlo_lo_sigue) {
  Pet p;
  yardEgg(p, 40, 10);  // heredero: 120 - 40 - 10 = 70 min
  uint16_t left = p.eggMinutesLeft();
  CHECK_EQ(left, (uint16_t)(EGG_HATCH_MIN - 40 - 10));
  CHECK(p.canStore(2, 0));
  CHECK(p.store(2, 0));
  CHECK(p.isVacant());
  CHECK(p.boxIsEgg(2));
  CHECK(!p.boxIsPet(2));
  CHECK_EQ(eggRecordMinutesLeft(p.boxRecord(2)), (uint32_t)left);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);  // no saca otro de la mochila (no hay; y aunque hubiera)
  // en la caja no corre: 5 h despues sigue igual
  p.setClock(T0 + 5 * 3600);
  Pet q;
  boot(q);
  CHECK(q.boxIsEgg(2));
  CHECK_EQ(eggRecordMinutesLeft(q.boxRecord(2)), (uint32_t)left);
  CHECK(q.canWake(2, 0));
  q.setClock(T0 + 5 * 3600);
  CHECK(q.wake(2, 0));
  CHECK(q.yardEgg());
  CHECK_EQ(q.eggMinutesLeft(), left);           // sigue donde estaba
  CHECK_EQ(q.eggSavedMinutes(), (uint8_t)10);   // las sacudidas, aparte: el tope sigue valiendo
  CHECK_EQ(q.eggSpecies(), (int16_t)25);
  CHECK(q.eggIsHeir());
  CHECK_EQ(q.boxState(2), (uint8_t)BOX_EMPTY);
  Pet r;
  boot(r);
  CHECK_EQ(leftAt(r, T0 + 5 * 3600), left);
}

// design promise (eggShakeCapFor): un huevo nunca nace antes de la mitad de su tiempo. Guardarlo y despertarlo no da
// otra hora de sacudidas
TEST(boxeggs, guardar_y_despertar_no_renueva_el_tope_de_sacudidas) {
  Pet p;
  yardEgg(p, 10, EGG_SHAKE_CAP);
  CHECK(p.store(0, 0));
  CHECK(p.wake(0, 0));
  CHECK_EQ(p.eggSavedMinutes(), (uint8_t)eggShakeCapFor(false));
  CHECK(!p.shaken());  // ya no cuenta ninguna
}

TEST(boxeggs, guardar_y_despertar_nunca_vuelve_a_sortear) {
  Pet p;
  yardEgg(p, 5, 0, EGO_CAP, 133);
  p.setBoxSlots(BOX_SLOTS);
  bool sh = p.eggIsShiny();
  for (int i = 0; i < 10; i++) {
    CHECK(p.store((uint8_t)(i % BOX_SLOTS), 0));
    CHECK(p.wake((uint8_t)(i % BOX_SLOTS), 0));
    CHECK_EQ(p.eggSpecies(), (int16_t)133);
    CHECK_EQ(p.eggIsShiny(), sh);
    CHECK(p.eggIsCaptured());
  }
  // un huevo del patio misterioso (sin origen) tambien guarda su especie ya sorteada
  Pet q;
  vacantHome(q);
  q.setBagEggs(1);
  CHECK(q.hatchFromBag(EGG_PICK_MYSTERY));
  int16_t d = q.eggSpecies();
  bool s2 = q.eggIsShiny();
  CHECK(q.store(1, 0));
  CHECK_EQ(q.boxRecord(1).speciesId, d);
  CHECK_EQ(eggRecordOrigin(q.boxRecord(1)), (uint8_t)0);
  CHECK(q.wake(1, 0));
  CHECK_EQ(q.eggSpecies(), d);
  CHECK_EQ(q.eggIsShiny(), s2);
}

TEST(boxeggs, que_huevos_se_pueden_guardar_y_a_donde_despiertan) {
  Pet p;
  game(p);  // un bicho nacido: guardar es como siempre
  CHECK(p.canStore(0, 0));
  CHECK(!p.canStoreEgg(0, 0));
  Pet s;  // el inicial (3 toques, sin poner en el patio): no
  mockNvsReset();
  boot(s);
  CHECK(s.isEgg());
  CHECK(!s.canStore(0, 0));
  Pet q;
  yardEgg(q, 0, 0);
  CHECK(q.store(0, 0));
  // v4.18: un huevo de la caja despierta a un hueco vacio O se intercambia con un bicho de casa
  q.setBagEggs(1);
  CHECK(q.hatchFromBag(EGG_PICK_MYSTERY));
  q.hatchNow();
  CHECK(!q.isEgg());
  uint32_t petUid = q.uid;
  CHECK(q.canWake(0, 0));   // casa 0 con un bicho: intercambio
  CHECK(q.canWake(0, 1));   // casa 1 vacia
  CHECK(q.wake(0, 0));      // intercambio: huevo a casa 0, bicho a caja 0
  CHECK(q.isEgg() && !q.isVacant());
  CHECK(q.boxIsPet(0));
  CHECK_EQ(q.boxRecord(0).uid, petUid);
}

TEST(boxeggs, corte_de_luz_al_guardar_el_huevo_del_patio) {
  for (uint8_t slot = 0; slot < HOME_SLOTS; slot++) {
    Pet p;
    yardEgg(p, 30, 5);
    if (slot == 1) {  // el huevo en el hueco 1: el 0 con otro huevo misterioso que nace
      p.setBagEggs(1);
      p.onSlot(1, [&] { CHECK(p.hatchFromBag(EGG_PICK_MYSTERY)); });
      p.onSlot(1, [&] { p.dbgEggElapsed(30); p.dbgEggSaved(5); });
      p.hatchNow();
      CHECK(!p.isEgg());
      p.flushSave();
    }
    uint16_t left = p.eggMinutesLeftOf(p.home(slot));
    int16_t dex = p.home(slot).eggSpecies();
    cutSweep([slot](Pet &x) { x.setClock(T0); x.store(3, slot); }, [&](Pet &q, const std::string &at) {
      const PetLife &h = q.home(slot);
      bool home = h.isEgg() && !h.isVacant();
      CHECK_MSG(home != q.boxIsEgg(3), at + "el huevo esta dos veces o ninguna");
      if (home) {
        CHECK_MSG(h.eggSpecies() == dex, at + "en casa cambio de especie");
        CHECK_MSG(leftAt(h) == left, at + "en casa cambio su tiempo: " + std::to_string(leftAt(h)));
      } else {
        CHECK_MSG(h.isVacant(), at + "ni el huevo ni la casa vacia");
        CHECK_MSG(q.boxRecord(3).speciesId == dex, at + "en la caja cambio de especie");
        CHECK_MSG(eggRecordMinutesLeft(q.boxRecord(3)) == left, at + "en la caja cambio su tiempo");
      }
    });
  }
}

// ---------------------------------------------------------------- de la mochila a la caja

TEST(boxeggs, un_huevo_de_la_mochila_a_la_caja) {
  Pet p;
  game(p);
  p.setBagEggs(0);
  CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  p.items[IT_EGG]++;  // y uno misterioso
  CHECK(p.canPutEgg(0));
  CHECK(p.boxPutEgg(0, 1));  // Voltorb heredero
  CHECK(p.boxIsEgg(0));
  CHECK_EQ(p.boxRecord(0).speciesId, (int16_t)100);
  CHECK_EQ(eggRecordOrigin(p.boxRecord(0)), (uint8_t)EGO_HEIR);
  CHECK_EQ(eggRecordMinutesLeft(p.boxRecord(0)), 0u);  // aun sin poner: el temporizador entero
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)25);
  CHECK(p.boxPutEgg(1, EGG_PICK_MYSTERY));
  CHECK_EQ(p.boxRecord(1).speciesId, (int16_t)0);  // misterioso: se sortea al despertarlo
  CHECK(!p.boxPutEgg(2, EGG_PICK_MYSTERY));        // ya no quedan misteriosos
  CHECK(!p.boxPutEgg(2, 3));                       // ni ese
  CHECK(!p.boxPutEgg(0, 0));                       // hueco ocupado
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
  Pet q;
  boot(q);
  CHECK(q.boxIsEgg(0) && q.boxIsEgg(1));
  CHECK_EQ(q.items[IT_EGG], (uint8_t)1);
  CHECK_EQ(q.knownEggs(), (uint8_t)1);
}

TEST(boxeggs, el_misterioso_se_sortea_al_despertar_con_el_amuleto) {
  Pet p;
  vacantHome(p);
  p.setBoxSlots(BOX_SLOTS);
  p.setBagEggs(1);
  CHECK(p.boxPutEgg(4, EGG_PICK_MYSTERY));
  p.items[IT_CHARM] = 1;
  CHECK(p.wake(4, 0));
  CHECK(p.yardEgg());
  CHECK(p.eggSpecies() >= 1 && p.eggSpecies() <= DEX_COUNT);
  CHECK_EQ(p.items[IT_CHARM], (uint8_t)0);  // lo gasta, como uno de la mochila
  CHECK_EQ(p.eggMinutesLeft(), (uint16_t)EGG_HATCH_MIN);  // el temporizador entero
  CHECK(!p.eggIsCaptured() && !p.eggIsHeir());
}

// la lista de conocidos se escribe antes que "bpack" (v4.14): un corte entre las dos y el arranque devuelve el conocido
// a su sitio; nunca se pierde ni el huevo ni su especie, como mucho uno de mas
TEST(boxeggs, corte_de_luz_al_meter_un_huevo_de_la_mochila) {
  for (int which = 0; which < 3; which++) {  // 0: Pikachu de captura, 1: Voltorb heredero, 2: uno misterioso
    Pet p;
    game(p);
    p.setBagEggs(0);
    CHECK(p.addKnownEgg(25, EGO_CAP));
    CHECK(p.addKnownEgg(100, EGO_HEIR));
    p.setBagEggs(3);  // y uno misterioso (guarda)
    int8_t pick = which < 2 ? (int8_t)which : EGG_PICK_MYSTERY;
    int16_t dex = which == 0 ? 25 : which == 1 ? 100 : 0;
    cutSweep([pick](Pet &x) { x.boxPutEgg(2, pick); }, [&](Pet &q, const std::string &at) {
      bool inBox = q.boxIsEgg(2);
      int bag = q.items[IT_EGG];
      CHECK_MSG(bag + inBox == 3, at + "huevos: " + std::to_string(bag + inBox));
      CHECK_MSG(q.knownEggs() <= q.items[IT_EGG], at + "mas conocidos que huevos");
      bool pika = false, volt = false;
      for (uint8_t i = 0; i < q.knownEggs(); i++) {
        pika |= q.knownEggSpecies(i) == 25;
        volt |= q.knownEggSpecies(i) == 100;
      }
      if (inBox) {
        CHECK_MSG(q.boxRecord(2).speciesId == dex, at + "en la caja otro huevo");
        pika |= dex == 25;
        volt |= dex == 100;
      }
      CHECK_MSG(pika && volt, at + "un conocido perdio su especie");
      if (!inBox) CHECK_MSG(q.knownEggSpecies(0) == 25 && q.knownEggSpecies(1) == 100, at + "la lista cambio de orden");
    });
  }
}

// ---------------------------------------------------------------- despertar uno a un hueco vacio

TEST(boxeggs, corte_de_luz_al_despertar_un_huevo) {
  for (uint8_t slot = 0; slot < HOME_SLOTS; slot++) {
    Pet p;
    yardEgg(p, 0, 0, EGO_CAP, 25);  // de captura (CAPTURE_EGG_MIN), 10 min despues
    p.dbgEggElapsed(10);
    uint16_t left = p.eggMinutesLeft();
    CHECK(p.store(1, 0));
    if (slot == 1) {  // casa 0 con un bicho, el huevo despierta al 1
      p.setBagEggs(1);
      CHECK(p.hatchFromBag(EGG_PICK_MYSTERY));
      p.hatchNow();
    }
    p.flushSave();
    cutSweep([slot](Pet &x) { x.setClock(T0); x.wake(1, slot); }, [&](Pet &q, const std::string &at) {
      const PetLife &h = q.home(slot);
      bool home = h.isEgg() && !h.isVacant();
      CHECK_MSG(home != q.boxIsEgg(1), at + "el huevo esta dos veces o ninguna");
      if (home) {
        CHECK_MSG(h.eggSpecies() == 25, at + "cambio de especie");
        CHECK_MSG(h.eggIsCaptured(), at + "perdio que es de captura");
        CHECK_MSG(leftAt(h) == left, at + "cambio su tiempo: " + std::to_string(leftAt(h)));
      } else {
        CHECK_MSG(h.isVacant(), at + "la casa ni vacia ni con el huevo");
      }
    });
  }
}

// ---------------------------------------------------------------- lo que busca bichos no ve los huevos

TEST(boxeggs, equipo_viajes_luchadores_y_regalo_no_cuentan_los_huevos) {
  Pet p;
  vacantHome(p);
  p.setBagEggs(2);
  CHECK(p.boxPutEgg(0, EGG_PICK_MYSTERY));
  CHECK(p.boxPutEgg(1, EGG_PICK_MYSTERY));
  CHECK(p.boxHasAny());
  CHECK(!p.boxHasPets());
  CHECK(!p.encCanRoll());                 // nadie con quien pelear
  p.items[IT_LURE] = 1;
  CHECK_EQ(p.lureBlock(), (uint8_t)LURE_NO_FIGHTER);
  CHECK_EQ(p.teamSlotOf(p.boxRecord(0).uid), (int8_t)-1);
  CHECK(!p.teamCanFight(p.boxRecord(0).uid));
  CHECK(!p.canTravel(0, 1, 0));
  uint32_t ids[2] = { p.boxRecord(0).uid, p.boxRecord(1).uid };
  PetRecord before = p.boxRecord(0);
  StageReward rw = p.stageDone(0, true, ids, 2);
  CHECK_EQ(rw.pets, (uint8_t)0);          // el premio no crece a un huevo
  CHECK(memcmp(&before, &p.boxRecord(0), sizeof(before)) == 0);
  // la regla del huevo de regalo: un huevo de la caja es un huevo tuyo
  p.setBagEggs(0);
  CHECK(p.wake(0, 0));
  p.hatchNow();
  CHECK(!p.isEgg());
  CHECK(!p.releaseGivesEgg());  // queda un huevo en la caja (hueco 1)
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  while (p.hasFound()) p.popFound();
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);  // sin huevo de regalo
  CHECK(p.isVacant());
}

// v4.16: si la NVS no deja vaciar el hueco tras despertar un huevo (no es un corte: un fallo de escritura), ese hueco
// no se vuelve a despertar en la sesion (el huevo saldria dos veces); el arranque lo arregla con "boxT"
TEST(boxeggs, un_hueco_que_no_se_vacia_no_se_despierta_otra_vez) {
  Pet p;
  game(p);
  p.setBagEggs(1);
  CHECK(p.boxPutEgg(3, EGG_PICK_MYSTERY));
  p.release();  // casa 0 vacia (el 1 ya lo esta)
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  while (p.hasFound()) p.popFound();
  CHECK(p.isVacant() && p.home(1).isVacant());
  mockNvsFailKey("box3");
  CHECK(p.wake(3, 0));          // el huevo, en casa; el hueco 3 no se pudo borrar
  CHECK(p.boxIsEgg(3));
  CHECK(!p.canWake(3, 1));      // no sale otra vez al hueco 1
  CHECK(!p.wake(3, 1));
  CHECK(p.home(1).isVacant());
  mockNvsFailKey(nullptr);
  Pet q;
  boot(q);
  CHECK(q.isEgg() && !q.isVacant());
  CHECK_EQ(q.boxState(3), (uint8_t)BOX_EMPTY);  // el arranque termino el despertar
  CHECK_EQ(eggsEverywhere(q), 1);
}

// v4.16: un "boxE" cuyo hueco no se puede vaciar al arrancar se queda hasta que se pueda
TEST(boxeggs, boxE_se_queda_hasta_que_el_hueco_se_vacia) {
  Pet p;
  game(p);
  p.setBagEggs(2);
  mockNvsCutAfter(2);  // "boxE" y el hueco 1; la mochila no llega
  p.boxPutEgg(1, EGG_PICK_MYSTERY);
  mockNvsCutAfter(-1);
  mockNvsFailKey("box1");
  {
    Pet q;
    boot(q);
    CHECK_EQ(q.items[IT_EGG], (uint8_t)2);
    Preferences nv;
    nv.begin("tamapoke", true);
    CHECK(nv.isKey("boxE"));  // no se pudo deshacer: se queda
    nv.end();
  }
  mockNvsFailKey(nullptr);
  Pet r;
  boot(r);
  CHECK_EQ(r.items[IT_EGG], (uint8_t)2);
  CHECK_EQ(r.boxState(1), (uint8_t)BOX_EMPTY);
  Preferences nv;
  nv.begin("tamapoke", true);
  CHECK(!nv.isKey("boxE"));
  nv.end();
}

// ---------------------------------------------------------------- v4.18: intercambios simetricos y mochila con casa llena

// con los 8 huecos llenos (2 bichos en casa + 5 bichos y 1 huevo en la caja), el huevo de la caja se intercambia con
// cualquier hueco de casa (0 o 1), con un corte de luz tras cada escritura
TEST(boxeggs, intercambio_huevo_de_caja_con_bicho_de_casa_y_cortes) {
  for (uint8_t slot = 0; slot < HOME_SLOTS; slot++) {
    Pet p;
    yardEgg(p, 10, 5, EGO_CAP, 25);  // Pikachu de captura: 30 - 10 - 5 = 15 min
    uint16_t left = p.eggMinutesLeft();
    CHECK(p.store(2, 0));  // huevo en caja 2
    // llenar casa 0 y casa 1 con bichos, y el resto de la caja (8/8 lleno)
    p.setBagEggs(2);
    CHECK(p.hatchFromBag(EGG_PICK_MYSTERY));
    p.hatchNow();
    p.onSlot(1, [&] { CHECK(p.hatchFromBag(EGG_PICK_MYSTERY)); p.hatchNow(); });
    for (uint8_t k = 0; k < BOX_SLOTS; k++)
      if (p.boxState(k) == BOX_EMPTY) CHECK(p.boxPut(k, p.toRecord()));
    CHECK_EQ(p.boxUsed(), (uint8_t)BOX_SLOTS);
    uint32_t petUid = p.home(slot).uid;
    CHECK(p.canWake(2, slot));
    p.flushSave();
    cutSweep([slot](Pet &x) { x.setClock(T0); x.wake(2, slot); }, [&](Pet &q, const std::string &at) {
      const PetLife &h = q.home(slot);
      bool before = h.hatched() && h.uid == petUid && q.boxIsEgg(2);
      bool after = h.isEgg() && !h.isVacant() && q.boxIsPet(2) && q.boxRecord(2).uid == petUid;
      CHECK_MSG(before || after, at + "ni antes ni despues del intercambio huevo<->bicho");
      CHECK_MSG(eggsEverywhere(q) == 1, at + "cambio la cuenta de huevos");
      if (after) {
        CHECK_MSG(h.eggSpecies() == 25 && h.eggIsCaptured(), at + "el huevo cambio");
        CHECK_MSG(leftAt(h) == left, at + "el tiempo cambio: " + std::to_string(leftAt(h)));
      }
    });
  }
}

// intercambio huevo de caja <-> huevo de casa (conocido y misterioso), con corte de luz tras cada escritura
TEST(boxeggs, intercambio_huevo_con_huevo_y_cortes) {
  for (int myst = 0; myst < 2; myst++) {
    Pet p;
    yardEgg(p, 20, 5, EGO_HEIR, 100);  // Voltorb en casa 0 (95 min)
    p.setBoxSlots(BOX_SLOTS);
    uint16_t leftHome = p.eggMinutesLeft();
    if (myst) {
      p.setBagEggs(1);
      CHECK(p.boxPutEgg(4, EGG_PICK_MYSTERY));  // misterioso sin poner en caja 4
    } else {
      CHECK(p.addKnownEgg(25, EGO_CAP));
      CHECK(p.boxPutEgg(4, 0));  // Pikachu de captura en caja 4
    }
    p.flushSave();
    cutSweep([](Pet &x) { x.setClock(T0); x.wake(4, 0); }, [&](Pet &q, const std::string &at) {
      CHECK_MSG(q.isEgg() && !q.isVacant(), at + "casa sin huevo");
      CHECK_MSG(q.boxIsEgg(4), at + "caja 4 sin huevo");
      CHECK_MSG(eggsEverywhere(q) == 2, at + "cuenta de huevos != 2");
      bool before = q.eggSpecies() == 100 && q.eggIsHeir() && q.boxRecord(4).speciesId == (myst ? 0 : 25);
      bool after = q.boxRecord(4).speciesId == 100 && eggRecordOrigin(q.boxRecord(4)) == EGO_HEIR &&
                   eggRecordMinutesLeft(q.boxRecord(4)) == leftHome &&
                   (myst ? (!q.eggIsCaptured() && !q.eggIsHeir() && q.eggSpecies() > 0) : (q.eggSpecies() == 25 && q.eggIsCaptured()));
      CHECK_MSG(before || after, at + "ni antes ni despues del intercambio huevo<->huevo");
    });
  }
}

// intercambio bicho de caja <-> huevo de casa (hueco 0 y hueco 1), con corte de luz tras cada escritura
TEST(boxeggs, intercambio_bicho_de_caja_con_huevo_de_casa_y_cortes) {
  for (uint8_t slot = 0; slot < HOME_SLOTS; slot++) {
    Pet p;
    yardEgg(p, 35, 10, EGO_HEIR, 133);  // Eevee en casa 0
    if (slot == 1) {
      CHECK(p.store(0, 0));
      CHECK(p.wake(0, 1));  // Eevee a casa 1
    }
    uint16_t left = p.eggMinutesLeftOf(p.home(slot));
    // un bicho en caja 3
    PetRecord b;
    memset(&b, 0, sizeof(b));
    b.speciesId = 4;
    b.growMin = 500;
    CHECK(p.boxPut(3, b));
    uint32_t bUid = p.boxRecord(3).uid;
    p.flushSave();
    cutSweep([slot](Pet &x) { x.setClock(T0); x.wake(3, slot); }, [&](Pet &q, const std::string &at) {
      const PetLife &h = q.home(slot);
      bool before = h.isEgg() && !h.isVacant() && q.boxIsPet(3) && q.boxRecord(3).uid == bUid;
      bool after = h.hatched() && h.uid == bUid && q.boxIsEgg(3);
      CHECK_MSG(before || after, at + "ni antes ni despues del intercambio bicho<->huevo");
      CHECK_MSG(eggsEverywhere(q) == 1, at + "cuenta de huevos != 1");
      if (after) {
        CHECK_MSG(q.boxRecord(3).speciesId == 133 && eggRecordOrigin(q.boxRecord(3)) == EGO_HEIR, at + "huevo en caja mal");
        CHECK_MSG(eggRecordMinutesLeft(q.boxRecord(3)) == left, at + "tiempo en caja mal");
      }
    });
  }
}

// abrir un huevo de la mochila con las dos casas ocupadas (si la caja tiene sitio): guarda el de casa elegido y pone el huevo
TEST(boxeggs, abrir_de_la_mochila_con_casa_llena_mueve_uno_a_la_caja) {
  Pet p;
  game(p, 4);  // casa 0 = Charmander
  p.setBagEggs(1);
  p.onSlot(1, [&] { CHECK(p.hatchFromBag(EGG_PICK_MYSTERY)); p.hatchNow(); });  // casa 1 = bicho
  uint32_t u0 = p.home(0).uid, u1 = p.home(1).uid;
  CHECK(p.addKnownEgg(25, EGO_CAP));  // Pikachu de captura en la mochila
  CHECK(p.canHatchFromBagTo(0));
  CHECK(p.canHatchFromBagTo(1));
  CHECK(p.hatchFromBagTo(1, 0));  // mueve casa 1 a caja 0 y pone Pikachu en casa 1
  CHECK(p.home(0).hatched() && p.home(0).uid == u0);
  CHECK(p.home(1).isEgg() && !p.home(1).isVacant() && p.home(1).eggSpecies() == 25 && p.home(1).eggIsCaptured());
  CHECK(p.boxIsPet(0) && p.boxRecord(0).uid == u1);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
  // tambien funciona sobre un huevo de casa (casa 1 -> caja 1 congelado, nuevo huevo -> casa 1)
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  CHECK(p.hatchFromBagTo(1, 0));
  CHECK(p.home(1).eggSpecies() == 100 && p.home(1).eggIsHeir());
  CHECK(p.boxIsEgg(1) && p.boxRecord(1).speciesId == 25);
  // con los 8 huecos llenos (6/6 caja + 2/2 casa), no se puede
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (p.boxState(k) == BOX_EMPTY) CHECK(p.boxPut(k, p.toRecord()));
  CHECK(p.addKnownEgg(133, EGO_CAP));
  CHECK(!p.canHatchFromBagTo(0));
  CHECK(!p.canHatchFromBagTo(1));
  CHECK(!p.hatchFromBagTo(0, 0));
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
}

// migracion de un huevo viejo en la incubadora (eggHeldFlag): a la caja si hay sitio, a la mochila si la caja esta llena
TEST(boxeggs, migracion_de_incubadora_vieja_al_arrancar) {
  // caso 1: caja con hueco -> migra a la caja conservando especie, shiny, origen y tiempo
  {
    Pet p;
    game(p, 4);
    p.eggHeldFlag = true;
    p.eggTarget = 25;
    p.eggShiny = true;
    p.eggCap = true;
    p.eggTaps = 1;
    p.eggSaved = 5;
    p.eggPlaced = eggPlacedFor(T0, 10);  // 30 - 10 - 5 = 15 min
    p.rename("A");
    Pet q;
    boot(q);
    CHECK(!q.eggHeld());
    CHECK(q.boxIsEgg(0));
    CHECK_EQ(q.boxRecord(0).speciesId, (int16_t)25);
    CHECK((q.boxRecord(0).flags & REC_SHINY) != 0);
    CHECK_EQ(eggRecordOrigin(q.boxRecord(0)), (uint8_t)EGO_CAP);
    CHECK_EQ(eggRecordMinutesLeft(q.boxRecord(0)), (uint32_t)(CAPTURE_EGG_MIN - 15));
    CHECK_EQ(q.boxRecord(0).trDef, (uint8_t)5);
  }
  // caso 2: caja llena, mochila con sitio -> migra a la mochila delante
  {
    Pet p;
    game(p, 4);
    for (uint8_t k = 0; k < BOX_SLOTS; k++) CHECK(p.boxPut(k, p.toRecord()));
    p.eggHeldFlag = true;
    p.eggTarget = 100;
    p.eggHeir = true;
    p.rename("A");
    Pet q;
    boot(q);
    CHECK(!q.eggHeld());
    CHECK_EQ(q.items[IT_EGG], (uint8_t)1);
    CHECK_EQ(q.knownEggs(), (uint8_t)1);
    CHECK_EQ(q.knownEggSpecies(0), (int16_t)100);
    CHECK_EQ(q.knownEggOrigin(0), (uint8_t)EGO_HEIR);
  }
  // caso 3: caja llena (6/6) Y mochila llena (30/30) -> se queda en eggHeldFlag para no perderlo
  {
    Pet p;
    game(p, 4);
    for (uint8_t k = 0; k < BOX_SLOTS; k++) CHECK(p.boxPut(k, p.toRecord()));
    p.setBagEggs(EGG_MAX);
    p.eggHeldFlag = true;
    p.eggTarget = 133;
    p.eggCap = true;
    p.rename("A");
    Pet q;
    boot(q);
    CHECK(q.eggHeld());
    CHECK_EQ(q.eggSpecies(), (int16_t)133);
  }
}
