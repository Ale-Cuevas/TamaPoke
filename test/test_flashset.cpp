// Las especies de cada placa (artset.h, flashset.h, noart.h).
//
// En la build por defecto (AMOLED-2.16, todas las especies en la SD) los tests fijan que artset.h no cambia
// nada: cada funcion "de la placa" da lo mismo que dex.h. Es una promesa de diseno (la 2.16 sigue igual), no un
// numero de tuning.h.
//
// La misma fuente se compila tambien con -D BOARD_AMOLED_175C (test/Makefile: build/tamapoke_tests_175c, que
// run_tests.sh lanza aparte): ahi comprueba que con el conjunto de tools/flash_set.txt ningun camino que produce
// una especie (huevos, salvajes, capturas, viajes, evoluciones, fases, iniciales) da una fuera de la flash.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../artset.h"
#include "../encounter.h"
#include "../stage.h"
#include "../dexpage.h"
#include "../travel.h"

#ifndef BOARD_AMOLED_175C

TEST(flashset, en_la_216_artset_da_lo_mismo_que_dex) {
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    CHECK(speciesOnBoard(d));
    CHECK_EQ((int)dexBoardRarity(d), (int)DEX_TBL[d].rarity);
    CHECK_EQ(dexBoardBase(d), DEX_TBL[d].base);
    CHECK_EQ(dexBoardFinal(d), DEX_TBL[d].evolvesTo == 0);
    CHECK_EQ(dexBoardHasBranches(d), dexHasBranches(d));
    int16_t a[EVO_BRANCH_MAX], b[EVO_BRANCH_MAX];
    uint8_t na = dexEvoOptions(d, a), nb = dexBoardEvoOptions(d, b);
    CHECK_EQ((int)na, (int)nb);
    for (uint8_t i = 0; i < na && i < nb; i++) CHECK_EQ(a[i], b[i]);
  }
}

TEST(flashset, en_la_216_las_fases_y_los_iniciales_no_cambian) {
  for (uint8_t s = 0; s < STAGE_ALL; s++) {
    CHECK_EQ(stageBossDex(s), stageDef(s).bossDex);
    int16_t pool[STAGE_POOL_MAX];
    const StageDef &def = stageDef(s);
    CHECK_EQ((int)stageBoardPool(s, pool), (int)def.poolN);
    for (uint8_t i = 0; i < def.poolN; i++) CHECK_EQ(pool[i], def.pool[i]);
  }
  uint8_t g[GAL_GENS];
  CHECK_EQ((int)starterGensOnBoard(g), GAL_GENS);
  CHECK_EQ((int)starterGenStep(0, true), 1);   // como antes: deslizar pasa a la siguiente, con vuelta
  CHECK_EQ((int)starterGenStep(0, false), 2);
  CHECK_EQ((int)starterGenStep(2, true), 0);
  for (uint8_t gg = 0; gg < GAL_GENS; gg++)
    for (int i = 0; i < STARTER_PER_GEN; i++) CHECK_EQ(starterDex(gg, i), STARTER_DEX[gg][i]);
  CHECK_EQ(boardSpeciesCount(), (unsigned)DEX_COUNT);
}

#endif

// Un conjunto de la flash mas pequeno que Kanto (tools/flash_set.txt es editable): las tablas fijas (fases,
// iniciales) no deben sacar especies de fuera. Se prueba con un conjunto de mentira en las dos placas
static bool tinySet(int16_t d) { return d >= 10 && d <= 30; }  // Caterpie..Nidorina: sin iniciales ni jefes
static bool fireless(int16_t d) { return d >= 1 && d <= 3; }   // solo la linea de Bulbasaur

TEST(flashset, con_un_conjunto_pequeno_las_fases_no_salen_de_el) {
  for (uint8_t s = 0; s < STAGE_ALL; s++) {
    CHECK(tinySet(stageBossDex(s, tinySet)));
    int16_t pool[STAGE_POOL_MAX];
    const uint8_t n = stageBoardPool(s, pool, tinySet);
    CHECK(n >= 1);
    for (uint8_t i = 0; i < n; i++) CHECK(tinySet(pool[i]));
    for (uint8_t i = 0; i < n; i++)
      for (uint8_t k = 0; k < i; k++) CHECK(pool[i] != pool[k]);
  }
}

static bool onePerGen(int16_t d) { return d == 1 || d == 155 || d == 258; }  // Bulbasaur, Cyndaquil, Mudkip

