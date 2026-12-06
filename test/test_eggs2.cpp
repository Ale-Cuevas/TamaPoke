// Huevos v2, v4.14 (docs/EGGS_V2.md §4): la lista de huevos conocidos de la mochila (los de captura y los
// herederos de una muerte, con su especie, su tirada shiny y su origen) en "cegg3", su migracion desde "cegg2" /
// "cegg", el huevo que se elige al abrir (bagEggOut / hatchFromBag con pick), la marca de heredero de un huevo de
// casa ("eheir" en el hueco 0, HRF_EGG_HEIR en "hm1") y las paginas del selector (eggpick.h).
#include <string>
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../eggpick.h"

static const uint32_t DAY = 20000;

static void hatchIt(Pet &p) {
  p.eggTap();
  p.eggTap();
  p.eggTap();
}

static void born(Pet &p, int16_t dex = 4) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  hatchIt(p);
  p.setClock(DAY * 86400 + 10 * 3600);
}

static void releaseAndWait(Pet &p) {
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

// la casa vacia (hueco 0; el 1 ya lo esta) y la mochila sin huevos (soltar sin nada trae el de regalo)
static void vacantHome(Pet &p) {
  born(p);
  releaseAndWait(p);
  while (p.hasFound()) p.popFound();
  p.setBagEggs(0);
  CHECK(p.isVacant());
}

// Pikachu de captura, Voltorb heredero y un misterioso
static void threeEggs(Pet &p) {
  CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  p.items[IT_EGG]++;
  CHECK_EQ(p.knownEggs(), (uint8_t)2);
  CHECK_EQ(p.mysteryEggs(), (uint8_t)1);
}

static void putCegg2(Preferences &nv, std::initializer_list<int16_t> dex, std::initializer_list<uint8_t> sh) {
  uint8_t c[CEGG2_LEN] = { (uint8_t)dex.size() };
  int i = 0;
  for (int16_t d : dex) {
    c[1 + 3 * i] = (uint8_t)(d & 0xFF);
    c[2 + 3 * i] = (uint8_t)((uint16_t)d >> 8);
    i++;
  }
  i = 0;
  for (uint8_t s : sh) c[3 + 3 * i++] = s;
  nv.putBytes("cegg2", c, sizeof(c));
}

// ---------------------------------------------------------------- la migracion

// una partida de v4.0-v4.13 ("cegg2", solo los de captura) carga los mismos huevos como EGO_CAP, en su orden y con
// su shiny; la carga escribe "cegg3" (37 bytes) y borra "cegg2"; otra carga no cambia nada
TEST(eggs2, migracion_de_cegg2_a_cegg3) {
  Pet p;
  born(p);
  p.setBagEggs(3);
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.remove("cegg3");
  putCegg2(nv, { 25, 384 }, { 1, 0 });
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)2);
  CHECK_EQ(q.captureEggs(), (uint8_t)2);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)25);
  CHECK_EQ(q.knownEggSpecies(1), (int16_t)384);
  CHECK(q.knownEggShiny(0));
  CHECK(!q.knownEggShiny(1));
  CHECK_EQ(q.knownEggOrigin(0), (uint8_t)EGO_CAP);
  CHECK_EQ(q.knownEggOrigin(1), (uint8_t)EGO_CAP);
  CHECK_EQ(q.mysteryEggs(), (uint8_t)1);
  CHECK(!nv.isKey("cegg2"));
  CHECK_EQ(nv.getBytesLength("cegg3"), (size_t)CEGG3_LEN);
  CHECK_EQ((int)CEGG3_LEN, 37);  // el tamano del blob es un formato guardado (KEGG_MAX 9)
  uint8_t a[CEGG3_LEN], b[CEGG3_LEN];
  CHECK_EQ(nv.getBytes("cegg3", a, sizeof(a)), (size_t)CEGG3_LEN);
  Pet r;
  r.begin();
  CHECK_EQ(r.knownEggs(), (uint8_t)2);
  CHECK_EQ(r.knownEggSpecies(1), (int16_t)384);
  CHECK_EQ(nv.getBytes("cegg3", b, sizeof(b)), (size_t)CEGG3_LEN);
  CHECK(memcmp(a, b, sizeof(a)) == 0);
  nv.end();
}

