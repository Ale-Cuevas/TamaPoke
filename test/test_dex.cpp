// Integridad de la tabla de la Pokedex (dex.h, generada por tools/gen_dex.py).
#include "framework.h"
#include "shim/Arduino.h"
#include "../dex.h"
#include "../i18n.h"
#include "../pet.h"
#include "../dexpage.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <set>

static const int N = DEX_COUNT;

TEST(dex, la_tabla_tiene_DEX_COUNT_mas_1_entradas) {
  CHECK_EQ((int)(sizeof(DEX_TBL) / sizeof(DEX_TBL[0])), N + 1);
  CHECK_EQ((int)(sizeof(DEX_NAME_FR) / sizeof(DEX_NAME_FR[0])), N + 1);
  CHECK_EQ((int)(sizeof(DEX_NAME_DE) / sizeof(DEX_NAME_DE[0])), N + 1);
}

TEST(dex, todos_los_nombres_son_ascii_en_mayusculas) {
  for (int d = 1; d <= N; d++) {
    const char *n = DEX_TBL[d].name;
    CHECK_MSG(n != NULL && n[0] != 0, "entrada sin nombre");
    if (!n || !n[0]) continue;
    for (const char *c = n; *c; c++) {
      // la fuente GFX del firmware es ASCII y sin minusculas
      CHECK_MSG((unsigned char)*c < 128, std::string("caracter no ASCII en ") + n);
      CHECK_MSG(!islower((unsigned char)*c), std::string("minuscula en ") + n);
    }
  }
}

TEST(dex, los_nombres_traducidos_tambien_son_ascii) {
  const char *const *tables[2] = { DEX_NAME_FR, DEX_NAME_DE };
  for (int t = 0; t < 2; t++) {
    for (int d = 1; d <= N; d++) {
      const char *n = tables[t][d];
      if (!n) continue;  // sin nombre propio: cae al de DEX_TBL
      CHECK_MSG(n[0] != 0, "nombre traducido vacio");
      for (const char *c = n; *c; c++) {
        CHECK_MSG((unsigned char)*c < 128, std::string("caracter no ASCII en ") + n);
        CHECK_MSG(!islower((unsigned char)*c), std::string("minuscula en ") + n);
      }
    }
  }
}

