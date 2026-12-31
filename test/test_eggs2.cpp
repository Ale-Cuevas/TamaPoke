// Huevos v2, v4.14 (docs/EGGS_V2.md §4): la lista de huevos conocidos de la mochila (los de captura y los
// herederos de una muerte, con su especie, su tirada shiny y su origen) en "cegg4" (v4.17; "cegg3" en v4.14-v4.16),
// su migracion desde "cegg3" / "cegg2" / "cegg", los espejos para un firmware de antes, el huevo que se elige al abrir (bagEggOut / hatchFromBag con pick), la marca de heredero de un huevo de
// casa ("eheir" en el hueco 0, HRF_EGG_HEIR en "hm1") y las paginas del selector (eggpick.h).
#include <string>
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "store_pull.h"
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
  p.dbgClearGifts();
  p.items[IT_LURE] = 0;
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
// su shiny; la carga escribe "cegg4" (121 bytes) y los espejos; otra carga no cambia nada
TEST(eggs2, migracion_de_cegg2_a_cegg4) {
  Pet p;
  born(p);
  p.setBagEggs(3);
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.remove("cegg3");
  nv.remove("cegg4");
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
  CHECK(nv.isKey("cegg2"));
  CHECK_EQ(nv.getBytesLength("cegg3"), (size_t)CEGG3_LEN);
  CHECK_EQ(nv.getBytesLength("cegg4"), (size_t)CEGG4_LEN);
  CHECK_EQ((int)CEGG3_LEN, 37);   // el tamano de los blobs es un formato guardado (CEGG3_N 9 de v4.14-v4.16...)
  CHECK_EQ((int)CEGG4_LEN, 121);  // ...y KEGG_MAX 30 de v4.17)
  uint8_t a[CEGG4_LEN], b[CEGG4_LEN];
  CHECK_EQ(nv.getBytes("cegg4", a, sizeof(a)), (size_t)CEGG4_LEN);
  Pet r;
  r.begin();
  CHECK_EQ(r.knownEggs(), (uint8_t)2);
  CHECK_EQ(r.knownEggSpecies(1), (int16_t)384);
  CHECK_EQ(nv.getBytes("cegg4", b, sizeof(b)), (size_t)CEGG4_LEN);
  CHECK(memcmp(a, b, sizeof(a)) == 0);
  nv.end();
}

// v4.14 -> v4.13 -> v4.14: el firmware de antes no conoce "cegg3" pero reescribe "cegg2" (abrio o capturo huevos).
// Al volver, "cegg2" no coincide con los de captura de "cegg3": mandan los de "cegg2" (en los huecos de captura, en
// orden; los que sobren, al final), los herederos de "cegg3" se quedan, y se reescriben los dos. El "cegg" de
// antes (el dex en un byte) se borra
TEST(eggs2, tras_volver_de_una_version_anterior_manda_su_cegg2) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  p.setBagEggs(4);  // mas uno de captura y uno misterioso: los que vera la v4.13 como huevos sin mas
  Preferences nv;
  nv.begin("tamapoke", false);
  // la v4.13 abrio Pikachu (el primero de "cegg2") y capturo dos: Eevee shiny y Snorlax
  putCegg2(nv, { 133, 143 }, { 1, 0 });
  const uint8_t old[CEGG_OLD_LEN] = { 1, 147, 0 };
  nv.putBytes("cegg", old, sizeof(old));
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)3);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)133);  // en el hueco de captura de Pikachu
  CHECK(q.knownEggShiny(0));
  CHECK_EQ(q.knownEggOrigin(0), (uint8_t)EGO_CAP);
  CHECK_EQ(q.knownEggSpecies(1), (int16_t)100);  // el heredero se queda
  CHECK_EQ(q.knownEggOrigin(1), (uint8_t)EGO_HEIR);
  CHECK_EQ(q.knownEggSpecies(2), (int16_t)143);
  CHECK(!q.knownEggShiny(2));
  CHECK_EQ(q.captureEggs(), (uint8_t)2);
  CHECK(!nv.isKey("cegg"));
  // reescritos los dos: otra carga da lo mismo y "cegg2" sigue siendo el espejo
  Pet r;
  r.begin();
  CHECK_EQ(r.knownEggs(), (uint8_t)3);
  CHECK_EQ(r.knownEggSpecies(0), (int16_t)133);
  CHECK_EQ(r.knownEggSpecies(1), (int16_t)100);
  CHECK_EQ(r.knownEggSpecies(2), (int16_t)143);
  uint8_t c2[CEGG2_LEN];
  CHECK_EQ(nv.getBytes("cegg2", c2, sizeof(c2)), (size_t)CEGG2_LEN);
  CHECK_EQ(c2[0], (uint8_t)(CEGG_MIRROR | 2));  // v4.17: con la marca de espejo (un firmware de antes lee 2)
  CHECK_EQ(c2[1] | (c2[2] << 8), 133);
  CHECK_EQ(c2[3], (uint8_t)1);
  CHECK_EQ(c2[4] | (c2[5] << 8), 143);
  // la v4.13 abre los dos de captura: "cegg2" vacio, solo queda el heredero
  putCegg2(nv, {}, {});
  Pet s2;
  s2.begin();
  CHECK_EQ(s2.knownEggs(), (uint8_t)1);
  CHECK_EQ(s2.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(s2.knownEggOrigin(0), (uint8_t)EGO_HEIR);
  nv.end();
}