// un corte entre la escritura de "cegg3" y el borrado del viejo deja los dos: manda "cegg3" y el viejo se borra
TEST(eggs2, un_cegg2_que_quedo_tras_un_corte_no_manda) {
  Pet p;
  born(p);
  p.setBagEggs(2);
  CHECK(p.addKnownEgg(100, EGO_HEIR));  // "cegg3" = [Voltorb heredero]
  Preferences nv;
  nv.begin("tamapoke", false);
  putCegg2(nv, { 25, 133 }, { 0, 0 });  // el de antes, que no llego a borrarse
  const uint8_t old[CEGG_OLD_LEN] = { 1, 147, 0 };
  nv.putBytes("cegg", old, sizeof(old));
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)1);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(q.knownEggOrigin(0), (uint8_t)EGO_HEIR);
  CHECK(!nv.isKey("cegg2"));
  CHECK(!nv.isKey("cegg"));
  nv.end();
}

// la migracion con un corte tras cada escritura de la carga: los huevos nunca se pierden (o los lee "cegg2", o
// "cegg3" ya esta entero)
TEST(eggs2, la_migracion_con_un_corte_tras_cada_escritura) {
  Pet p;
  born(p);
  p.setBagEggs(3);
  p.flushSave();
  {
    Preferences nv;
    nv.begin("tamapoke", false);
    nv.remove("cegg3");
    putCegg2(nv, { 25, 133, 147 }, { 0, 1, 0 });
    nv.end();
  }
  mockNvsSnapshot();
  long total = 0;
  {
    Pet q;
    long w0 = mockNvsWrites();
    q.begin();
    total = mockNvsWrites() - w0;
  }
  CHECK(total >= 2);
  for (long n = 0; n <= total; n++) {
    mockNvsRestore();
    {
      Pet q;
      mockNvsCutAfter(n);
      q.begin();
      mockNvsCutAfter(-1);
    }
    Pet r;
    r.begin();
    std::string at = "corte tras " + std::to_string(n) + " de " + std::to_string(total);
    CHECK_MSG(r.knownEggs() == 3, at);
    CHECK_MSG(r.knownEggSpecies(0) == 25 && r.knownEggSpecies(1) == 133 && r.knownEggSpecies(2) == 147, at);
    CHECK_MSG(r.knownEggShiny(1) && !r.knownEggShiny(0), at);
    Preferences nv;
    nv.begin("tamapoke", true);
    CHECK_MSG(nv.isKey("cegg3") && !nv.isKey("cegg2"), at + ": la segunda carga termina la migracion");
    nv.end();
  }
}