TEST(flashset, con_un_conjunto_sin_iniciales_salen_especies_del_conjunto) {
  uint8_t g[GAL_GENS];
  CHECK_EQ((int)starterGensOnBoard(g, tinySet), 1);
  CHECK_EQ((int)g[0], 0);
  for (int i = 0; i < STARTER_PER_GEN; i++) {
    CHECK(starterSlotAvailable(0, i, tinySet));
    const int16_t d = starterDex(0, i, tinySet);
    CHECK(tinySet(d));
    CHECK_EQ((int)DEX_TBL[d].rarity, (int)R_COMUN);
  }
  CHECK(starterDex(0, 0, tinySet) != starterDex(0, 1, tinySet));  // sin Planta ni Fuego: comunes distintas

  // solo Bulbasaur: Kanto aparece con Bulbasaur elegible y Charmander/Squirtle como siluetas bloqueadas
  CHECK_EQ((int)starterGensOnBoard(g, fireless), 1);
  CHECK_EQ((int)g[0], 0);
  CHECK(starterSlotAvailable(0, 0, fireless));
  CHECK(!starterSlotAvailable(0, 1, fireless));
  CHECK(!starterSlotAvailable(0, 2, fireless));
  CHECK_EQ(starterDex(0, 0, fireless), (int16_t)1);
  CHECK_EQ(starterDex(0, 1, fireless), (int16_t)4);
  CHECK_EQ(starterDex(0, 2, fireless), (int16_t)7);

  // un inicial de cada generacion (1.75C): aparecen las 3 pestanas y solo el presente de cada gen se puede elegir
  CHECK_EQ((int)starterGensOnBoard(g, onePerGen), 3);
  CHECK_EQ((int)g[0], 0);
  CHECK_EQ((int)g[1], 1);
  CHECK_EQ((int)g[2], 2);
  for (uint8_t gen = 0; gen < GAL_GENS; gen++) {
    for (int i = 0; i < STARTER_PER_GEN; i++) {
      bool expect = (i == (int)gen);  // Kanto[0]=1, Johto[1]=155, Hoenn[2]=258
      CHECK_EQ(starterSlotAvailable(gen, i, onePerGen), expect);
      CHECK_EQ(starterDex(gen, i, onePerGen), STARTER_DEX[gen][i]);
    }
  }
}

#ifdef BOARD_AMOLED_175C

static bool inSet(int16_t d) { return flashSetHas(d); }

static void fsBorn(Pet &p, int16_t starter = 4) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(0);
  mockSerialSilence(true);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(starter);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.setClock(20000UL * 86400 + 8 * 3600);
}

TEST(flashset175c, el_conjunto_por_defecto_es_kanto) {
  CHECK_EQ(FLASH_SET_COUNT, 151);
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    CHECK_EQ(flashSetHas(d), d <= 151);
    CHECK_EQ(speciesHasArt(d), flashSetHas(d));  // noart.h lo mete en speciesHasArt (NO_ART esta vacia)
  }
  CHECK(!flashSetHas(0));
  CHECK(!flashSetHas(DEX_COUNT + 1));
}

TEST(flashset175c, las_evoluciones_a_gen2_no_ocurren_y_cuentan_como_forma_final) {
  // Golbat, Onix, Chansey, Seadra, Scyther, Porygon: su evolucion es de Johto
  const int16_t stuck[] = { 42, 95, 113, 117, 123, 137 };
  for (int16_t d : stuck) {
    CHECK(DEX_TBL[d].evolvesTo != 0);
    CHECK(dexBoardFinal(d));
  }
  int16_t o[EVO_BRANCH_MAX];
  CHECK_EQ((int)dexBoardEvoOptions(133, o), 3);  // Eevee: Vaporeon, Jolteon, Flareon
  CHECK_EQ(o[0], (int16_t)134);
  CHECK_EQ(o[2], (int16_t)136);
  CHECK_EQ((int)dexBoardEvoOptions(44, o), 1);  // Gloom: solo Vileplume
  CHECK_EQ(o[0], (int16_t)45);
  CHECK(!dexBoardHasBranches(44));
  CHECK(!dexBoardHasBranches(61));  // Poliwhirl
  CHECK(!dexBoardHasBranches(79));  // Slowpoke
  CHECK(!dexBoardCanEvolveTo(133, 196));  // Espeon
  CHECK(dexBoardCanEvolveTo(133, 135));
  // las lineas que siguen igual
  CHECK(!dexBoardFinal(25));  // Pikachu -> Raichu
  CHECK(!dexBoardFinal(41));  // Zubat -> Golbat
}