// la migracion con un corte tras cada escritura de la carga: los huevos nunca se pierden (o los lee "cegg2", o
// "cegg3"/"cegg4" ya estan enteros)
TEST(eggs2, la_migracion_con_un_corte_tras_cada_escritura) {
  Pet p;
  born(p);
  p.setBagEggs(3);
  p.flushSave();
  {
    Preferences nv;
    nv.begin("tamapoke", false);
    nv.remove("cegg3");
    nv.remove("cegg4");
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
    CHECK_MSG(nv.isKey("cegg4") && nv.isKey("cegg3") && nv.isKey("cegg2"), at + ": la segunda carga termina la migracion");
    nv.end();
  }
}

// lo que no vale se salta al cargar: especie fuera de 1..DEX_COUNT u origen desconocido; y el invariante: no mas
// conocidos que huevos en la mochila (v4.17: sin tope de capturas). Una partida de v4.14-v4.16 (sin "cegg4")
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
  put(8, 16, 0, EGO_CAP);  // el quinto de captura: v4.17, se queda
  c[0] = 9;
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.putBytes("cegg3", c, sizeof(c));
  nv.remove("cegg2");  // (sin espejo: solo cuenta "cegg3")
  nv.remove("cegg4");
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)6);
  CHECK_EQ(q.captureEggs(), (uint8_t)5);
  CHECK_EQ(q.knownEggSpecies(5), (int16_t)16);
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
  nv.remove("cegg2");
  nv.remove("cegg4");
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

// v4.16: guardar ya no saca el primer conocido (la casa queda vacia, la lista igual); "Abrir un huevo" sin elegir
// (EGG_PICK_FIRST) sigue sacando el primero, con su origen
TEST(eggs2, guardar_deja_la_lista_y_abrir_trae_el_primer_conocido) {
  Pet p;
  born(p);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  p.items[IT_EGG]++;
  CHECK(p.store(0));
  CHECK(p.isVacant());
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK(p.hatchFromBag());
  CHECK_EQ(p.eggSpecies(), (int16_t)100);
  CHECK(p.eggIsHeir());
  CHECK_EQ(p.knownEggs(), (uint8_t)0);
  CHECK_EQ(p.mysteryEggs(), (uint8_t)1);
}

// ---------------------------------------------------------------- los topes

// v4.17: el unico tope es la mochila (EGG_MAX): los de captura ya no tienen el suyo (antes CAP_EGG_MAX)
TEST(eggs2, kegg_respeta_los_topes) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  for (int i = 0; i < CAP_EGG_MAX + 2; i++) CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK_EQ(p.captureEggs(), (uint8_t)(CAP_EGG_MAX + 2));
  CHECK(p.addKnownEgg(1, EGO_HEIR));
  CHECK(!p.addKnownEgg(0, EGO_HEIR));
  CHECK(!p.addKnownEgg(DEX_COUNT + 1, EGO_HEIR));
  CHECK(!p.addKnownEgg(1, 0));
  p.setBagEggs(EGG_MAX);
  CHECK_EQ(p.knownEggs(), (uint8_t)(CAP_EGG_MAX + 3));
  CHECK(!p.addKnownEgg(1, EGO_HEIR));  // la mochila llena (EGG_MAX)
  CHECK(!p.addKnownEgg(25, EGO_CAP));
  CHECK(p.knownEggs() <= p.items[IT_EGG]);
}