// lo que no vale se salta al cargar: especie fuera de 1..DEX_COUNT u origen desconocido; y los invariantes: no mas
// conocidos que huevos en la mochila, ni mas de CAP_EGG_MAX de captura
TEST(eggs2, cegg3_con_basura_se_limpia_al_cargar) {
  Pet p;
  born(p);
  p.setBagEggs(ITEM_MAX);
  uint8_t c[CEGG3_LEN] = { 0 };
  auto put = [&](int i, int16_t d, uint8_t sh, uint8_t o) {
    c[1 + 4 * i] = (uint8_t)(d & 0xFF);
    c[2 + 4 * i] = (uint8_t)((uint16_t)d >> 8);
    c[3 + 4 * i] = sh;
    c[4 + 4 * i] = o;
  };
  put(0, 0, 0, EGO_CAP);          // especie 0
  put(1, 25, 0, 7);               // origen desconocido
  put(2, DEX_COUNT + 1, 0, EGO_HEIR);
  put(3, 1, 1, EGO_CAP);
  put(4, 4, 0, EGO_CAP);
  put(5, 7, 0, EGO_HEIR);
  put(6, 10, 0, EGO_CAP);
  put(7, 13, 0, EGO_CAP);
  put(8, 16, 0, EGO_CAP);  // el quinto de captura: sobra
  c[0] = 9;
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.putBytes("cegg3", c, sizeof(c));
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)5);
  CHECK_EQ(q.captureEggs(), (uint8_t)CAP_EGG_MAX);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)1);
  CHECK(q.knownEggShiny(0));
  CHECK_EQ(q.knownEggSpecies(2), (int16_t)7);
  CHECK_EQ(q.knownEggOrigin(2), (uint8_t)EGO_HEIR);
  CHECK_EQ(q.knownEggSpecies(4), (int16_t)13);
  // con menos huevos en la mochila que conocidos, sobran los ultimos
  q.setBagEggs(2);
  CHECK_EQ(q.knownEggs(), (uint8_t)2);
  CHECK_EQ(q.mysteryEggs(), (uint8_t)0);
  Pet r;
  r.begin();
  CHECK_EQ(r.knownEggs(), (uint8_t)2);
  CHECK(r.knownEggs() <= r.items[IT_EGG]);
  // un "cegg3" que dice mas de los que hay en "bpack" (una mochila de antes): tambien
  c[0] = 9;
  nv.putBytes("cegg3", c, sizeof(c));
  Pet s;
  s.begin();
  CHECK_EQ(s.knownEggs(), (uint8_t)2);
  nv.end();
}

// ---------------------------------------------------------------- cual sale

TEST(eggs2, abrir_un_huevo_conocido_concreto) {
  Pet p;
  vacantHome(p);
  threeEggs(p);
  bool sh = p.knownEggShiny(1);
  CHECK(p.hatchFromBag(1));  // Voltorb, el heredero
  CHECK(!p.isVacant() && p.isEgg());
  CHECK_EQ(p.eggSpecies(), (int16_t)100);
  CHECK_EQ(p.eggIsShiny(), sh);
  CHECK(p.eggIsHeir());
  CHECK(!p.eggIsCaptured());
  CHECK_EQ(p.eggMinutesLeftOf(p), (uint16_t)EGG_HATCH_MIN);  // el heredero: el temporizador de siempre
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)25);
  CHECK_EQ(p.mysteryEggs(), (uint8_t)1);
}

TEST(eggs2, abrir_el_de_captura_lo_marca_como_captura) {
  Pet p;
  vacantHome(p);
  threeEggs(p);
  bool sh = p.knownEggShiny(0);
  CHECK(p.hatchFromBag(0));
  CHECK_EQ(p.eggSpecies(), (int16_t)25);
  CHECK_EQ(p.eggIsShiny(), sh);
  CHECK(p.eggIsCaptured());
  CHECK(!p.eggIsHeir());
  CHECK_EQ(p.eggMinutesLeftOf(p), (uint16_t)CAPTURE_EGG_MIN);
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(p.captureEggs(), (uint8_t)0);
}

TEST(eggs2, abrir_uno_misterioso_no_toca_la_lista) {
  Pet p;
  vacantHome(p);
  threeEggs(p);
  CHECK(p.hatchFromBag(EGG_PICK_MYSTERY));
  CHECK(!p.isVacant() && p.isEgg());
  CHECK(!p.eggIsCaptured());
  CHECK(!p.eggIsHeir());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK_EQ(p.knownEggs(), (uint8_t)2);
  CHECK_EQ(p.mysteryEggs(), (uint8_t)0);
}

TEST(eggs2, el_primero_es_el_primer_conocido_y_sin_ellos_uno_misterioso) {
  Pet p;
  vacantHome(p);
  threeEggs(p);
  CHECK(p.hatchFromBag());  // EGG_PICK_FIRST, lo de siempre (freeHome)
  CHECK_EQ(p.eggSpecies(), (int16_t)25);
  CHECK(p.eggIsCaptured());
  Pet q;
  vacantHome(q);
  q.setBagEggs(1);
  CHECK(q.hatchFromBag(EGG_PICK_FIRST));
  CHECK(!q.eggIsCaptured() && !q.eggIsHeir());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)0);
}