// la cabecera de la ficha es char[26] con "%s%s Lv.%u": ningun nombre en ningun
// idioma puede desbordarla (el nombre se cortaria en pantalla)
TEST(dex, ningun_nombre_desborda_la_cabecera) {
  char head[26];
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int d = 1; d <= N; d++) {
      int need = snprintf(head, sizeof(head), T(S_NAME_FMT), "*", dexName(d), 255);
      CHECK_MSG(need >= 0 && need < (int)sizeof(head),
                std::string("cabecera cortada: ") + dexName(d));
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(dex, las_evoluciones_apuntan_a_entradas_validas) {
  for (int d = 1; d <= N; d++) {
    int to = DEX_TBL[d].evolvesTo;
    CHECK_MSG(to <= N, std::string("evolvesTo fuera de rango en ") + DEX_TBL[d].name);
    CHECK_MSG(to != d, std::string("se evoluciona a si mismo: ") + DEX_TBL[d].name);
  }
}

TEST(dex, evolucionar_y_nivel_van_de_la_mano) {
  for (int d = 1; d <= N; d++) {
    bool evolves = DEX_TBL[d].evolvesTo != 0;
    bool hasLevel = DEX_TBL[d].evolveLevel > 0;
    CHECK_MSG(evolves == hasLevel,
              std::string("evolvesTo y evolveLevel no cuadran en ") + DEX_TBL[d].name);
  }
}

TEST(dex, ninguna_cadena_evolutiva_hace_bucle) {
  for (int d = 1; d <= N; d++) {
    std::set<int> seen;
    int cur = d;
    int guard = 0;
    while (cur >= 1 && cur <= N && DEX_TBL[cur].evolvesTo != 0 && guard++ < N) {
      CHECK_MSG(seen.insert(cur).second, std::string("bucle evolutivo en ") + DEX_TBL[d].name);
      if (!seen.count(cur)) break;
      cur = DEX_TBL[cur].evolvesTo;
    }
    CHECK_MSG(guard < 6, std::string("cadena demasiado larga desde ") + DEX_TBL[d].name);
  }
}

TEST(dex, los_niveles_de_evolucion_suben_a_lo_largo_de_la_cadena) {
  for (int d = 1; d <= N; d++) {
    int cur = d, prev = 0, guard = 0;
    while (DEX_TBL[cur].evolvesTo != 0 && guard++ < 6) {
      CHECK_MSG(DEX_TBL[cur].evolveLevel > prev,
                std::string("nivel de evolucion no creciente en ") + DEX_TBL[cur].name);
      prev = DEX_TBL[cur].evolveLevel;
      cur = DEX_TBL[cur].evolvesTo;
    }
  }
}

// una especie que solo sale por evolucion tiene que ser alcanzable desde algun
// huevo, o seria imposible de registrar en la pokedex
TEST(dex, toda_especie_es_alcanzable) {
  bool reach[DEX_COUNT + 1] = { false };
  for (int d = 1; d <= N; d++) {
    if (DEX_TBL[d].rarity == R_EVO) continue;  // no sale de huevo
    int16_t q[16];
    uint8_t head = 0, tail = 0;
    q[tail++] = (int16_t)d;
    while (head < tail) {
      int16_t cur = q[head++];
      if (cur < 1 || cur > N || reach[cur]) continue;
      reach[cur] = true;
      int16_t opts[EVO_BRANCH_MAX];
      uint8_t n = dexEvoOptions(cur, opts);
      for (uint8_t i = 0; i < n && tail < 16; i++) q[tail++] = opts[i];
      if (cur == DEX_NINCADA && tail < 16) q[tail++] = DEX_SHEDINJA;
    }
  }
  for (int d = 1; d <= N; d++)
    CHECK_MSG(reach[d], std::string("inalcanzable: ") + DEX_TBL[d].name);
}

// v1.35 (growth.h): con la curva de niveles 3 dias de crecimiento eran el nivel 46, no el 72; con
// la curva v2 (2 h, tras la v1.49) son el 58. La despedida ya espera a la forma final
// (canFarewellNow pide evolvesTo == 0), asi que una linea lenta solo se despide mas tarde. Lo que
// se exige: toda linea llega a su forma final en 4 dias de crecimiento sin pasear (nivel 71; la
// mas lenta, Dratini, termina en el 55).
TEST(dex, toda_linea_se_completa_en_4_dias_de_crecimiento) {
  const uint32_t maxLevel = levelFor(4UL * 24 * 60);
  CHECK_EQ(maxLevel, (uint32_t)71);
  CHECK_EQ((uint32_t)levelFor(FAREWELL_AGE_MIN), (uint32_t)58);  // referencia: el nivel a los 3 dias
  for (int d = 1; d <= N; d++) {
    if (DEX_TBL[d].rarity == R_EVO) continue;
    int cur = d, guard = 0;
    uint32_t need = 0;
    while (DEX_TBL[cur].evolvesTo != 0 && guard++ < 6) {
      if (DEX_TBL[cur].evolveLevel > need) need = DEX_TBL[cur].evolveLevel;
      cur = DEX_TBL[cur].evolvesTo;
    }
    CHECK_MSG(need <= maxLevel,
              std::string("la linea de ") + DEX_TBL[d].name + " no llega a forma final a tiempo");
  }
}

TEST(dex, las_stats_base_son_plausibles) {
  for (int d = 1; d <= N; d++) {
    const DexEntry &e = DEX_TBL[d];
    CHECK_MSG(e.bHp > 0 && e.bAtk > 0 && e.bDef > 0 && e.bSpe > 0,
              std::string("stat base a cero en ") + e.name);
    CHECK_MSG(e.biome <= 8, std::string("bioma desconocido en ") + e.name);
    CHECK_MSG(e.rarity <= R_ENCUENTRO, std::string("rareza desconocida en ") + e.name);
  }
}

// tipos y forma base (combate, v1.24): los genera tools/gen_dex.py
TEST(dex, cada_especie_tiene_uno_o_dos_tipos_validos) {
  int duales = 0;
  for (int d = 1; d <= N; d++) {
    const DexEntry &e = DEX_TBL[d];
    CHECK_MSG(e.type1 < TY_COUNT, std::string("tipo principal desconocido en ") + e.name);
    CHECK_MSG(e.type2 == TY_NONE || e.type2 < TY_COUNT, std::string("segundo tipo desconocido en ") + e.name);
    CHECK_MSG(e.type2 != e.type1, std::string("el mismo tipo dos veces en ") + e.name);
    CHECK_MSG(e.type1 != TY_VOLADOR, std::string("volador como tipo principal en ") + e.name);
    if (e.type2 != TY_NONE && d <= 151) duales++;
  }
  CHECK_RANGE(duales, 55, 75);  // los de gen 1 (v4.0: tipos actuales, +5 con el acero y el hada)
  CHECK_EQ((int)DEX_TBL[6].type2, (int)TY_VOLADOR);    // Charizard
  CHECK_EQ((int)DEX_TBL[94].type1, (int)TY_FANTASMA);  // Gengar
  CHECK_EQ((int)DEX_TBL[94].type2, (int)TY_VENENO);
  CHECK_EQ((int)DEX_TBL[25].type2, (int)TY_NONE);      // Pikachu
  // v4.0: tipos actuales (gen 6+)
  CHECK_EQ((int)DEX_TBL[35].type1, (int)TY_HADA);      // Clefairy: hada puro
  CHECK_EQ((int)DEX_TBL[35].type2, (int)TY_NONE);
  CHECK_EQ((int)DEX_TBL[81].type2, (int)TY_ACERO);     // Magnemite
  CHECK_EQ((int)DEX_TBL[197].type1, (int)TY_SINIESTRO);  // Umbreon
}

// v4.0: los enlaces entre generaciones (Golbat -> Crobat, los bebes) y ninguna evolucion fuera de la tabla
TEST(dex, las_evoluciones_entre_generaciones) {
  for (int d = 1; d <= N; d++)
    CHECK_MSG(DEX_TBL[d].evolvesTo <= DEX_COUNT, std::string("evolvesTo fuera de la tabla en ") + DEX_TBL[d].name);
  CHECK_EQ((int)DEX_TBL[42].evolvesTo, 169);   // Golbat -> Crobat
  CHECK_EQ((int)DEX_TBL[95].evolvesTo, 208);   // Onix -> Steelix
  CHECK_EQ((int)DEX_TBL[172].evolvesTo, 25);   // Pichu -> Pikachu
  CHECK_EQ((int)DEX_TBL[26].base, 172);        // Raichu: su linea empieza en Pichu
  CHECK_EQ((int)DEX_TBL[169].base, 41);        // Crobat -> Zubat
  CHECK_EQ((int)DEX_TBL[82].evolvesTo, 0);     // Magneton: Magnezone es de gen 4
  CHECK_EQ((int)DEX_TBL[79].evolvesTo, 80);    // Slowpoke -> Slowbro (Slowking es una base suelta)
  CHECK_EQ((int)DEX_TBL[176].evolvesTo, 0);    // Togetic: Togekiss es de gen 4
}

TEST(dex, la_forma_base_es_la_primera_de_la_linea) {
  for (int d = 1; d <= N; d++) {
    int b = DEX_TBL[d].base;
    CHECK_RANGE(b, 1, N);
    CHECK_MSG(DEX_TBL[b].rarity != R_EVO, std::string("la base de ") + DEX_TBL[d].name + " no sale de huevo");
    CHECK_EQ((int)DEX_TBL[b].base, b);
    // seguir las evoluciones desde la base llega a la especie (cualquier rama o Shedinja)
    bool llega = false;
    int16_t q[16];
    uint8_t head = 0, tail = 0;
    q[tail++] = (int16_t)b;
    while (head < tail) {
      int16_t cur = q[head++];
      if (cur == d) { llega = true; break; }
      int16_t opts[EVO_BRANCH_MAX];
      uint8_t n = dexEvoOptions(cur, opts);
      for (uint8_t i = 0; i < n && tail < 16; i++) q[tail++] = opts[i];
      if (cur == DEX_NINCADA && tail < 16) q[tail++] = DEX_SHEDINJA;
    }
    CHECK_MSG(llega, std::string(DEX_TBL[d].name) + " no esta en la linea de su base");
  }
  CHECK_EQ((int)DEX_TBL[136].base, DEX_EEVEE);  // Flareon, sin predecesor en la tabla
  CHECK_EQ((int)DEX_TBL[197].base, DEX_EEVEE);  // Umbreon (v4.0)
  CHECK_EQ((int)DEX_TBL[182].base, 43);         // Bellossom -> Oddish
  CHECK_EQ((int)DEX_TBL[186].base, 60);         // Politoed -> Poliwag
  CHECK_EQ((int)DEX_TBL[199].base, 79);         // Slowking -> Slowpoke
  CHECK_EQ((int)DEX_TBL[107].base, 236);        // Hitmonchan -> Tyrogue
  CHECK_EQ((int)DEX_TBL[237].base, 236);        // Hitmontop -> Tyrogue
  CHECK_EQ((int)DEX_TBL[269].base, 265);        // Dustox -> Cascoon -> Wurmple
  CHECK_EQ((int)DEX_TBL[292].base, DEX_NINCADA); // Shedinja -> Nincada
  CHECK_EQ((int)DEX_TBL[368].base, 366);        // Gorebyss -> Clamperl
}

TEST(dex, la_rama_de_eevee_cuadra_con_el_codigo) {
  CHECK_EQ((int)DEX_TBL[DEX_EEVEE].rarity, (int)R_COMUN);
  CHECK_EQ((int)DEX_TBL[DEX_EEVEE].evolvesTo, (int)EEVEE_EVOS[0]);
  CHECK_EQ(EEVEE_EVO_COUNT, 5);  // v4.0: Vaporeon, Jolteon, Flareon, Espeon y Umbreon
  for (uint8_t i = 0; i < EEVEE_EVO_COUNT; i++) {
    int d = EEVEE_EVOS[i];
    CHECK_RANGE(d, 2, N);
    CHECK_EQ((int)DEX_TBL[d].rarity, (int)R_EVO);
    CHECK_EQ((int)DEX_TBL[d].evolvesTo, 0);
  }
}

TEST(dex, los_iniciales_clasicos_son_validos) {
  CHECK_EQ((int)(sizeof(CLASSIC_DEX) / sizeof(CLASSIC_DEX[0])), NUM_CLASSIC_DEX);
  for (int i = 0; i < NUM_CLASSIC_DEX; i++) {
    int16_t d = CLASSIC_DEX[i];
    CHECK_RANGE(d, (int16_t)1, (int16_t)DEX_COUNT);
    // promesa de diseno: Pikachu sigue en el primer huevo aunque desde v4.0 nazca de Pichu
    if (d == 25) continue;
    CHECK_MSG(DEX_TBL[d].rarity != R_EVO, "un inicial no puede ser una forma evolucionada");
  }
}

TEST(dex, hay_al_menos_una_especie_de_cada_rareza) {
  int count[R_ENCUENTRO + 1] = { 0 };
  for (int d = 1; d <= N; d++) count[DEX_TBL[d].rarity]++;
  // v4.19: todos los legendarios pasaron a R_ENCUENTRO (desbloqueables), asi que R_LEGENDARIO queda a 0
  CHECK_EQ(count[R_LEGENDARIO], 0);
  for (int r = 0; r <= R_ENCUENTRO; r++) {
    if (r == R_LEGENDARIO) continue;
    CHECK_MSG(count[r] > 0, "hay una rareza sin especies: el sorteo del huevo se quedaria sin candidatos");
  }
}

// pickEggSpecies recorre 1..DEX_COUNT y mete los candidatos de un tier en un array de DEX_COUNT (v4.0: antes
// eran 80 y solo 1-151): ningun tier se recorta
TEST(dex, ningun_tier_se_recorta_en_el_sorteo) {
  for (int r = R_COMUN; r <= R_LEGENDARIO; r++) {
    int n = 0;
    for (int d = 1; d <= DEX_COUNT; d++)
      if (DEX_TBL[d].rarity == r) n++;
    CHECK(n <= DEX_COUNT);
  }
  // hay comunes de las tres regiones (mas de 80: el array de antes los habria cortado)
  int comunes = 0, despues = 0;
  for (int d = 1; d <= DEX_COUNT; d++)
    if (DEX_TBL[d].rarity == R_COMUN) {
      comunes++;
      if (d > 300) despues++;
    }
  CHECK(comunes > 80);
  CHECK(despues > 0);
}

// v4.0: los iniciales de gen 2/3 son comunes, como los de gen 1 (decision de diseno)
TEST(dex, los_iniciales_de_todas_las_regiones_son_comunes) {
  for (int16_t d : { 1, 4, 7, 152, 155, 158, 252, 255, 258 }) CHECK_EQ((int)DEX_TBL[d].rarity, (int)R_COMUN);
}

TEST(dex, dexName_cae_al_nombre_base_si_no_hay_traduccion) {
  gLang = LANG_ES;
  CHECK_STREQ(dexName(1), DEX_TBL[1].name);
  gLang = LANG_FR;
  for (int d = 1; d <= N; d++) {
    const char *want = DEX_NAME_FR[d] ? DEX_NAME_FR[d] : DEX_TBL[d].name;
    CHECK_STREQ(dexName(d), want);
  }
  gLang = LANG_DE;
  for (int d = 1; d <= N; d++) {
    const char *want = DEX_NAME_DE[d] ? DEX_NAME_DE[d] : DEX_TBL[d].name;
    CHECK_STREQ(dexName(d), want);
  }
  gLang = LANG_DEFAULT;
}

TEST(dex, dexName_fuera_de_rango_no_revienta) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    CHECK_STREQ(dexName(0), DEX_TBL[0].name);
    CHECK_STREQ(dexName(-1), DEX_TBL[0].name);
    CHECK_STREQ(dexName(DEX_COUNT + 1), DEX_TBL[0].name);
    CHECK_STREQ(dexName(30000), DEX_TBL[0].name);
  }
  gLang = LANG_DEFAULT;
}