// la lista de pruebas: n conocidos, de captura (dex 1+i) y herederos (dex 200+i) alternos
static int16_t fillDex(int i) { return (int16_t)(i % 2 == 0 ? 1 + i : 200 + i); }
static uint8_t fillOrg(int i) { return i % 2 == 0 ? EGO_CAP : EGO_HEIR; }
static void fillKnown(Pet &p, int n) {
  for (int i = 0; i < n; i++) CHECK(p.addKnownEgg(fillDex(i), fillOrg(i)));
}

// v4.17: la lista de conocidos cubre la mochila entera (KEGG_MAX >= EGG_MAX): EGG_MAX huevos conocidos, de captura
// o herederos, se guardan todos en su orden y vuelven enteros tras reiniciar; el siguiente no cabe
TEST(eggs2, la_lista_guarda_toda_la_mochila_en_orden) {
  CHECK(KEGG_MAX >= EGG_MAX);
  Pet p;
  born(p);
  p.setBagEggs(0);
  fillKnown(p, EGG_MAX);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
  CHECK_EQ(p.knownEggs(), (uint8_t)EGG_MAX);
  CHECK_EQ(p.mysteryEggs(), (uint8_t)0);
  CHECK(!p.addKnownEgg(1, EGO_HEIR));  // el 31: no cabe
  CHECK(!p.addKnownEgg(1, EGO_CAP));
  Pet q;
  q.begin();
  CHECK_EQ(q.items[IT_EGG], (uint8_t)EGG_MAX);  // "bpack" guarda la cuenta en un byte: 30 vuelve entero
  CHECK_EQ(q.knownEggs(), (uint8_t)EGG_MAX);
  bool order = true;
  for (int i = 0; i < EGG_MAX; i++)
    order &= q.knownEggSpecies((uint8_t)i) == fillDex(i) && q.knownEggOrigin((uint8_t)i) == fillOrg(i) &&
             q.knownEggShiny((uint8_t)i) == p.knownEggShiny((uint8_t)i);
  CHECK(order);
}

// v4.17: los espejos son lo que guardaria una v4.14-v4.16 con las CEGG3_N primeras: "cegg3" esas entradas y "cegg2"
// los de captura de esas (CAP_EGG_MAX como mucho), los dos con CEGG_MIRROR en su n. Un firmware de antes lee como
// mucho CEGG3_N / CAP_EGG_MAX, asi que la marca no le cambia nada
TEST(eggs2, los_espejos_son_una_partida_de_antes) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  CHECK(p.addKnownEgg(300, EGO_HEIR));
  fillKnown(p, 13);  // 14: herederos y de captura alternos (7 de captura, 5 de ellos en las 9 primeras)
  Preferences nv;
  nv.begin("tamapoke", true);
  uint8_t c3[CEGG3_LEN], c2[CEGG2_LEN];
  CHECK_EQ(nv.getBytes("cegg3", c3, sizeof(c3)), (size_t)CEGG3_LEN);
  CHECK_EQ(nv.getBytes("cegg2", c2, sizeof(c2)), (size_t)CEGG2_LEN);
  nv.end();
  CHECK_EQ(c3[0], (uint8_t)(CEGG_MIRROR | CEGG3_N));
  bool same = true;
  for (int i = 0; i < CEGG3_N; i++)
    same &= (int16_t)(c3[1 + 4 * i] | (c3[2 + 4 * i] << 8)) == p.knownEggSpecies((uint8_t)i) &&
            c3[4 + 4 * i] == p.knownEggOrigin((uint8_t)i);
  CHECK(same);
  CHECK_EQ(c2[0], (uint8_t)(CEGG_MIRROR | CAP_EGG_MAX));
  for (int k = 0; k < CAP_EGG_MAX; k++) CHECK_EQ(c2[1 + 3 * k] | (c2[2 + 3 * k] << 8), (int)p.captureEggSpecies((uint8_t)k));
}