TEST(eggs2, un_huevo_que_no_hay_no_cambia_nada) {
  Pet p;
  vacantHome(p);
  CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(!p.hatchFromBag(EGG_PICK_MYSTERY));  // solo hay uno, y es conocido
  CHECK(!p.hatchFromBag(1));
  CHECK(!p.hatchFromBag(-7));
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
}

// storing a pet still pulls the first known egg home (EGG_PICK_FIRST), with its origin
TEST(eggs2, guardar_trae_el_primer_conocido) {
  Pet p;
  born(p);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  p.items[IT_EGG]++;
  CHECK(p.store(0));
  CHECK_EQ(p.eggSpecies(), (int16_t)100);
  CHECK(p.eggIsHeir());
  CHECK_EQ(p.knownEggs(), (uint8_t)0);
  CHECK_EQ(p.mysteryEggs(), (uint8_t)1);
}

// ---------------------------------------------------------------- los topes

TEST(eggs2, kegg_respeta_los_topes) {
  Pet p;
  born(p);
  for (int i = 0; i < CAP_EGG_MAX; i++) CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(!p.addKnownEgg(25, EGO_CAP));  // los de captura, como mucho CAP_EGG_MAX (captureBlock)
  CHECK(p.addKnownEgg(1, EGO_HEIR));   // los herederos van aparte
  CHECK(!p.addKnownEgg(0, EGO_HEIR));
  CHECK(!p.addKnownEgg(DEX_COUNT + 1, EGO_HEIR));
  CHECK(!p.addKnownEgg(1, 0));
  p.setBagEggs(ITEM_MAX);
  CHECK_EQ(p.knownEggs(), (uint8_t)(CAP_EGG_MAX + 1));
  CHECK(!p.addKnownEgg(1, EGO_HEIR));  // la mochila llena
  CHECK(p.knownEggs() <= p.items[IT_EGG]);
}

// ---------------------------------------------------------------- el heredero de vuelta a la mochila

// un huevo heredero que esperaba en la incubadora (sale al guardar, espera al despertar a otro)
static void holdHeirEgg(Pet &p) {
  p.setBagEggs(0);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  CHECK(p.store(0));
  CHECK(p.eggIsHeir());
  CHECK(p.wake(0));
  CHECK(p.eggHeld());
  CHECK(p.eggIsHeir());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
}

// antes de v4.14 perdia su especie al volver a la mochila (solo los de captura la guardaban)
TEST(eggs2, el_heredero_de_la_incubadora_vuelve_a_la_mochila_con_su_especie) {
  Pet p;
  born(p);
  holdHeirEgg(p);
  bool sh = p.eggIsShiny();
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK(!p.eggIsHeir());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)1);
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(p.knownEggOrigin(0), (uint8_t)EGO_HEIR);
  CHECK_EQ(p.knownEggShiny(0), sh);
  Pet q;  // y sobrevive a un reinicio
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)1);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(q.knownEggOrigin(0), (uint8_t)EGO_HEIR);
}

// una muerte con huevo mientras otro heredero esperaba: el nuevo va a casa (heredero) y el que esperaba, a la
// mochila con su especie
TEST(eggs2, una_muerte_con_un_heredero_esperando_lo_guarda_en_la_mochila) {
  Pet p;
  born(p);
  holdHeirEgg(p);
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
  CHECK_EQ(p.eggSpecies(), heir);
  CHECK(p.eggIsHeir());
  CHECK(!p.eggIsCaptured());
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(p.knownEggOrigin(0), (uint8_t)EGO_HEIR);
}

// ---------------------------------------------------------------- la marca en la NVS