// ---------------------------------------------------------------- las paginas de la galeria (v4.0, dexpage.h)
// cada especie sale en exactamente una celda, en orden; cada region empieza en su pagina
TEST(dexpage, cada_especie_tiene_una_celda_y_en_orden) {
  CHECK_EQ(galPageCount(), galGenPages(0) + galGenPages(1) + galGenPages(2));
  CHECK_EQ(galGenPages(0), 10);  // Kanto 1-151
  CHECK_EQ(galGenPages(1), 7);   // Johto 152-251
  CHECK_EQ(galGenPages(2), (DEX_COUNT - 251 + 15) / 16);
  int16_t prev = 0;
  int seen = 0;
  for (int p = 0; p < galPageCount(); p++) {
    int cells = 0;
    for (int c = 0; c < GAL_PER_PAGE; c++) {
      int16_t d = galCellDex(p, c);
      if (!d) {
        for (int c2 = c; c2 < GAL_PER_PAGE; c2++) CHECK_EQ(galCellDex(p, c2), (int16_t)0);  // vacias al final
        break;
      }
      CHECK_EQ(d, (int16_t)(prev + 1));
      CHECK_EQ(galPageOfDex(d), p);
      prev = d;
      seen++;
      cells++;
    }
    CHECK(cells > 0);  // ninguna pagina vacia
  }
  CHECK_EQ(seen, DEX_COUNT);
  CHECK_EQ(galCellDex(galPageCount(), 0), (int16_t)0);
  CHECK_EQ(galCellDex(-1, 0), (int16_t)0);
  // la region empieza arriba a la izquierda de su pagina
  CHECK_EQ(galCellDex(galGenFirstPage(1), 0), (int16_t)152);
  CHECK_EQ(galCellDex(galGenFirstPage(2), 0), (int16_t)252);
  CHECK_EQ(galCellDex(galGenFirstPage(1) - 1, 6), (int16_t)151);  // Kanto acaba con 7 celdas
  CHECK_EQ(galPageGen(galGenFirstPage(1) - 1), (uint8_t)0);
  CHECK_EQ(galPageGen(galPageCount() - 1), (uint8_t)2);
}

TEST(dexpage, el_rotulo_salta_a_la_region_siguiente) {
  CHECK_EQ(galNextGenPage(0), galGenFirstPage(1));
  CHECK_EQ(galNextGenPage(galGenFirstPage(1) - 1), galGenFirstPage(1));
  CHECK_EQ(galNextGenPage(galGenFirstPage(1) + 3), galGenFirstPage(2));
  CHECK_EQ(galNextGenPage(galPageCount() - 1), 0);  // de Hoenn, a Kanto
}

TEST(dexpage, iniciales_por_generacion_son_planta_fuego_agua_de_su_region) {
  static const uint8_t wantType[STARTER_PER_GEN] = { TY_PLANTA, TY_FUEGO, TY_AGUA };
  for (uint8_t g = 0; g < GAL_GENS; g++) {
    for (int i = 0; i < STARTER_PER_GEN; i++) {
      int16_t d = STARTER_DEX[g][i];
      CHECK(d >= 1 && d <= DEX_COUNT);
      CHECK_EQ(galPageGen(galPageOfDex(d)), g);
      CHECK_EQ(DEX_TBL[d].type1, wantType[i]);
      CHECK_EQ(DEX_TBL[d].base, d);
    }
  }
}