// una partida de v4.14-v4.16 ("cegg3" + "cegg2" sin marca, sin "cegg4") con la lista llena (9) y mas huevos: carga
// los 9 en su orden, los demas misteriosos; la carga escribe "cegg4" y los espejos con la marca. Despues ya se
// capturan mas de CAP_EGG_MAX y la lista pasa de 9
TEST(eggs2, migracion_de_una_partida_de_v416) {
  Pet p;
  born(p);
  p.setBagEggs(12);
  uint8_t c3[CEGG3_LEN] = { CEGG3_N };
  for (int i = 0; i < CEGG3_N; i++) {
    c3[1 + 4 * i] = (uint8_t)fillDex(i);  // (todos < 256)
    c3[3 + 4 * i] = i == 2;
    c3[4 + 4 * i] = fillOrg(i);
  }
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.remove("cegg4");
  nv.putBytes("cegg3", c3, sizeof(c3));
  putCegg2(nv, { fillDex(0), fillDex(2), fillDex(4), fillDex(6) }, { 0, 1, 0, 0 });  // los de captura, como v4.16
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)CEGG3_N);
  CHECK_EQ(q.mysteryEggs(), (uint8_t)(12 - CEGG3_N));
  bool order = true;
  for (int i = 0; i < CEGG3_N; i++)
    order &= q.knownEggSpecies((uint8_t)i) == fillDex(i) && q.knownEggOrigin((uint8_t)i) == fillOrg(i);
  CHECK(order);
  CHECK(q.knownEggShiny(2));
  CHECK_EQ(nv.getBytesLength("cegg4"), (size_t)CEGG4_LEN);
  uint8_t r3[CEGG3_LEN];
  CHECK_EQ(nv.getBytes("cegg3", r3, sizeof(r3)), (size_t)CEGG3_LEN);
  CHECK_EQ(r3[0], (uint8_t)(CEGG_MIRROR | CEGG3_N));
  nv.end();
  for (int i = 0; i < 3; i++) CHECK(q.addKnownEgg((int16_t)(150 + i), EGO_CAP));
  CHECK_EQ(q.knownEggs(), (uint8_t)(CEGG3_N + 3));
  CHECK_EQ(q.captureEggs(), (uint8_t)(5 + 3));
  Pet r;
  r.begin();
  CHECK_EQ(r.knownEggs(), (uint8_t)(CEGG3_N + 3));
  CHECK_EQ(r.knownEggSpecies(CEGG3_N + 2), (int16_t)152);
}

// v4.17 -> v4.16 -> v4.17: la v4.16 solo ve las 9 primeras ("cegg3"); abrio la primera y capturo una (al final de las
// suyas) y lo reescribe sin la marca. Al volver, sus 9 ocupan el sitio de las 9 primeras y la cola de "cegg4" (para
// ella, huevos misteriosos) va detras: nada se pierde ni se repite
TEST(eggs2, tras_volver_de_v416_su_cegg3_y_la_cola) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  fillKnown(p, 12);
  uint8_t c3[CEGG3_LEN] = { CEGG3_N };
  for (int i = 0; i < CEGG3_N - 1; i++) {  // las 8 que le quedan (1..8) y la nueva captura
    c3[1 + 4 * i] = (uint8_t)fillDex(i + 1);
    c3[4 + 4 * i] = fillOrg(i + 1);
  }
  c3[1 + 4 * (CEGG3_N - 1)] = 133;
  c3[4 + 4 * (CEGG3_N - 1)] = EGO_CAP;
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.putBytes("cegg3", c3, sizeof(c3));
  putCegg2(nv, { fillDex(2), fillDex(4), fillDex(6), fillDex(8) }, { 0, 0, 0, 0 });
  nv.end();
  Pet q;
  q.begin();
  CHECK_EQ(q.items[IT_EGG], (uint8_t)12);
  CHECK_EQ(q.knownEggs(), (uint8_t)12);
  bool order = true;
  for (int i = 0; i < CEGG3_N - 1; i++) order &= q.knownEggSpecies((uint8_t)i) == fillDex(i + 1);
  CHECK(order);
  CHECK_EQ(q.knownEggSpecies(CEGG3_N - 1), (int16_t)133);
  for (int i = CEGG3_N; i < 12; i++) CHECK_EQ(q.knownEggSpecies((uint8_t)i), fillDex(i));
  Pet r;  // reescritos: otra carga da lo mismo
  r.begin();
  CHECK_EQ(r.knownEggs(), (uint8_t)12);
  CHECK_EQ(r.knownEggSpecies(CEGG3_N - 1), (int16_t)133);
  CHECK_EQ(r.knownEggSpecies(11), fillDex(11));
}