TEST(eggs2, eheir_del_hueco_0_sobrevive_a_un_reinicio_y_se_borra_al_nacer) {
  Pet p;
  vacantHome(p);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  CHECK(p.hatchFromBag(0));
  Pet q;
  q.begin();
  CHECK(q.eggIsHeir());
  CHECK(!q.eggIsCaptured());
  CHECK_EQ(q.eggSpecies(), (int16_t)100);
  q.hatchNow();
  CHECK(!q.eggIsHeir());
  q.flushSave();
  Pet r;
  r.begin();
  CHECK(!r.eggIsHeir());
}

TEST(eggs2, hm1_lleva_la_marca_de_heredero) {
  PetLife l;
  l.speciesId = -1;
  l.vacant = false;
  l.eggTarget = 100;
  l.eggHeir = true;
  HomeRec h = homeRecOf(l, 0);
  CHECK(h.flags & HRF_EGG_HEIR);
  CHECK(!(h.flags & HRF_EGG_CAP));
  CHECK(homeRecValid(h));
  PetLife m;
  homeRecApply(h, m);
  CHECK(m.eggHeir);
  CHECK(!m.eggCap);
  CHECK_EQ(m.eggTarget, (int16_t)100);
  l.eggHeir = false;
  h = homeRecOf(l, 0);
  CHECK(!(h.flags & HRF_EGG_HEIR));
  homeRecApply(h, m);
  CHECK(!m.eggHeir);
  // los bits que ya habia no se movieron (formato guardado, mismo HOME_REC_VER)
  CHECK_EQ((int)HRF_EGG_SHINY, 1);
  CHECK_EQ((int)HRF_EGG_CAP, 2);
  CHECK_EQ((int)HRF_EGG_HELD, 4);
  CHECK_EQ((int)HRF_DYING, 8);
  CHECK_EQ((int)HRF_NIGHT, 16);
  CHECK_EQ((int)HRF_EGG_HEIR, 32);
}

// el hueco 1: un heredero que llega alli va en "hm1" y vuelve igual tras un reinicio
TEST(eggs2, un_heredero_en_el_hueco_1_sobrevive_a_un_reinicio) {
  Pet p;
  vacantHome(p);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  CHECK(p.addKnownEgg(25, EGO_CAP));
  bool ok = false;
  p.onSlot(1, [&] { ok = p.hatchFromBag(0); });
  CHECK(ok);
  CHECK(p.home(1).eggIsHeir());
  p.flushSave();
  Pet q;
  q.begin();
  CHECK(q.home(1).eggIsHeir());
  CHECK_EQ(q.home(1).eggSpecies(), (int16_t)100);
  CHECK(!q.home(0).eggIsHeir());
  CHECK_EQ(q.knownEggs(), (uint8_t)1);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)25);
}

// ---------------------------------------------------------------- las paginas del selector

TEST(eggs2, paginas_del_selector) {
  CHECK_EQ(eggPickPages(0, 0), (uint8_t)0);
  CHECK_EQ(eggPickPages(2, 0), (uint8_t)2);
  CHECK_EQ(eggPickPages(2, 3), (uint8_t)3);  // los misteriosos, una sola pagina
  CHECK_EQ(eggPickPages(0, 4), (uint8_t)1);
  CHECK_EQ(eggPickOf(0, 2, 3), (int8_t)0);
  CHECK_EQ(eggPickOf(1, 2, 3), (int8_t)1);
  CHECK_EQ(eggPickOf(2, 2, 3), EGG_PICK_MYSTERY);
  CHECK_EQ(eggPickOf(3, 2, 3), EGG_PICK_NONE);
  CHECK_EQ(eggPickOf(2, 2, 0), EGG_PICK_NONE);
  CHECK_EQ(eggPickOf(0, 0, 1), EGG_PICK_MYSTERY);
  CHECK_EQ(eggPickStep(0, -1, 3), (uint8_t)0);  // sin dar la vuelta
  CHECK_EQ(eggPickStep(0, 1, 3), (uint8_t)1);
  CHECK_EQ(eggPickStep(2, 1, 3), (uint8_t)2);
  CHECK_EQ(eggPickStep(2, -1, 3), (uint8_t)1);
}