TEST(flashset175c, las_lineas_con_bebe_de_johto_empiezan_en_kanto) {
  CHECK_EQ(dexBoardBase(25), (int16_t)25);
  CHECK_EQ(dexBoardBase(26), (int16_t)25);
  CHECK_EQ(dexBoardBase(36), (int16_t)35);
  CHECK_EQ(dexBoardBase(40), (int16_t)39);
  CHECK_EQ(dexBoardBase(106), (int16_t)106);
  CHECK_EQ(dexBoardBase(125), (int16_t)125);
  CHECK_EQ(dexBoardBase(169), (int16_t)41);  // un Crobat (save de otra placa): huevo de Zubat
  CHECK_EQ(dexBoardBase(6), (int16_t)4);     // las de siempre, igual
  CHECK_EQ((int)dexBoardRarity(25), (int)R_COMUN);   // la de Pichu
  CHECK_EQ((int)dexBoardRarity(26), (int)R_EVO);
  CHECK_EQ((int)dexBoardRarity(107), (int)R_RARO);   // la de Tyrogue
  CHECK_EQ((int)dexBoardRarity(124), (int)R_RARO);   // la de Smoochum
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    CHECK(inSet(dexBoardBase(d)) || !inSet(d));
  }
}

TEST(flashset175c, los_huevos_solo_dan_especies_de_la_flash) {
  Pet p;
  fsBorn(p);
  randomSeed(7);
  bool sawPika = false;
  for (int i = 0; i < 20000; i++) {
    int16_t d = p.pickEggSpecies();
    CHECK(inSet(d));
    sawPika |= d == 25;
  }
  CHECK(sawPika);  // con Pichu fuera, Pikachu sale de huevo
  memset(p.dexReg, 0xFF, sizeof(p.dexReg));  // Pokedex llena: cualquiera del tier
  for (int i = 0; i < 20000; i++) CHECK(inSet(p.pickEggSpecies()));
  // y la primera partida (iniciales clasicos)
  memset(p.dexReg, 0, sizeof(p.dexReg));
  for (int i = 0; i < 200; i++) CHECK(inSet(p.pickEggSpecies()));
  // los huevos de viaje, por destino
  for (uint8_t dest = 1; dest <= YARD_MAPS; dest++)
    for (int i = 0; i < 300; i++) CHECK(inSet(p.pickTravelEggSpecies(dest)));
}

TEST(flashset175c, los_salvajes_y_sus_huevos_de_captura_son_de_la_flash) {
  for (uint8_t map = 0; map <= YARD_MAPS; map++) {
    uint32_t rng = 1234 + map;
    for (int i = 0; i < 4000; i++) {
      // con todos los grupos especiales abiertos y las medallas de las 8 fases y los 8 expertos
      EncWild w = encRollWild(map, 0xFF, rng, 0xFF, UNLK_ALL);
      CHECK(inSet(w.dex));
      CHECK(inSet(dexBoardBase(w.dex)));
    }
  }
  for (uint8_t sp = ENC_SP_FOSSIL; sp <= ENC_SP_LEGEND; sp++) {
    uint32_t rng = 77 + sp;
    for (int i = 0; i < 500; i++) {
      int16_t d = encPickSpecial(sp, UNLK_ALL, nullptr, rng);
      if (d > 0) CHECK(inSet(d));
    }
  }
  for (int i = 0; i < 2000; i++) {
    uint32_t rng = 99 + i;
    CHECK(inSet(evolveForLevel(133, 100, rng)));  // Eevee
    CHECK_EQ(evolveForLevel(41, 100, rng), (int16_t)42);  // Zubat se queda en Golbat
    CHECK_EQ(evolveForLevel(172, 100, rng), (int16_t)26);  // (Pichu no sale, pero su linea sigue en Kanto)
  }
}

TEST(flashset175c, las_fases_solo_sacan_especies_de_la_flash) {
  for (uint8_t s = 0; s < STAGE_ALL; s++) {
    CHECK(inSet(stageBossDex(s)));
    uint32_t rng = 555 + s;
    for (int i = 0; i < 300; i++) {
      StageFoe f[STAGE_FOES_MAX];
      uint8_t n = stageRollFoes(s, rng, f);
      for (uint8_t k = 0; k < n; k++) CHECK(inSet(f[k].dex));
    }
  }
  CHECK_EQ(stageBossDex(9), (int16_t)59);    // Tormenta: Blaziken -> Arcanine
  CHECK_EQ(stageBossDex(15), (int16_t)149);  // Ciudadela: Salamence -> Dragonite
  CHECK_EQ(stageBossDex(0), stageDef(0).bossDex);  // los de Kanto, los suyos
  // promesa de diseno: cada experto tiene al menos tantas especies de Kanto como esbirros (3), sin repetir
  for (uint8_t s = STAGE_COUNT; s < STAGE_ALL; s++) {
    int16_t pool[STAGE_POOL_MAX];
    CHECK(stageBoardPool(s, pool) >= HARD_FOES - 1);
  }
  int16_t pool[STAGE_POOL_MAX];
  CHECK_EQ((int)stageBoardPool(14, pool), 7);  // Sombra: Gengar + los 6 de recambio
  CHECK_EQ(boardSpeciesCount(), 151u);
}