// v4.17 -> v4.13 -> v4.17: la v4.13 solo ve "cegg2" (los 4 primeros de captura de las 9 primeras); abrio el primero
// y capturo uno. Al volver, esos 4 sitios toman los suyos en orden; los demas de captura y los herederos se quedan
TEST(eggs2, tras_volver_de_v413_su_cegg2_con_mas_de_4_de_captura) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  fillKnown(p, 14);  // de captura: 1, 3, 5, 7, 9 (en las 9 primeras), 11, 13
  Preferences nv;
  nv.begin("tamapoke", false);
  putCegg2(nv, { fillDex(2), fillDex(4), fillDex(6), 143 }, { 0, 0, 0, 1 });
  nv.end();
  Pet q;
  q.begin();
  CHECK_EQ(q.knownEggs(), (uint8_t)14);
  CHECK_EQ(q.captureEggs(), (uint8_t)7);
  int16_t want[14] = { fillDex(2), fillDex(1), fillDex(4), fillDex(3), fillDex(6), fillDex(5), 143,
                       fillDex(7), fillDex(8), fillDex(9), fillDex(10), fillDex(11), fillDex(12), fillDex(13) };
  bool order = true;
  for (int i = 0; i < 14; i++) order &= q.knownEggSpecies((uint8_t)i) == want[i];
  CHECK(order);
  CHECK(q.knownEggShiny(6));
}

// v4.17: capturar con una lista larga y un corte tras cada escritura: la lista vuelve como antes (la captura queda
// como un huevo misterioso de mas) o con la captura al final; nunca pierde ni repite uno de antes
TEST(eggs2, capturar_con_la_lista_larga_y_un_corte_tras_cada_escritura) {
  Pet base;
  born(base);
  base.setBagEggs(0);
  fillKnown(base, 12);
  base.flushSave();
  mockNvsSnapshot();
  long total = 0;
  {
    Pet p;
    p.begin();
    long w0 = mockNvsWrites();
    CHECK(p.addKnownEgg(133, EGO_CAP));
    total = mockNvsWrites() - w0;
  }
  CHECK(total >= 4);
  for (long n = 0; n <= total; n++) {
    mockNvsRestore();
    {
      Pet p;
      p.begin();
      mockNvsCutAfter(n);
      p.addKnownEgg(133, EGO_CAP);
      mockNvsCutAfter(-1);
    }
    Pet q;
    q.begin();
    std::string at = "corte tras " + std::to_string(n) + " de " + std::to_string(total);
    CHECK_MSG(q.knownEggs() == 12 || q.knownEggs() == 13, at);
    bool old = true;
    for (int i = 0; i < 12; i++) old &= q.knownEggSpecies((uint8_t)i) == fillDex(i);
    CHECK_MSG(old, at + ": los de antes, en su orden");
    if (q.knownEggs() == 13) CHECK_MSG(q.knownEggSpecies(12) == 133, at);
    CHECK_MSG(q.knownEggs() <= q.items[IT_EGG], at);
    Pet r;  // y la carga lo dejo coherente: otra da lo mismo
    r.begin();
    CHECK_MSG(r.knownEggs() == q.knownEggs(), at);
  }
}

// v4.17: sacar el primero de una lista larga (la lista antes que "bpack") con un corte tras cada escritura: o sigue
// en la lista (un huevo de mas, como antes de v4.17) o salio y los demas siguen en su orden; nunca uno repetido
TEST(eggs2, sacar_de_la_lista_larga_con_un_corte_tras_cada_escritura) {
  Pet base;
  vacantHome(base);
  fillKnown(base, 12);
  base.flushSave();
  mockNvsSnapshot();
  long total = 0;
  {
    Pet p;
    p.begin();
    long w0 = mockNvsWrites();
    CHECK(p.hatchFromBag(0));
    total = mockNvsWrites() - w0;
  }
  CHECK(total > 4);
  for (long n = 0; n <= total; n++) {
    mockNvsRestore();
    {
      Pet p;
      p.begin();
      mockNvsCutAfter(n);
      p.hatchFromBag(0);
      mockNvsCutAfter(-1);
    }
    Pet q;
    q.begin();
    std::string at = "corte tras " + std::to_string(n) + " de " + std::to_string(total);
    int from = q.knownEggs() == 12 ? 0 : 1;
    CHECK_MSG(q.knownEggs() == 12 || q.knownEggs() == 11, at);
    bool order = true;
    for (int i = from; i < 12; i++) order &= q.knownEggSpecies((uint8_t)(i - from)) == fillDex(i);
    CHECK_MSG(order, at + ": los demas, en su orden y sin repetir");
    bool home = q.isEgg() && !q.isVacant();
    int eggs = q.items[IT_EGG] + (home ? 1 : 0);
    CHECK_MSG(eggs >= 12 && eggs <= 13, at + ": " + std::to_string(eggs) + " huevos");
    CHECK_MSG(q.knownEggs() <= q.items[IT_EGG], at);
  }
}