TEST(flashset175c, solo_los_iniciales_de_kanto) {
  uint8_t g[GAL_GENS];
  CHECK_EQ((int)starterGensOnBoard(g), 1);
  CHECK_EQ((int)g[0], 0);
  CHECK_EQ((int)starterGenStep(0, true), 0);
  CHECK_EQ((int)starterGenStep(1, true), 0);  // una guardada de Johto vuelve a Kanto
}

TEST(flashset175c, golbat_no_evoluciona_y_puede_despedirse) {
  Pet p;
  fsBorn(p);
  p.speciesId = 42;  // Golbat
  p.setLevel(60);
  p.fullness = p.joy = p.energy = 90;
  CHECK(!p.canEvolveNow());
  p.evolve(169);  // ni pidiendo Crobat a mano
  CHECK_EQ(p.speciesId, (int16_t)42);
  p.ageMinutes = FAREWELL_AGE_MIN;
  CHECK(p.canFarewellNow());  // es su forma final en esta placa
  // Eevee: la rama elegida sale de las tres de Kanto
  p.speciesId = 133;
  p.setLevel(60);
  CHECK(p.canEvolveNow());
  p.evolve(197);  // Umbreon: no
  CHECK_EQ(p.speciesId, (int16_t)133);
  randomSeed(3);
  p.evolve();
  CHECK(p.speciesId >= 134 && p.speciesId <= 136);
}

TEST(flashset175c, runtime_flashset_bin_sobrescribe_y_valida) {
  CHECK(!flashSetIsRuntime());
  CHECK_EQ(boardSpeciesCount(), (unsigned)FLASH_SET_COUNT);

  // Construye un flashset.bin valido con mezcla Gen 1 + Gen 2 + Gen 3:
  // Chikorita(152), Mudkip(258), Eevee(133), Umbreon(197), Torchic(255)
  const int16_t picked[] = {133, 152, 197, 255, 258};
  uint8_t buf[FLASH_SET_BIN_SIZE] = {};
  memcpy(buf, "TPFS", 4);
  buf[4] = FLASH_SET_DEX_COUNT & 0xFF;
  buf[5] = (FLASH_SET_DEX_COUNT >> 8) & 0xFF;
  buf[6] = 5;
  buf[7] = 0;
  for (int16_t d : picked) buf[FLASH_SET_BIN_HDR + ((d - 1) >> 3)] |= (uint8_t)(1u << ((d - 1) & 7));

  CHECK(flashSetLoadBytes(buf, sizeof(buf)));
  CHECK(flashSetIsRuntime());
  CHECK_EQ(boardSpeciesCount(), 5u);
  CHECK(speciesOnBoard(152));
  CHECK(speciesOnBoard(258));
  CHECK(speciesOnBoard(197));
  CHECK(!speciesOnBoard(1));     // Bulbasaur ya no esta
  CHECK(!speciesHasArt(1));
  CHECK(speciesHasArt(258));
  // Eevee ahora solo puede evolucionar a Umbreon (197)
  int16_t evos[EVO_BRANCH_MAX];
  CHECK_EQ((int)dexBoardEvoOptions(133, evos), 1);
  CHECK_EQ(evos[0], (int16_t)197);

  // Ficheros corruptos se rechazan sin tocar el conjunto activo
  uint8_t bad[FLASH_SET_BIN_SIZE];
  memcpy(bad, buf, sizeof(bad));
  bad[0] = 'X';
  CHECK(!flashSetLoadBytes(bad, sizeof(bad)));
  CHECK_EQ(boardSpeciesCount(), 5u);

  memcpy(bad, buf, sizeof(bad));
  bad[6] = 4;  // cuenta no coincide con popcount
  CHECK(!flashSetLoadBytes(bad, sizeof(bad)));
  CHECK_EQ(boardSpeciesCount(), 5u);

  memcpy(bad, buf, sizeof(bad));
  bad[4] = 151; bad[5] = 0;  // dexCount distinto
  CHECK(!flashSetLoadBytes(bad, sizeof(bad)));

  uint8_t empty[FLASH_SET_BIN_SIZE] = {};
  memcpy(empty, "TPFS", 4);
  empty[4] = FLASH_SET_DEX_COUNT & 0xFF;
  empty[5] = (FLASH_SET_DEX_COUNT >> 8) & 0xFF;
  CHECK(!flashSetLoadBytes(empty, sizeof(empty)));  // 0 especies prohibido
  CHECK(!flashSetLoadBytes(buf, sizeof(buf) - 1));  // truncado

  // Reset devuelve el conjunto compilado
  flashSetReset();
  CHECK(!flashSetIsRuntime());
  CHECK_EQ(boardSpeciesCount(), (unsigned)FLASH_SET_COUNT);
  CHECK(speciesOnBoard(1));
  CHECK(!speciesOnBoard(258));
}

#endif