// ---------------------------------------------------------------- el heredero de vuelta a la mochila

// v4.18: despertar sobre un huevo heredero lo pasa a la caja 0 con su especie, tirada y origen
static void holdHeirEgg(Pet &p) {
  p.setBagEggs(0);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  CHECK(storePull(p, 0));
  CHECK(p.eggIsHeir());
  CHECK(p.wake(0));
  CHECK(!p.eggHeld());
  CHECK(p.boxIsEgg(0));
  CHECK_EQ(p.boxRecord(0).speciesId, (int16_t)100);
  CHECK_EQ(eggRecordOrigin(p.boxRecord(0)), (uint8_t)EGO_HEIR);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
}

TEST(eggs2, el_heredero_de_la_incubadora_vuelve_a_la_mochila_con_su_especie) {
  Pet p;
  born(p);
  holdHeirEgg(p);
  bool sh = (p.boxRecord(0).flags & REC_SHINY) != 0;
  releaseAndWait(p);
  CHECK(p.isVacant());
  CHECK(p.boxIsEgg(0));
  CHECK_EQ(p.boxRecord(0).speciesId, (int16_t)100);
  CHECK_EQ(eggRecordOrigin(p.boxRecord(0)), (uint8_t)EGO_HEIR);
  CHECK_EQ((p.boxRecord(0).flags & REC_SHINY) != 0, sh);
  Pet q;  // y sobrevive a un reinicio
  q.begin();
  CHECK(q.boxIsEgg(0));
  CHECK_EQ(q.boxRecord(0).speciesId, (int16_t)100);
  CHECK_EQ(eggRecordOrigin(q.boxRecord(0)), (uint8_t)EGO_HEIR);
}

// una muerte con huevo mientras otro heredero esta en la caja: el nuevo va a casa (heredero) y el de la caja sigue ahi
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
  CHECK(p.boxIsEgg(0));
  CHECK_EQ(p.boxRecord(0).speciesId, (int16_t)100);
  CHECK_EQ(eggRecordOrigin(p.boxRecord(0)), (uint8_t)EGO_HEIR);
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

// un "eheir" que quedo de antes (una version anterior abrio el huevo sin conocer la clave): sin huevo en el hueco 0,
// no vale
TEST(eggs2, un_eheir_sin_huevo_en_el_hueco_0_se_ignora) {
  Pet p;
  born(p);
  p.flushSave();
  Preferences nv;
  nv.begin("tamapoke", false);
  nv.putBool("eheir", true);
  nv.end();
  Pet q;
  q.begin();
  CHECK(q.hatched());
  CHECK(!q.eggIsHeir());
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

// ---------------------------------------------------------------- el amuleto

// un huevo conocido trae su tirada shiny: no gasta el amuleto. Uno misterioso se sortea al salir y lo gasta
TEST(eggs2, el_amuleto_solo_lo_gasta_un_huevo_misterioso) {
  for (uint8_t o : { (uint8_t)EGO_CAP, (uint8_t)EGO_HEIR }) {
    Pet p;
    vacantHome(p);
    CHECK(p.addKnownEgg(25, o));
    p.items[IT_CHARM] = 1;
    CHECK(p.hatchFromBag(0));
    CHECK_EQ(p.items[IT_CHARM], (uint8_t)1);
  }
  Pet q;
  vacantHome(q);
  q.setBagEggs(1);
  q.items[IT_CHARM] = 1;
  CHECK(q.hatchFromBag(EGG_PICK_MYSTERY));
  CHECK_EQ(q.items[IT_CHARM], (uint8_t)0);
}

// ---------------------------------------------------------------- guardar en el hueco 1 sin "hm1"

// dos bichos en casa (como test_home2.cpp: A en el 1, B en el 0) y la caja vacia
static void twoPets(Pet &p) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(1000);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.dbgClearGifts();
  p.items[IT_LURE] = 0;
  p.items[IT_EGG] = ITEM_MAX;
  hatchIt(p);
  p.setClock(DAY * 86400 + 10 * 3600);
  CHECK(storePull(p, 0, 0));
  hatchIt(p);
  p.speciesId = 7;
  CHECK(p.wake(0, 1));
  CHECK(p.home(0).hatched());
  CHECK(p.home(1).hatched());
}

// freeHome saco un huevo conocido hacia el hueco 1 y "hm1" no se pudo escribir: store() lo deshace en RAM, la lista
// de conocidos tambien (especie, shiny y origen, en su orden)
TEST(eggs2, guardar_en_el_hueco_1_sin_hm1_devuelve_la_lista) {
  Pet p;
  twoPets(p);
  p.setBagEggs(0);
  CHECK(p.addKnownEgg(100, EGO_HEIR));
  CHECK(p.addKnownEgg(25, EGO_CAP));
  bool sh0 = p.knownEggShiny(0), sh1 = p.knownEggShiny(1);
  mockNvsFailKey("hm1");
  CHECK(!storePull(p, 0, 1));
  mockNvsFailKey(nullptr);
  CHECK(p.home(1).hatched());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)2);
  CHECK_EQ(p.knownEggs(), (uint8_t)2);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)100);
  CHECK_EQ(p.knownEggOrigin(0), (uint8_t)EGO_HEIR);
  CHECK_EQ(p.knownEggShiny(0), sh0);
  CHECK_EQ(p.knownEggSpecies(1), (int16_t)25);
  CHECK_EQ(p.knownEggOrigin(1), (uint8_t)EGO_CAP);
  CHECK_EQ(p.knownEggShiny(1), sh1);
}

// ---------------------------------------------------------------- el orden al sacar un huevo

// sacar un huevo conocido escribe la lista antes que "bpack": un corte entre las dos deja un huevo misterioso de
// mas, nunca recorta de la lista el que se quedo (Voltorb) ni pierde un huevo
TEST(eggs2, sacar_un_conocido_con_un_corte_tras_cada_escritura) {
  Pet base;
  vacantHome(base);
  CHECK(base.addKnownEgg(25, EGO_CAP));
  CHECK(base.addKnownEgg(100, EGO_HEIR));
  base.flushSave();
  mockNvsSnapshot();
  long total = 0;
  {
    Pet p;
    p.begin();
    long w0 = mockNvsWrites();
    CHECK(p.hatchFromBag(0));  // sale Pikachu
    total = mockNvsWrites() - w0;
  }
  CHECK(total > 3);
  for (long n = 0; n <= total; n++) {
    mockNvsRestore();
    {
      Pet p;
      p.begin();
      mockNvsCutAfter(n);
      p.hatchFromBag(0);
      mockNvsCutAfter(-1);
    }
    Pet q;
    q.begin();
    std::string at = "corte tras " + std::to_string(n) + " de " + std::to_string(total);
    bool home = q.isEgg() && !q.isVacant();
    bool voltorb = false;
    for (uint8_t i = 0; i < q.knownEggs(); i++) voltorb |= q.knownEggSpecies(i) == 100;
    CHECK_MSG(voltorb, at + ": Voltorb salio de la lista sin salir de la mochila");
    int eggs = q.items[IT_EGG] + (home ? 1 : 0);
    CHECK_MSG(eggs >= 2 && eggs <= 3, at + ": " + std::to_string(eggs) + " huevos");
    CHECK_MSG(q.knownEggs() <= q.items[IT_EGG], at);
  }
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

// v4.16: las pastillas del selector. Abrir (casa vacia) y A la Caja (desde la caja) siempre la suya; solo para mirar
// (la mochila), cada una cuando se puede, y ninguna si no hay sitio
TEST(eggs2, pastillas_del_selector) {
  EggPickPills a = eggPickPills(EGGPK_HATCH, false, true);
  CHECK(a.hatch && !a.box);
  a = eggPickPills(EGGPK_BOX, true, false);
  CHECK(!a.hatch && a.box);
  a = eggPickPills(EGGPK_VIEW, true, true);
  CHECK(a.hatch && a.box);
  a = eggPickPills(EGGPK_VIEW, false, true);
  CHECK(!a.hatch && a.box);
  a = eggPickPills(EGGPK_VIEW, false, false);
  CHECK(!a.hatch && !a.box);
}

// v4.17/v4.18: un heredero viejo de la incubadora (eggHeldFlag) con la mochila casi llena y la caja llena vuelve
// delante en la lista al arrancar (boxBootLegacyHeld): nada se vuelve misterioso ni se quita el ultimo (una captura)
TEST(eggs2, el_de_la_incubadora_con_la_mochila_casi_llena_va_delante) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  for (uint8_t k = 0; k < BOX_SLOTS; k++) CHECK(p.boxPut(k, p.toRecord()));  // caja llena
  for (int i = 0; i < EGG_MAX - 2; i++) CHECK(p.addKnownEgg((int16_t)(1 + i), EGO_HEIR));
  CHECK(p.addKnownEgg(25, EGO_CAP));  // el ultimo: una captura
  CHECK_EQ(p.knownEggs(), (uint8_t)(EGG_MAX - 1));
  p.eggHeldFlag = true;
  p.eggTarget = 100;
  p.eggHeir = true;
  p.rename("A");  // guarda
  Pet q;
  q.begin();  // boxBootLegacyHeld: caja llena -> devuelve el heredero delante en la mochila
  CHECK(!q.eggHeld());
  CHECK_EQ(q.items[IT_EGG], (uint8_t)EGG_MAX);
  CHECK_EQ(q.knownEggs(), (uint8_t)EGG_MAX);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)100);  // delante
  CHECK_EQ(q.knownEggOrigin(0), (uint8_t)EGO_HEIR);
  CHECK_EQ(q.knownEggSpecies(EGG_MAX - 1), (int16_t)25);  // la captura sigue ahi
  CHECK_EQ(q.knownEggOrigin(EGG_MAX - 1), (uint8_t)EGO_CAP);
  CHECK_EQ(q.mysteryEggs(), (uint8_t)0);
}

// ---------------------------------------------------------------- v4.45: borrar huevos de la mochila

TEST(eggs2, borrar_el_elegido_y_nada_mas) {
  Pet p;
  born(p);
  p.setBagEggs(0);
  threeEggs(p);
  CHECK(!p.deleteBagEgg(2));  // no existe
  CHECK(!p.deleteBagEgg(EGG_PICK_FIRST));
  CHECK(p.deleteBagEgg(0));
  CHECK_EQ(p.items[IT_EGG], (uint16_t)2);
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)100);
  CHECK(p.deleteBagEgg(EGG_PICK_MYSTERY));
  CHECK(!p.deleteBagEgg(EGG_PICK_MYSTERY));
  Pet q;
  q.begin();
  CHECK_EQ(q.items[IT_EGG], (uint16_t)1);
  CHECK_EQ(q.knownEggs(), (uint8_t)1);
  CHECK_EQ(q.knownEggSpecies(0), (int16_t)100);
}

// el ultimo, sin bicho ni huevo en ningun sitio, no se borra
TEST(eggs2, el_ultimo_huevo_sin_nada_mas_no_se_borra) {
  Pet p;
  vacantHome(p);
  p.setBagEggs(1);
  if (!p.items[IT_EGG] || !p.isVacant()) p.addKnownEgg(25, EGO_CAP);
  CHECK(p.isVacant());
  CHECK(!p.canDeleteBagEgg());
  CHECK(!p.deleteBagEgg(EGG_PICK_MYSTERY));
  CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(p.canDeleteBagEgg());  // con otro huevo, si
}

// cortado tras cualquier escritura: nunca se pierde un huevo que no era el elegido
TEST(eggs2, borrar_cortado_no_pierde_otro) {
  for (long n = 0; n < 8; n++) {
    Pet p;
    born(p);
    p.setBagEggs(0);
    threeEggs(p);
    mockNvsCutAfter(n);
    p.deleteBagEgg(0);
    mockNvsCutAfter(-1);
    Pet q;
    q.begin();
    CHECK(q.items[IT_EGG] >= 2);
    bool heir = false;
    for (uint8_t i = 0; i < q.knownEggs(); i++) heir |= q.knownEggSpecies(i) == 100;
    CHECK(heir);
  }
}

// v4.45 (review): con un huevo envuelto y sin bicho no se puede borrar el ultimo de la mochila
TEST(eggs2, un_huevo_envuelto_no_permite_borrar_el_ultimo) {
  Pet p;
  vacantHome(p);
  CHECK(p.addKnownEgg(25, EGO_CAP));
  CHECK(p.addGift(IT_EGG));
  CHECK(p.giftEggs() > 0);
  CHECK(!p.canDeleteBagEgg());
  CHECK(!p.deleteBagEgg(0));
}
