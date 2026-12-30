// Tests de la logica de la mascota (pet.cpp) sobre los shims del host.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../zengame.h"
#include "../dashgame.h"
#include "../swinggame.h"
#include "../combogame.h"
#include "../guardgame.h"
#include "../dex.h"
#include "../evopick.h"
#include "../audio.h"
#include <string.h>

// ---------------------------------------------------------------- helpers
static void advance(Pet &p, uint32_t minutes) {
  for (uint32_t i = 0; i < minutes; i++) {
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

// mascota recien eclosionada de la especie pedida, con la NVS limpia
static void makePet(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.dbgClearGifts();
  p.items[IT_LURE] = 0;
  p.eggTap();
  p.eggTap();
  p.eggTap();  // 3 toques = eclosion inmediata
}

// el reloj de las pruebas: el dia 1000 a las hh:mm (hora local, como el RTC)
static uint32_t at(int hh, int mm, uint32_t day = 1000) { return day * 86400u + hh * 3600u + mm * 60u; }

static void setStats(Pet &p, uint8_t f, uint8_t j, uint8_t e) {
  p.fullness = f; p.joy = j; p.energy = e;
}

// ---------------------------------------------------------------- huevo
TEST(egg, primera_partida_pide_inicial) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.isEgg());
  CHECK(p.awaitingStarter());
  CHECK_EQ(p.eggCracks(), (uint8_t)0);
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
}

// regresion v1.3: el huevo eclosionaba solo a los 3 min mientras el jugador
// aun estaba eligiendo inicial, y se perdia la eleccion
TEST(egg, no_eclosiona_mientras_se_elige_inicial) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.awaitingStarter());
  advance(p, 600);  // 10 horas de juego
  CHECK_MSG(p.isEgg(), "el huevo NO debe eclosionar durante la eleccion");
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  p.chooseStarter(7);
  CHECK(!p.awaitingStarter());
  advance(p, 3);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)7);
}

TEST(egg, eclosiona_sola_a_los_3_minutos) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(1);
  advance(p, 2);
  CHECK(p.isEgg());
  advance(p, 1);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)1);
}

TEST(egg, tres_toques_eclosionan) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(4);
  p.eggTap();
  CHECK_EQ(p.eggCracks(), (uint8_t)1);
  CHECK(p.isEgg());
  p.eggTap();
  CHECK_EQ(p.eggCracks(), (uint8_t)2);
  CHECK(p.isEgg());
  p.eggTap();
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(egg, eclosionar_sortea_genes_y_resetea_al_individuo) {
  Pet p;
  makePet(p, 4);
  CHECK_RANGE(p.geneAtk, 90, 110);
  CHECK_RANGE(p.geneDef, 90, 110);
  CHECK_RANGE(p.geneSpe, 90, 110);
  CHECK_EQ(p.trAtk, (uint8_t)0);
  CHECK_EQ(p.trDef, (uint8_t)0);
  CHECK_EQ(p.trSpe, (uint8_t)0);
  CHECK_EQ(p.bond, (uint8_t)0);
  CHECK_EQ(p.berryKnown, false);
  CHECK_STREQ(p.nick, "");
  CHECK_MSG(p.isRegistered(4), "criar = registrar en la pokedex");
  CHECK_EQ(p.registeredCount(), (uint16_t)1);
}

TEST(egg, tocar_huevo_no_hace_nada_si_ya_eclosiono) {
  Pet p;
  makePet(p, 4);
  uint8_t cracks = p.eggCracks();
  p.eggTap();
  CHECK_EQ(p.eggCracks(), cracks);
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(egg, rareza_del_huevo_es_valida) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_RANGE(p.eggRarity(), (uint8_t)R_COMUN, (uint8_t)R_LEGENDARIO);
}

// ---------------------------------------------------------------- comida
TEST(feed, baya_normal_sube_lo_de_tuning_y_topa_en_100) {
  Pet p;
  makePet(p, 4);
  p.fullness = 50;
  p.feed();
  CHECK_EQ(p.fullness, (uint8_t)(50 + PLAIN_BERRY_FOOD));
  p.feedFood(FOOD_PLAIN);
  p.feedFood(FOOD_PLAIN);
  CHECK_EQ(p.fullness, (uint8_t)100);  // 100 en vez de 110
}

TEST(feed, baya_favorita_sube_mas_y_da_corazon) {
  Pet p;
  makePet(p, 4);
  uint8_t fav = favBerryOf(4);
  CHECK(p.lovesBerry(fav));
  CHECK(!p.lovesBerry((fav + 1) % BERRY_COLORS));
  p.fullness = 10;
  p.joy = 10;
  p.items[IT_BERRY_R + fav] = 1;
  CHECK(p.feedFood(FOOD_BERRY0 + fav));
  CHECK_EQ(p.fullness, (uint8_t)(10 + FAV_BERRY_FOOD));
  CHECK_EQ(p.joy, (uint8_t)(10 + FAV_BERRY_JOY));
  CHECK(p.berryKnown);
  CHECK(p.showHeart());
  CHECK(p.eating());
}

// v1.54: la tarta sustituye a la chuche. Es limitada, llena del todo y engorda como ella
TEST(cake, llena_alegra_y_engorda) {
  Pet p;
  makePet(p, 4);
  p.fullness = 50;
  p.joy = 50;
  CHECK_MSG(!p.eatCake(), "sin tarta en la mochila no hay tarta");
  CHECK_EQ(p.fullness, (uint8_t)50);
  p.items[IT_CAKE] = 2;
  CHECK(p.eatCake());
  CHECK_EQ(p.items[IT_CAKE], (uint8_t)1);
  CHECK_EQ(p.fullness, (uint8_t)100);
  CHECK_EQ(p.joy, (uint8_t)(50 + CAKE_JOY));
  CHECK_EQ(p.weight, (uint8_t)CAKE_WEIGHT);
  CHECK(p.eating());
  CHECK(p.sated());
  CHECK_EQ(p.satedMinutesLeft(), (uint32_t)CAKE_SATED_MIN);
}

TEST(cake, la_comida_no_baja_durante_tres_horas) {
  Pet p;
  makePet(p, 4);
  p.items[IT_CAKE] = 1;
  CHECK(p.eatCake());
  for (uint32_t m = 0; m < CAKE_SATED_MIN; m++) {
    p.joy = p.energy = 100;  // que nada mas cambie: solo mira la comida
    advance(p, 1);
    if (p.fullness != 100) break;
  }
  CHECK_EQ(p.fullness, (uint8_t)100);
  CHECK(!p.sated());
  advance(p, 1);
  CHECK_EQ(p.fullness, (uint8_t)(100 - Pet::foodDrainAt(p.ageMinutes)));  // despues, baja como siempre
}

TEST(cake, jugar_no_da_hambre_mientras_dura) {
  Pet p;
  makePet(p, 4);
  p.items[IT_CAKE] = 1;
  CHECK(p.eatCake());
  p.play();
  p.dashResult(20);
  CHECK_EQ(p.fullness, (uint8_t)100);
}

TEST(cake, apagado_cuenta_lo_que_quedaba) {
  Pet p;
  makePet(p, 4);
  p.items[IT_CAKE] = 1;
  CHECK(p.eatCake());
  advance(p, 120);  // le queda 1 h
  CHECK_EQ(p.fullness, (uint8_t)100);
  p.setClock(1000u * 86400 + 12 * 3600);  // a mediodia: de noche se dormiria solo (v1.63)
  p.syncClock(1000u * 86400 + 12 * 3600 + 240 * 60);  // 4 h apagado: 1 h lleno, 3 h bajando (suelo OFFLINE_FLOOR)
  CHECK(!p.sated());
  CHECK_EQ(p.fullness, (uint8_t)OFFLINE_FLOOR);
  Pet q;
  makePet(q, 4);
  q.items[IT_CAKE] = 1;
  CHECK(q.eatCake());
  q.setClock(1000u * 86400);
  q.syncClock(1000u * 86400 + 30 * 60);  // media hora apagado: sigue lleno
  CHECK_EQ(q.fullness, (uint8_t)100);
  CHECK(q.sated());
  CHECK_EQ(q.satedMinutesLeft(), (uint32_t)(CAKE_SATED_MIN - 30));
}

TEST(cake, sobrevive_a_un_reinicio_y_no_pasa_al_siguiente) {
  Pet p;
  makePet(p, 4);
  p.items[IT_CAKE] = 1;
  CHECK(p.eatCake());
  Pet q;
  q.begin();
  CHECK(q.sated());
  CHECK_EQ(q.satedMinutesLeft(), (uint32_t)CAKE_SATED_MIN);
  q.startFarewell();  // nace otro: la tarta era del anterior
  q.release();
  q.newEgg();
  q.eggTap();
  q.eggTap();
  q.eggTap();
  CHECK(!q.sated());
}

TEST(cake, una_mochila_de_siete_carga_sin_tartas) {
  Pet p;
  makePet(p, 4);
  {
    Preferences raw;  // como la dejaba la v1.53: 7 objetos, sin la tarta ni "cake"
    raw.begin("tamapoke", false);
    uint8_t seven[7] = { 2, 1, 0, 3, 1, 4, 2 };
    raw.putBytes("bpack", seven, sizeof(seven));
    raw.remove("cake");
    raw.end();
  }
  Pet q;
  q.begin();
  CHECK_EQ(q.items[IT_GOLDEN], (uint8_t)2);
  CHECK_EQ(q.items[IT_RARECANDY], (uint8_t)4);
  CHECK_EQ(q.items[IT_EGG], (uint8_t)2);
  CHECK_EQ(q.items[IT_CAKE], (uint8_t)0);
  CHECK(!q.sated());
  {
    Preferences raw;  // y el tope de 9 tambien la cubre al cargar
    raw.begin("tamapoke", false);
    uint8_t eight[8] = { 2, 1, 0, 3, 1, 4, 2, ITEM_MAX + 3 };
    raw.putBytes("bpack", eight, sizeof(eight));
    raw.end();
  }
  Pet r;
  r.begin();
  CHECK_EQ(r.items[IT_CAKE], (uint8_t)ITEM_MAX);
}

TEST(cake, desde_la_mochila_es_la_misma_tarta) {
  Pet p;
  makePet(p, 4);
  p.fullness = 30;
  CHECK(!p.canUseItem(IT_CAKE));
  p.items[IT_CAKE] = 1;
  CHECK(p.canUseItem(IT_CAKE));
  CHECK(p.useItem(IT_CAKE));
  CHECK_EQ(p.items[IT_CAKE], (uint8_t)0);
  CHECK_EQ(p.fullness, (uint8_t)100);
  CHECK(p.sated());
}

TEST(feed, dormido_o_huevo_no_come) {
  Pet p;
  makePet(p, 4);
  p.fullness = 40;
  p.toggleLight();  // a dormir
  CHECK(p.sleeping);
  p.feed();
  CHECK_EQ(p.fullness, (uint8_t)40);
  p.items[IT_CAKE] = 1;
  CHECK(!p.eatCake());
  CHECK_EQ(p.items[IT_CAKE], (uint8_t)1);
  CHECK_EQ(p.fullness, (uint8_t)40);

  Pet e;
  mockNvsReset();
  e.begin();
  e.chooseStarter(4);
  e.fullness = 40;
  e.feed();
  CHECK_EQ(e.fullness, (uint8_t)40);
}

// comida perdida en los `n` minutos que siguen a la edad `from` (FOOD_DRAIN cada FOOD_DRAIN_EVERY, repartidos)
static uint32_t foodLost(uint32_t from, uint32_t n) {
  return (from + n) * FOOD_DRAIN / FOOD_DRAIN_EVERY - from * FOOD_DRAIN / FOOD_DRAIN_EVERY;
}

// promesa de diseno (v4.37), a proposito con las cifras escritas: despierto y desde lleno, la comida dura 3 h 30 y la
// energia 5 h
TEST(tick, la_comida_dura_3h30_y_la_energia_5h) {
  CHECK_EQ(foodLost(0, 209), (uint32_t)99);
  CHECK_EQ(foodLost(0, 210), (uint32_t)100);
  CHECK_EQ((uint32_t)(100 * ENE_DRAIN_EVERY / ENE_DRAIN), (uint32_t)300);
}

// ---------------------------------------------------------------- tick
// el ritmo de cada barra sale de tuning.h (FOOD_DRAIN, ENE_DRAIN y JOY_DRAIN cada *_EVERY min)
TEST(tick, despierto_cada_barra_baja_a_su_ritmo) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.poops = 0;
  mockForceRandom(99);  // random(100) < POOP_ODDS falso: sin cacas
  const uint32_t food = foodLost(p.ageMinutes, 10);
  advance(p, 10);
  mockClearForcedRandom();
  CHECK_EQ(p.fullness, (uint8_t)(100 - food));
  CHECK_EQ(p.energy, (uint8_t)(100 - (10 / ENE_DRAIN_EVERY) * ENE_DRAIN));
  CHECK_EQ(p.joy, (uint8_t)(100 - (10 / JOY_DRAIN_EVERY) * JOY_DRAIN));
  CHECK_EQ(p.ageMinutes, (uint32_t)10);
  CHECK_EQ(p.poops, (uint8_t)0);
}

// con hambre (comida por debajo de JOY_HUNGRY_BELOW) la felicidad baja ademas JOY_DRAIN_HUNGRY cada minuto
TEST(tick, con_hambre_la_felicidad_baja_mas) {
  Pet p;
  makePet(p, 4);
  setStats(p, JOY_HUNGRY_BELOW - 1, 100, 100);  // con hambre desde el primer minuto
  p.poops = 0;
  mockForceRandom(99);
  advance(p, 10);
  mockClearForcedRandom();
  CHECK(p.fullness < JOY_HUNGRY_BELOW);
  CHECK_EQ(p.joy, (uint8_t)(100 - (10 / JOY_DRAIN_EVERY) * JOY_DRAIN - 10 * JOY_DRAIN_HUNGRY));
}

// apagada: los mismos toques que en vivo (cada *_EVERY min), con el suelo OFFLINE_FLOOR
TEST(tick, apagado_baja_al_mismo_ritmo_que_en_vivo) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.poops = 0;
  p.ageMinutes = 0;
  p.setClock(1000u * 86400 + 12 * 3600);
  p.syncClock(1000u * 86400 + 12 * 3600 + 10 * 60);  // 10 min apagada, a mediodia
  CHECK_EQ(p.fullness, (uint8_t)(100 - foodLost(0, 10)));
  CHECK_EQ(p.energy, (uint8_t)(100 - (10 / ENE_DRAIN_EVERY) * ENE_DRAIN));
  CHECK_EQ(p.joy, (uint8_t)(100 - (10 / JOY_DRAIN_EVERY) * JOY_DRAIN));
}

// apagada con hambre: tambien se aplica JOY_DRAIN_HUNGRY, como en vivo (mismas cuentas que el test de vivo)
TEST(tick, apagado_con_hambre_baja_la_felicidad_extra) {
  Pet p;
  makePet(p, 4);
  setStats(p, JOY_HUNGRY_BELOW - 1, 100, 100);  // con hambre desde el primer minuto
  p.poops = 0;
  p.ageMinutes = 0;
  p.setClock(1000u * 86400 + 12 * 3600);
  p.syncClock(1000u * 86400 + 12 * 3600 + 10 * 60);
  CHECK(p.fullness < JOY_HUNGRY_BELOW);
  CHECK_EQ(p.joy, (uint8_t)(100 - (10 / JOY_DRAIN_EVERY) * JOY_DRAIN - 10 * JOY_DRAIN_HUNGRY));
}

// v3.1: las cacas viejas (mas de POOP_STALE_MIN min en el suelo) quitan felicidad, solo despierto. Todo sale de
// tuning.h: POOP_STALE_MIN, POOP_JOY_EVERY y POOP_JOY_DRAIN[n]
TEST(poop, una_caca_recien_hecha_no_quita_felicidad) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  mockForceRandom(99);  // sin cacas nuevas
  p.dbgSetPoops(3);
  advance(p, POOP_STALE_MIN);  // la mas vieja tiene justo POOP_STALE_MIN: aun no es vieja
  mockClearForcedRandom();
  CHECK_EQ(p.stalePoops(), (uint8_t)0);
  CHECK_EQ(p.joy, (uint8_t)(100 - (POOP_STALE_MIN / JOY_DRAIN_EVERY) * JOY_DRAIN));
}

TEST(poop, las_viejas_quitan_felicidad_segun_la_tabla) {
  for (uint8_t n = 0; n <= POOP_MAX; n++) {
    Pet p;
    makePet(p, 4);
    setStats(p, 100, 100, 100);
    mockForceRandom(99);
    p.dbgSetPoops(n);
    p.ageMinutes += 100;  // todas con 100 min en el suelo
    CHECK_EQ(p.stalePoops(), n);
    const uint32_t span = POOP_JOY_EVERY * 4;  // 4 toques del drenaje, sea cual sea la fase
    advance(p, span);
    mockClearForcedRandom();
    CHECK_EQ(p.joy, (uint8_t)(100 - (span / JOY_DRAIN_EVERY) * JOY_DRAIN - 4 * POOP_JOY_DRAIN[n]));
  }
}

TEST(poop, tocar_una_vieja_baja_el_ritmo_y_dormido_no_quita) {
  Pet p;
  makePet(p, 4);
  p.dbgSetPoops(3);
  p.ageMinutes += 100;
  CHECK_EQ(p.stalePoops(), (uint8_t)3);
  CHECK(p.cleanPoop(1));
  CHECK_EQ(p.stalePoops(), (uint8_t)2);
  // dormido: lo mismo que sin cacas (solo cuenta el suelo del sueno). Cada una con su Pet y su reloj
  uint8_t joyAfter[2];
  for (uint8_t withPoops = 0; withPoops < 2; withPoops++) {
    Pet q;
    makePet(q, 4);
    setStats(q, 100, 100, 100);
    if (withPoops) q.dbgSetPoops(3);
    q.ageMinutes += 100;
    q.toggleLight();
    mockForceRandom(99);
    advance(q, 60);
    mockClearForcedRandom();
    joyAfter[withPoops] = q.joy;
  }
  CHECK_EQ(joyAfter[1], joyAfter[0]);
  CHECK_MSG(joyAfter[0] < 100, "dormido la felicidad baja un poco por el sueno (control)");
}

TEST(poop, las_cacas_nuevas_llevan_su_edad) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = 500;
  p.dbgAddPoop();
  CHECK_EQ(p.poopAt[0], (uint32_t)500);
  p.ageMinutes = 520;
  p.dbgAddPoop();
  CHECK_EQ(p.poopAt[1], (uint32_t)520);
  CHECK_EQ(p.stalePoops(), (uint8_t)1);  // la primera (20 min) si; la segunda no
  p.ageMinutes = 530;
  CHECK(p.cleanPoop(0));
  CHECK_EQ(p.stalePoops(), (uint8_t)1);  // la otra, con 10 min
}

TEST(tick, las_barras_nunca_bajan_de_cero) {
  Pet p;
  makePet(p, 4);
  setStats(p, 5, 3, 2);
  advance(p, 30);
  CHECK_EQ(p.fullness, (uint8_t)0);
  CHECK_EQ(p.joy, (uint8_t)0);
  CHECK_EQ(p.energy, (uint8_t)0);
}

TEST(tick, dormir_recupera_energia_con_suelos) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 10);
  p.toggleLight();
  advance(p, 20);
  CHECK_MSG(p.energy == 100, "durmiendo la energia sube 6/min hasta 100");
  CHECK_MSG(p.fullness > 80, "durmiendo el hambre baja ~4x mas lento");
  advance(p, 2000);  // dormir muchisimo: los suelos protegen
  CHECK_MSG(p.fullness >= 30, "suelo de comida durmiendo = 30");
  CHECK_MSG(p.joy >= 35, "suelo de felicidad durmiendo = 35");
  CHECK_EQ(p.careMistakes, (uint8_t)0);
}

TEST(tick, sobrepeso_se_quema_solo) {
  Pet p;
  makePet(p, 4);
  p.weight = 30;
  advance(p, 30);
  CHECK_EQ(p.weight, (uint8_t)28);  // -1 cada WEIGHT_BURN_AWAKE_MIN (15) minutos
}

TEST(tick, descuido_cuenta_una_vez_por_hora) {
  Pet p;
  makePet(p, 4);
  setStats(p, 5, 0, 0);
  p.satedUntil = 100000;  // la comida no baja: sin las cuatro a cero no hay abandono (v1.60)
  advance(p, 1);
  CHECK_EQ(p.careMistakes, (uint8_t)1);
  advance(p, 50);
  CHECK_MSG(p.careMistakes == 1, "el enfriamiento evita contar el mismo descuido cada minuto");
  advance(p, 11);
  CHECK_EQ(p.careMistakes, (uint8_t)2);
}

// regresion v1.4: el descuido restaba 3 de vinculo cada 30 min y era imposible
// recuperarlo; ahora resta 1 y nunca lo deja en 0
TEST(tick, descuido_enfria_el_vinculo_sin_arrasarlo) {
  Pet p;
  makePet(p, 4);
  p.bond = 50;
  setStats(p, 5, 0, 0);
  p.satedUntil = 100000;  // como arriba: un descuido, no el abandono (que si lo apaga, v1.60)
  advance(p, 1);
  CHECK_EQ(p.bond, (uint8_t)49);
  p.bond = 1;
  advance(p, 61);
  CHECK_MSG(p.bond == 1, "el vinculo no cae por debajo de 1");
}

TEST(tick, buen_cuidado_12h_forja_defensa) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.trDef, (uint8_t)0);
  for (int h = 0; h < 720; h++) {  // mantener todo >= 40 durante 12 h
    setStats(p, 100, 100, 100);
    advance(p, 1);
  }
  CHECK_EQ(p.trDef, (uint8_t)1);
}

// ---------------------------------------------------------------- niveles
// v1.35: el nivel sale del crecimiento (growth.h), no de la edad
TEST(level, sale_del_crecimiento_no_de_la_edad) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.level(), (uint16_t)1);
  p.growMin = 19;
  CHECK_EQ(p.level(), (uint16_t)1);
  p.growMin = 20;  // 20 min por nivel hasta el 10
  CHECK_EQ(p.level(), (uint16_t)2);
  p.ageMinutes = 24 * 60;  // la edad sola ya no sube de nivel
  CHECK_EQ(p.level(), (uint16_t)2);
  p.growMin = levelStart(25);
  CHECK_EQ(p.level(), (uint16_t)25);
}

// Arreglado en v1.8: level() era uint8_t y daba la vuelta a 0 a los ~10,6 dias
TEST(level, no_desborda_con_mascotas_longevas) {
  Pet p;
  makePet(p, 4);
  p.setLevel(LEVEL_MAX);
  uint16_t before = p.level();
  CHECK_EQ(before, (uint16_t)LEVEL_MAX);
  p.growMin = levelStart(LEVEL_MAX) + 2UL * GROW_SLOW_MIN;  // guardado antiguo por encima de 100 (ej. 102)
  CHECK_EQ(p.level(), (uint16_t)LEVEL_MAX);
  p.setLevel(256);
  CHECK_EQ(p.level(), (uint16_t)LEVEL_MAX);
  p.growMin = 0xFFFFFFF0UL;
  CHECK_EQ(p.level(), (uint16_t)LEVEL_MAX);
}

// ---------------------------------------------------------------- evolucion
TEST(evolve, requiere_nivel_y_buen_cuidado) {
  Pet p;
  makePet(p, 4);  // CHARMANDER evoluciona a nivel 16
  p.setLevel(15);  // nivel 15
  CHECK(!p.canEvolveNow());
  p.setLevel(16);  // nivel 16
  CHECK(p.canEvolveNow());
  p.fullness = 39;  // una barra por debajo de 40 lo bloquea
  CHECK(!p.canEvolveNow());
  p.fullness = 40;
  CHECK(p.canEvolveNow());
}

TEST(evolve, cada_descuido_retrasa_un_nivel) {
  Pet p;
  makePet(p, 4);
  p.setLevel(16);  // nivel 16
  p.careMistakes = 1;
  CHECK(!p.canEvolveNow());
  p.setLevel(17);  // nivel 17
  CHECK(p.canEvolveNow());
}

// Arreglado en v1.8: el cast a uint8_t de (evolveLevel + careMistakes) desbordaba
TEST(evolve, muchos_descuidos_no_adelantan_la_evolucion) {
  Pet p;
  makePet(p, 4);       // CHARMANDER: evoluciona a nivel 16
  p.careMistakes = 250;  // 250 descuidos: deberia estar lejisimos de evolucionar
  p.setLevel(10);  // nivel 10
  CHECK_MSG(!p.canEvolveNow(), "con 250 descuidos no puede evolucionar a nivel 10");
}

TEST(evolve, no_evoluciona_dormido_ni_de_huevo_ni_en_ceremonia) {
  Pet p;
  makePet(p, 4);
  p.setLevel(21);
  CHECK(p.canEvolveNow());
  p.toggleLight();
  CHECK(!p.canEvolveNow());
  p.toggleLight();
  p.startFarewell();
  CHECK(!p.canEvolveNow());

  Pet e;
  mockNvsReset();
  e.begin();
  CHECK(!e.canEvolveNow());
}

TEST(evolve, transforma_registra_y_anima) {
  Pet p;
  makePet(p, 4);
  p.setLevel(21);
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)5);
  CHECK_EQ(p.prevSpeciesId, (int16_t)4);
  CHECK(p.isRegistered(5));
  CHECK(p.evolving());
  CHECK_RANGE(p.evolveT(), 0.0f, 1.0f);
  mockAdvanceMillis(EVOLVE_ANIM_MS + 1);
  CHECK(!p.evolving());
}

// v3.2: la baya favorita sale de la forma BASE de la linea: evolucionar no la cambia ni la olvida
TEST(evolve, la_baya_favorita_descubierta_sigue_al_evolucionar) {
  Pet p;
  makePet(p, 4);  // Charmander -> Charmeleon
  uint8_t fav = favBerryOf(4);
  p.items[IT_BERRY_R + fav] = 1;
  p.feedFood(FOOD_BERRY0 + fav);
  CHECK(p.berryKnown);
  p.setLevel(21);
  setStats(p, 80, 80, 80);
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)5);
  CHECK(p.berryKnown);
  CHECK(p.lovesBerry(fav));
}

TEST(evolve, forma_final_no_evoluciona) {
  Pet p;
  makePet(p, 6);  // CHARIZARD
  p.setLevel(201);
  CHECK(!p.canEvolveNow());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)6);
}

TEST(evolve, eevee_se_ramifica_en_sus_ramas) {
  for (int seed = 1; seed <= 12; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, DEX_EEVEE);
    p.setLevel(41);
    CHECK(p.canEvolveNow());
    p.evolve();
    bool rama = false;
    for (uint8_t i = 0; i < EEVEE_EVO_COUNT; i++) rama |= p.speciesId == EEVEE_EVOS[i];
    CHECK_MSG(rama, "Eevee evoluciona a una de EEVEE_EVOS");
    CHECK(p.isRegistered(p.speciesId));  // Espeon y Umbreon (196, 197) tambien
  }
}

TEST(evolve, boton_de_evolucion_se_pospone_al_declinar) {
  Pet p;
  makePet(p, 4);
  p.setLevel(16);  // nivel 16
  CHECK(p.wantEvolveButton());
  p.declineEvolve();
  CHECK_MSG(!p.wantEvolveButton(), "'mantener forma' quita el boton");
  CHECK_MSG(p.canEvolveNow(), "pero la evolucion sigue disponible");
  p.setLevel(17);  // sube de nivel: se re-ofrece
  CHECK(p.wantEvolveButton());
}

// ---------------------------------------------------------------- stats
TEST(stats, formula_base_por_genes_mas_nivel_y_entreno) {
  Pet p;
  makePet(p, 4);  // CHARMANDER: atk 52, def 43, spe 65
  p.geneAtk = p.geneDef = p.geneSpe = 100;
  p.trAtk = p.trDef = p.trSpe = 0;
  p.setLevel(1);   // nivel 1
  CHECK_EQ(p.atkStat(), (uint16_t)(52 + 1));
  CHECK_EQ(p.defStat(), (uint16_t)(43 + 1));
  CHECK_EQ(p.speStat(), (uint16_t)(65 + 1));
  p.setLevel(10);  // nivel 10
  p.trAtk = 20;
  CHECK_EQ(p.atkStat(), (uint16_t)(52 + 10 + 20));
  p.geneAtk = 110;
  CHECK_EQ(p.atkStat(), (uint16_t)(52 * 110 / 100 + 10 + 20));
}

TEST(stats, el_huevo_no_tiene_stats) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_EQ(p.atkStat(), (uint16_t)0);
  CHECK_EQ(p.defStat(), (uint16_t)0);
  CHECK_EQ(p.speStat(), (uint16_t)0);
}

TEST(train, saco_que_se_balancea_da_fue_por_puntos_con_tope) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.trainStrength(Pet::STR_SWING, 0), (uint8_t)0);
  CHECK_EQ(p.trainStrength(Pet::STR_SWING, 10 * SWING_PTS_PER_ATK), (uint8_t)10);
  CHECK_EQ(p.trAtk, (uint8_t)10);
  CHECK_MSG(p.trainStrength(Pet::STR_SWING, 1000) == STR_GAIN_MAX, "tope por sesion");
  CHECK_EQ(p.swingHi, (uint16_t)1000);
  CHECK_EQ(p.comboHi, (uint16_t)0);  // cada juego, su record
  CHECK_EQ(p.strHi, (uint16_t)0);    // el del saco de antes ya no cambia
}

TEST(train, sesion_de_fuerza_en_blanco_no_da_alegria_ni_vinculo) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  uint8_t bond = p.bond, ene = p.energy;
  for (uint8_t g : { (uint8_t)Pet::STR_SWING, (uint8_t)Pet::STR_COMBO }) {
    p.trainStrength(g, 0);
    CHECK_EQ(p.joy, (uint8_t)50);
    CHECK_EQ(p.bond, bond);
    CHECK_MSG(p.energy < ene, "con puntuacion 0 sigue costando energia");
    ene = p.energy;
  }
  p.trainStrength(Pet::STR_SWING, 1);  // con algo de puntos, si
  CHECK_EQ(p.joy, (uint8_t)(50 + STR_JOY));
}

TEST(train, combos_dan_fue_por_golpes_con_tope) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.trainStrength(Pet::STR_COMBO, 7 * COMBO_PER_ATK), (uint8_t)7);
  CHECK_EQ(p.trAtk, (uint8_t)7);
  CHECK_MSG(p.trainStrength(Pet::STR_COMBO, 500) == STR_GAIN_MAX, "tope por sesion");
  CHECK_EQ(p.comboHi, (uint16_t)500);
  CHECK_EQ(p.swingHi, (uint16_t)0);
  p.trainStrength(Pet::STR_COMBO, 3);  // un peor resultado no baja el record
  CHECK_EQ(p.comboHi, (uint16_t)500);
}

// Arreglado al portar la bateria: trainStrength() devolvia la subida teorica
TEST(train, el_saco_anuncia_lo_que_de_verdad_sube) {
  Pet p;
  makePet(p, 4);
  p.trAtk = 95;
  uint8_t before = p.trAtk;
  uint8_t gain = p.trainStrength(Pet::STR_SWING, 18 * SWING_PTS_PER_ATK);  // 18, pero solo caben 5
  CHECK_EQ(gain, (uint8_t)(p.trAtk - before));
  CHECK_EQ(gain, (uint8_t)5);
}

TEST(train, entrenamiento_topa_en_100) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 20; i++) p.trainStrength(i % 2 ? Pet::STR_COMBO : Pet::STR_SWING, 200);
  CHECK_EQ(p.trAtk, (uint8_t)100);
}

TEST(train, el_saco_cansa_y_quema_peso) {
  Pet p;
  makePet(p, 4);
  p.weight = 40;
  p.energy = 80;
  p.fullness = 80;
  p.trainStrength(Pet::STR_SWING, 75);
  CHECK_EQ(p.energy, (uint8_t)(80 - STR_ENE_COST));
  CHECK_EQ(p.fullness, (uint8_t)(80 - GAME_FOOD_COST));
  CHECK_EQ(p.weight, (uint8_t)(40 - 75 / SWING_WEIGHT_DIV));
  p.trainStrength(Pet::STR_COMBO, 24);
  CHECK_EQ(p.weight, (uint8_t)(40 - 75 / SWING_WEIGHT_DIV - 24 / COMBO_WEIGHT_DIV));
  p.energy = 3;  // el suelo protege de dejarlo a cero
  p.trainStrength(Pet::STR_SWING, 30);
  CHECK_EQ(p.energy, (uint8_t)3);
}

TEST(train, los_records_de_fuerza_sobreviven_a_un_reinicio) {
  mockNvsReset();
  Pet p;
  makePet(p, 4);
  p.trainStrength(Pet::STR_SWING, 77);
  p.trainStrength(Pet::STR_COMBO, 21);
  p.flushSave();
  Pet q;
  q.begin();
  CHECK_EQ(q.swingHi, (uint16_t)77);
  CHECK_EQ(q.comboHi, (uint16_t)21);
}

TEST(train, cascada_da_def_quita_las_cacas_y_guarda_record) {
  Pet p;
  makePet(p, 4);
  p.trDef = 10;
  p.dbgSetPoops(2);
  p.energy = 80;
  p.fullness = 80;
  p.weight = 40;
  CHECK_EQ(p.zenResult(150), (uint8_t)(150 / ZEN_TENTHS_PER_DEF));  // 15 s en la franja quieta (v4.11: 1 cada 3 s)
  CHECK_EQ(p.trDef, (uint8_t)(10 + 150 / ZEN_TENTHS_PER_DEF));
  CHECK_EQ(p.poops, (uint8_t)0);  // v3.1: la sesion entera lava (sin cacas)
  CHECK_EQ(p.poopSlots(), (uint8_t)0);
  CHECK_EQ(p.energy, (uint8_t)(80 - ZEN_ENE_COST));
  CHECK_EQ(p.fullness, (uint8_t)(80 - ZEN_FOOD_COST));
  CHECK_EQ(p.weight, (uint8_t)40);  // sentado no quema peso
  CHECK_EQ(p.zenHi, (uint16_t)150);
  CHECK_MSG(p.zenResult(300) == zenTotalGain(300, 0), "30 s quietos perfectos");
  CHECK_EQ(p.zenHi, (uint16_t)300);
  p.zenResult(100);
  CHECK_EQ(p.zenHi, (uint16_t)300);  // un peor resultado no baja el record
}

TEST(train, la_cascada_suma_la_bonificacion_de_la_franja_en_movimiento) {
  Pet p;
  makePet(p, 4);
  p.trDef = 10;
  CHECK_EQ(p.zenResult(450, 150), (uint8_t)DEF_GAIN_MAX);  // v4.11: la sesion entera en la franja, una cifra con tope 18
  CHECK_EQ(p.trDef, (uint8_t)(10 + DEF_GAIN_MAX));
  CHECK_EQ(p.zenHi, (uint16_t)450);
}

TEST(train, la_cascada_anuncia_lo_que_de_verdad_sube_y_topa) {
  Pet p;
  makePet(p, 4);
  p.trDef = 97;
  CHECK_EQ(p.zenResult(300), (uint8_t)3);
  CHECK_EQ(p.trDef, (uint8_t)100);
  CHECK_EQ(p.zenResult(300), (uint8_t)0);
}

TEST(train, la_cascada_no_vale_con_huevo) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.isEgg());
  CHECK_EQ(p.zenResult(300), (uint8_t)0);
  CHECK_EQ(p.zenHi, (uint16_t)0);
}

TEST(train, el_record_de_la_cascada_sobrevive_a_un_reinicio) {
  mockNvsReset();
  Pet p;
  makePet(p, 4);
  p.zenResult(123);
  p.flushSave();
  Pet q;
  q.begin();
  CHECK_EQ(q.zenHi, (uint16_t)123);
}

// v4.11: el bloqueo (guardgame.h): DEF por puntos con el tope DEF_GAIN_MAX, cansa sin quemar peso, record propio
TEST(train, bloqueo_da_def_por_puntos_con_tope_y_guarda_record) {
  Pet p;
  makePet(p, 4);
  p.trDef = 10;
  p.energy = 80;
  p.fullness = 80;
  p.weight = 40;
  p.dbgSetPoops(2);
  CHECK_EQ(p.guardResult(7 * GUARD_PTS_PER_DEF), (uint8_t)7);
  CHECK_EQ(p.trDef, (uint8_t)17);
  CHECK_EQ(p.energy, (uint8_t)(80 - GUARD_ENE_COST));
  CHECK_EQ(p.fullness, (uint8_t)(80 - GUARD_FOOD_COST));
  CHECK_EQ(p.weight, (uint8_t)40);  // quieto no quema peso
  CHECK_EQ(p.poops, (uint8_t)2);    // lavar es cosa de la cascada
  CHECK_EQ(p.guardHi, (uint16_t)(7 * GUARD_PTS_PER_DEF));
  CHECK_MSG(p.guardResult(1000) == DEF_GAIN_MAX, "tope por sesion");
  CHECK_EQ(p.guardHi, (uint16_t)1000);
  p.guardResult(3);  // un peor resultado no baja el record
  CHECK_EQ(p.guardHi, (uint16_t)1000);
  CHECK_EQ(p.zenHi, (uint16_t)0);  // cada juego, su record
}

TEST(train, bloqueo_en_blanco_no_da_alegria_ni_vinculo) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  uint8_t bond = p.bond, ene = p.energy;
  uint16_t coins = p.coins;
  p.guardResult(0);
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.bond, bond);
  CHECK_EQ(p.coins, coins);
  CHECK_MSG(p.energy < ene, "con puntuacion 0 sigue costando energia");
  p.guardResult(2);  // con algo de puntos, si
  CHECK_EQ(p.joy, (uint8_t)(50 + GUARD_JOY));
  CHECK_EQ(p.coins, (uint16_t)(coins + coinsForGame(ECO_GUARD, 2)));
}

TEST(train, el_bloqueo_anuncia_lo_que_de_verdad_sube_y_topa) {
  Pet p;
  makePet(p, 4);
  p.trDef = 95;
  CHECK_EQ(p.guardResult(18 * GUARD_PTS_PER_DEF), (uint8_t)5);
  CHECK_EQ(p.trDef, (uint8_t)100);
  CHECK_EQ(p.guardResult(18 * GUARD_PTS_PER_DEF), (uint8_t)0);
}

TEST(train, el_bloqueo_no_vale_con_huevo_y_su_record_sobrevive_a_un_reinicio) {
  mockNvsReset();
  Pet e;
  e.begin();
  CHECK(e.isEgg());
  CHECK_EQ(e.guardResult(60), (uint8_t)0);
  CHECK_EQ(e.guardHi, (uint16_t)0);
  mockNvsReset();
  Pet p;
  makePet(p, 4);
  p.guardResult(88);
  p.flushSave();
  Pet q;
  q.begin();
  CHECK_EQ(q.guardHi, (uint16_t)88);
}

TEST(train, carrera_da_vel_cansa_quema_peso_y_guarda_record) {
  Pet p;
  makePet(p, 4);
  p.trSpe = 10;
  p.energy = 80;
  p.fullness = 80;
  p.weight = 40;
  p.joy = 10;
  CHECK_EQ(p.dashResult(41), (uint8_t)(41 * DASH_GAIN_NUM / DASH_GAIN_DEN));  // filas * NUM / DEN
  CHECK_EQ(p.trSpe, (uint8_t)(10 + 41 * DASH_GAIN_NUM / DASH_GAIN_DEN));
  CHECK_EQ(p.energy, (uint8_t)(80 - DASH_ENE_COST));
  CHECK_EQ(p.fullness, (uint8_t)(80 - GAME_FOOD_COST));
  CHECK_EQ(p.weight, (uint8_t)35);  // 40 - 41/8
  CHECK_EQ(p.joy, (uint8_t)(10 + DASH_JOY_BASE + DASH_JOY_ROWS_MAX * DASH_JOY_PER_ROW));
  CHECK_EQ(p.dashHi, (uint16_t)41);
  CHECK_MSG(p.dashResult(500) == DASH_GAIN_MAX, "tope DASH_GAIN_MAX por carrera");
  CHECK_EQ(p.dashHi, (uint16_t)500);
  p.dashResult(3);
  CHECK_EQ(p.dashHi, (uint16_t)500);
}

TEST(train, la_carrera_anuncia_lo_que_de_verdad_sube) {
  Pet p;
  makePet(p, 4);
  p.trSpe = 95;
  CHECK_EQ(p.dashResult(72), (uint8_t)5);
  CHECK_EQ(p.trSpe, (uint8_t)100);
}

TEST(train, la_carrera_no_vale_con_huevo_y_su_record_se_guarda) {
  mockNvsReset();
  Pet e;
  e.begin();
  CHECK_EQ(e.dashResult(50), (uint8_t)0);
  Pet p;
  makePet(p, 4);
  p.dashResult(37);
  p.flushSave();
  Pet q;
  q.begin();
  CHECK_EQ(q.dashHi, (uint16_t)37);
}

TEST(play, minijuego_entrena_velocidad_y_guarda_record) {
  Pet p;
  makePet(p, 4);
  p.joy = 10;
  p.weight = 50;
  CHECK_EQ(p.playResult(20), (uint8_t)4);  // devuelve lo que subio VEL
  CHECK_EQ(p.trSpe, (uint8_t)4);
  CHECK_EQ(p.joy, (uint8_t)(10 + BALL_JOY_BASE + BALL_JOY_BONUS_MAX));  // 20 puntos: el tope
  CHECK_EQ(p.weight, (uint8_t)40);  // 50 - 20/GAME_WEIGHT_DIV
  CHECK_EQ(p.gameHi, (uint16_t)20);
  p.playResult(5);
  CHECK_MSG(p.gameHi == 20, "un resultado peor no baja el record");
}

TEST(play, jugar_sube_felicidad_y_cansa) {
  Pet p;
  makePet(p, 4);
  setStats(p, 50, 50, 50);
  p.play();
  CHECK_EQ(p.joy, (uint8_t)75);
  CHECK_EQ(p.energy, (uint8_t)40);
  CHECK_EQ(p.fullness, (uint8_t)45);
  CHECK(p.showHeart());
}

// v1.58: una caca se limpia tocandola; solo esa (las demas siguen en su sitio)
TEST(care, tocar_una_caca_quita_solo_esa) {
  Pet p;
  makePet(p, 4);
  p.dbgSetPoops(3);
  uint8_t bond = p.bond;
  CHECK(p.cleanPoop(1));
  CHECK_EQ(p.poops, (uint8_t)2);
  CHECK_EQ(p.poopSlots(), (uint8_t)0b101);
  CHECK_EQ(p.bond, bond);  // tocar una caca no da vinculo (si cuenta como cuidado del dia)
  CHECK(!p.cleanPoop(1));  // ya no esta
  CHECK(p.cleanPoop(0));
  CHECK(p.cleanPoop(2));
  CHECK_EQ(p.poops, (uint8_t)0);
  CHECK(!p.cleanPoop(3));
}

TEST(care, la_caca_nueva_ocupa_el_hueco_libre) {
  Pet p;
  makePet(p, 4);
  p.dbgSetPoops(3);
  CHECK(p.cleanPoop(0));
  p.dbgAddPoop();
  CHECK_EQ(p.poops, (uint8_t)3);
  CHECK_EQ(p.poopSlots(), (uint8_t)0b111);
}

TEST(care, una_caca_se_limpia_dormido_pero_no_en_la_ceremonia) {
  Pet p;
  makePet(p, 4);
  p.dbgSetPoops(2);
  p.sleeping = true;
  CHECK(p.cleanPoop(0));
  p.sleeping = false;
  p.release();
  CHECK(!p.cleanPoop(1));
}

TEST(care, cuenta_de_cacas_cambiada_a_mano_rehace_los_huecos) {
  Pet p;
  makePet(p, 4);
  p.dbgSetPoops(3);
  CHECK(p.cleanPoop(0));  // huecos 0b110
  p.poops = 1;            // la caja o el renderizador cambian la cuenta
  CHECK_EQ(p.poopSlots(), (uint8_t)0b001);
}

TEST(tick, caca_cada_veinte_minutos_de_media) {
  Pet p;
  makePet(p, 4);
  mockForceRandom(POOP_ODDS);  // justo por encima: nunca
  setStats(p, 100, 100, 100);
  advance(p, 5);
  CHECK_EQ(p.poops, (uint8_t)0);
  mockForceRandom(POOP_ODDS - 1);  // justo por debajo: cada minuto
  setStats(p, 100, 100, 100);
  advance(p, 1);
  CHECK_EQ(p.poops, (uint8_t)1);
  mockClearForcedRandom();
}

TEST(care, mimar_sube_felicidad_y_vinculo) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  p.caress();
  CHECK_EQ(p.joy, (uint8_t)(50 + CARESS_JOY));  // v3.1: +20 (antes +5)
  CHECK_EQ(p.bond, (uint8_t)1);
  CHECK(p.showHeart());
}

TEST(care, el_vinculo_tiene_tope_diario) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 50; i++) p.play();  // +2 de vinculo cada vez
  CHECK_EQ(p.bond, (uint8_t)BOND_DAY_CAP);  // tope diario (sin reloj no hay +4 del dia)
}

TEST(mood, refleja_el_estado) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80);
  CHECK_EQ((int)p.mood(), (int)MOOD_HAPPY);
  p.joy = 20;
  CHECK_EQ((int)p.mood(), (int)MOOD_SAD);
  p.joy = 80;
  p.feed();
  CHECK_EQ((int)p.mood(), (int)MOOD_EATING);
  mockAdvanceMillis(EAT_ANIM_MS + 1);
  p.toggleLight();
  CHECK_EQ((int)p.mood(), (int)MOOD_SLEEPING);
}

// ---------------------------------------------------------------- pokedex
TEST(dexreg, bitmap_cubre_toda_la_pokedex) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0, sizeof(p.dexReg));
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
    CHECK(p.isRegistered(d));
  }
  CHECK_EQ(p.registeredCount(), (uint16_t)DEX_COUNT);
}

// v4.0: registrar especies de gen 2/3 (las de mas de 8 bits tambien) y su shiny
TEST(dexreg, registra_152_251_y_386) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0, sizeof(p.dexReg));
  memset(p.dexShinyReg, 0, sizeof(p.dexShinyReg));
  for (int16_t d : { 152, 251, 256, 386 }) {
    CHECK(!p.isRegistered(d));
    p.dbgRegister(d, d == 386);
    CHECK(p.isRegistered(d));
  }
  CHECK(p.isShinyRegistered(386));
  CHECK(!p.isShinyRegistered(251));
  CHECK_EQ(p.registeredCount(), (uint16_t)4);
  p.dbgRegister(DEX_COUNT + 1);  // fuera de la Pokedex: no hace nada
  p.dbgRegister(0);
  CHECK_EQ(p.registeredCount(), (uint16_t)4);
}

TEST(dexreg, fuera_de_rango_no_esta_registrado) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0xFF, sizeof(p.dexReg));
  CHECK(!p.isRegistered(0));
  CHECK(!p.isRegistered(-1));
  CHECK(!p.isRegistered(DEX_COUNT + 1));
  CHECK(!p.isRegistered(32767));
  CHECK_EQ(p.registeredCount(), (uint16_t)DEX_COUNT);
}

// una lectura corta o fallida de "dexr2" no deja que el guardado la pise con ceros: lo guardado se queda como estaba
TEST(dexreg, una_lectura_corta_no_pisa_la_pokedex_guardada) {
  Pet p;
  makePet(p, 4);
  p.setBadges(0);
  p.flushSave();
  Preferences raw;
  raw.begin("tamapoke", false);
  uint8_t shortBlob[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };  // menos de DEX_BYTES: no se puede fiar
  raw.putBytes("dexr2", shortBlob, sizeof(shortBlob));
  Pet q;
  q.begin();
  q.dbgRegister(386, false);
  q.setBadges(0);
  q.flushSave();
  CHECK_EQ(raw.getBytesLength("dexr2"), sizeof(shortBlob));  // intacto
  uint8_t back[5] = { 0 };
  raw.getBytes("dexr2", back, sizeof(back));
  CHECK(memcmp(back, shortBlob, sizeof(back)) == 0);
  CHECK_EQ(raw.getBytesLength("dexs2"), (size_t)DEX_BYTES);  // la otra clave si se leyo bien y sigue guardandose
}

// v4.0: la Pokedex pasa de "dexreg"/"dexsh" (19 bytes, 151 bits) a "dexr2"/"dexs2" (DEX_BYTES). Una partida de
// antes carga todos sus bits; la carga escribe las nuevas y borra las viejas; otra carga no cambia nada
TEST(dexreg, migracion_de_los_bitmaps_de_19_bytes) {
  Pet p;
  makePet(p, 4);
  p.setBadges(0);
  p.flushSave();
  uint8_t oldReg[DEX_OLD_BYTES], oldSh[DEX_OLD_BYTES];
  for (int i = 0; i < DEX_OLD_BYTES; i++) {
    oldReg[i] = (uint8_t)(0xA5 ^ (i * 37));
    oldSh[i] = (uint8_t)(i & 1 ? 0x11 : 0x80);
  }
  oldReg[0] |= 1 << 3;  // 4: el de casa (la carga lo vuelve a registrar)
  oldReg[DEX_OLD_BYTES - 1] |= 0x40 | 0x80;  // 151 (Mew) registrado; el bit 8 del ultimo byte (152) no existia
  oldSh[DEX_OLD_BYTES - 1] = 0x40;
  Preferences raw;  // como la dejaba la v3.34: sin las claves nuevas
  raw.begin("tamapoke", false);
  raw.remove("dexr2");
  raw.remove("dexs2");
  raw.putBytes("dexreg", oldReg, sizeof(oldReg));
  raw.putBytes("dexsh", oldSh, sizeof(oldSh));
  Pet q;
  q.begin();
  uint16_t n = 0;
  for (int16_t d = 1; d <= 151; d++) {  // los 151 de antes, uno a uno
    bool want = oldReg[(d - 1) >> 3] & (1 << ((d - 1) & 7));
    bool wantS = oldSh[(d - 1) >> 3] & (1 << ((d - 1) & 7));
    CHECK_EQ(q.isRegistered(d), want);
    CHECK_EQ(q.isShinyRegistered(d), wantS);
    n += want;
  }
  CHECK(q.isRegistered(151));
  CHECK(q.isShinyRegistered(151));
  for (int16_t d = 152; d <= DEX_COUNT; d++) CHECK(!q.isRegistered(d) && !q.isShinyRegistered(d));
  CHECK_EQ(q.registeredCount(), n);
  CHECK(!raw.isKey("dexreg"));
  CHECK(!raw.isKey("dexsh"));
  CHECK_EQ(raw.getBytesLength("dexr2"), (size_t)DEX_BYTES);
  CHECK_EQ(raw.getBytesLength("dexs2"), (size_t)DEX_BYTES);
  uint8_t r2[DEX_BYTES], s2[DEX_BYTES];
  raw.getBytes("dexr2", r2, sizeof(r2));
  raw.getBytes("dexs2", s2, sizeof(s2));
  CHECK(memcmp(r2, q.dexReg, DEX_BYTES) == 0);
  CHECK(memcmp(s2, q.dexShinyReg, DEX_BYTES) == 0);
  // una segunda carga: lo mismo
  Pet r;
  r.begin();
  CHECK(memcmp(r.dexReg, q.dexReg, DEX_BYTES) == 0);
  CHECK(memcmp(r.dexShinyReg, q.dexShinyReg, DEX_BYTES) == 0);
  uint8_t r3[DEX_BYTES];
  raw.getBytes("dexr2", r3, sizeof(r3));
  CHECK(memcmp(r2, r3, DEX_BYTES) == 0);
  // registrar una de gen 3 y guardar: sale en la siguiente carga
  r.dbgRegister(386, true);
  r.setBadges(0);
  r.flushSave();
  Pet t;
  t.begin();
  CHECK(t.isRegistered(386));
  CHECK(t.isShinyRegistered(386));
  CHECK_EQ(t.registeredCount(), (uint16_t)(n + 1));
  // un corte entre "dexr2" y el borrado de "dexreg" deja las dos: manda la nueva y la vieja se borra
  uint8_t zeros[DEX_OLD_BYTES] = { 0 };
  raw.putBytes("dexreg", zeros, sizeof(zeros));
  Pet u;
  u.begin();
  CHECK(u.isRegistered(386));
  CHECK_EQ(u.registeredCount(), (uint16_t)(n + 1));
  CHECK(!raw.isKey("dexreg"));
  raw.end();
}

// una partida nueva empieza con la Pokedex vacia, y solo con las claves nuevas
TEST(dexreg, partida_nueva_sin_claves_viejas) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  Pet q;
  q.begin();
  Preferences raw;
  raw.begin("tamapoke", true);
  CHECK(!raw.isKey("dexreg"));
  CHECK(!raw.isKey("dexsh"));
  CHECK(raw.isKey("dexr2"));
  raw.end();
}

TEST(dexreg, linea_incompleta_se_detecta) {
  Pet p;
  makePet(p, 1);  // BULBASAUR -> IVYSAUR -> VENUSAUR
  CHECK(p.lineHasUnregistered(1));
  p.dexReg[(2 - 1) >> 3] |= (uint8_t)(1 << ((2 - 1) & 7));
  p.dexReg[(3 - 1) >> 3] |= (uint8_t)(1 << ((3 - 1) & 7));
  CHECK_MSG(!p.lineHasUnregistered(1), "linea 1-2-3 completa");
}

TEST(dexreg, la_rama_de_eevee_cuenta_todas) {
  Pet p;
  makePet(p, DEX_EEVEE);
  CHECK(p.lineHasUnregistered(DEX_EEVEE));
  bool todas = true;
  for (uint8_t i = 0; i < EEVEE_EVO_COUNT; i++) {
    int16_t d = EEVEE_EVOS[i];
    CHECK(p.lineHasUnregistered(DEX_EEVEE));  // falta esta rama (y las de despues)
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
    todas &= p.isRegistered(d);
  }
  CHECK(todas);  // Espeon y Umbreon (196, 197) caben en el bitmap
  CHECK(!p.lineHasUnregistered(DEX_EEVEE));
}

TEST(egg, el_sorteo_siempre_da_una_especie_valida) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 7919 + 1);
    int16_t d = p.pickEggSpecies();
    CHECK_RANGE(d, (int16_t)1, (int16_t)DEX_COUNT);
    CHECK_MSG(DEX_TBL[d].rarity != R_EVO, "de un huevo nunca sale una forma evolucionada");
  }
}

TEST(egg, el_primer_huevo_es_un_inicial_clasico) {
  for (int seed = 1; seed <= 20; seed++) {
    randomSeed(seed);
    mockNvsReset();
    Pet p;
    p.begin();
    int16_t d = p.pickEggSpecies();
    bool classic = false;
    for (int i = 0; i < NUM_CLASSIC_DEX; i++)
      if (CLASSIC_DEX[i] == d) classic = true;
    CHECK_MSG(classic, "sin pokedex, solo salen iniciales clasicos");
  }
}

TEST(egg, una_escapada_o_una_muerte_castigan_la_rareza) {
  Pet p;
  makePet(p, 4);
  for (uint8_t end : { (uint8_t)CER_RUNAWAY, (uint8_t)CER_DEATH }) {  // la escapada, de un guardado viejo
    p.lastEnd = end;
    for (int seed = 1; seed <= 60; seed++) {
      randomSeed(seed);
      int16_t d = p.pickEggSpecies();
      CHECK_MSG(DEX_TBL[d].rarity == R_COMUN, "tras una escapada o una muerte solo salen comunes");
    }
  }
}

// ---------------------------------------------------------------- racha
TEST(streak, el_primer_cuidado_del_dia_suma) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  CHECK_EQ(p.bestStreak, (uint16_t)1);
  p.caress();
  CHECK_MSG(p.streak == 1, "el segundo cuidado del mismo dia no suma");
  p.setClock(101u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)2);
}

TEST(streak, un_dia_perdido_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(101u * 86400);
  p.caress();
  p.setClock(105u * 86400);  // hueco de dias
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  CHECK_MSG(p.bestStreak == 2, "el record de racha se conserva");
}

TEST(streak, sin_reloj_no_hay_racha) {
  Pet p;
  makePet(p, 4);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)0);
}

TEST(streak, celebra_los_hitos) {
  Pet p;
  makePet(p, 4);
  for (uint32_t d = 100; d < 103; d++) {
    p.setClock(d * 86400);
    p.caress();
  }
  CHECK_EQ(p.streak, (uint16_t)3);
  CHECK_EQ(p.takeMilestone(), (uint16_t)3);  // hito de 3 dias, para celebrar
  CHECK_EQ(p.takeMilestone(), (uint16_t)0);  // se recoge una vez
  CHECK_EQ(p.lastMilestone, (uint16_t)3);
}

TEST(bonus, racha_y_vinculo_mejoran_el_huevo) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.careBonus(), 0);
  p.streak = 30;
  p.bond = 100;
  CHECK_EQ(p.careBonus(), 14);
  p.streak = 300;  // la racha se capa a 30
  CHECK_EQ(p.careBonus(), 14);
}

// ---------------------------------------------------------------- medallas
// v3.4: las medallas del bicho (MED_*) ya no existen; las del jugador estan en test_medals.cpp

// ---------------------------------------------------------------- ceremonias
TEST(ceremony, despedida_solo_en_forma_final_y_a_los_3_dias) {
  Pet p;
  makePet(p, 6);  // CHARIZARD, forma final
  p.ageMinutes = FAREWELL_AGE_MIN - 1;
  CHECK(!p.canFarewellNow());
  p.ageMinutes = FAREWELL_AGE_MIN;
  CHECK(p.canFarewellNow());

  Pet q;
  makePet(q, 4);  // CHARMANDER no es forma final
  q.ageMinutes = FAREWELL_AGE_MIN * 3;
  CHECK(!q.canFarewellNow());
}

TEST(ceremony, la_despedida_deja_un_huevo_nuevo) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.startFarewell();
  CHECK_EQ(p.ceremony, (uint8_t)CER_FAREWELL);
  CHECK_RANGE(p.ceremonyT(), 0.0f, 1.0f);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_FAREWELL);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
}

// v3.27: no hay boton de despedida: soltar a un bicho listo (forma final + 3 dias) hace la despedida
TEST(ceremony, soltar_un_bicho_listo_es_una_despedida_con_huevo_y_cebos) {
  mockNvsReset();
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.sleeping = true;  // dormido tambien vale
  p.items[IT_EGG] = 0;
  p.items[IT_LURE] = 0;
  uint32_t medals = p.medalValue(MD_FAREWELL);
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_FAREWELL);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_FAREWELL);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK_EQ(p.medalValue(MD_FAREWELL), medals + 1);
  CHECK_EQ((uint32_t)p.items[IT_LURE], (uint32_t)FAREWELL_LURES);
  CHECK(p.items[IT_EGG] >= 1);
  // los Cebos se guardaron con la mochila (un corte despues no los pierde)
  Pet q;
  q.begin();
  CHECK_EQ((uint32_t)q.items[IT_LURE], (uint32_t)FAREWELL_LURES);
}

TEST(ceremony, soltar_un_bicho_no_listo_es_una_suelta_normal_sin_cebos) {
  mockNvsReset();
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN - 1;  // forma final, pero pronto
  p.items[IT_LURE] = 0;
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_RELEASE);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK_EQ(p.lastEnd, (uint8_t)CER_RELEASE);
  CHECK_EQ((uint32_t)p.items[IT_LURE], (uint32_t)0);

  Pet r;
  makePet(r, 4);  // no es forma final
  r.ageMinutes = FAREWELL_AGE_MIN * 3;
  r.release();
  CHECK_EQ(r.ceremony, (uint8_t)CER_RELEASE);
}

TEST(ceremony, los_cebos_de_la_despedida_respetan_el_tope) {
  mockNvsReset();
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.items[IT_LURE] = itemCap(IT_LURE) - 1;
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK_EQ((uint32_t)p.items[IT_LURE], (uint32_t)itemCap(IT_LURE));
}

// ---------------------------------------------------------------- abandono y muerte (v1.60)
static void dieAndWait(Pet &p) {
  p.startDying();
  p.letGo();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

TEST(death, todo_a_cero_apaga_el_vinculo_en_media_hora) {
  Pet p;
  makePet(p, 4);
  p.bond = 100;
  setStats(p, 0, 0, 0);
  advance(p, BOND_FADE_MIN - 1);
  CHECK(p.bond > 0);
  CHECK(p.bond <= 5);
  advance(p, 1);
  CHECK_EQ(p.bond, (uint8_t)0);
  CHECK(!p.isDying());
}

TEST(death, un_cuidado_para_la_cuenta_y_lo_perdido_no_vuelve) {
  Pet p;
  makePet(p, 4);
  p.bond = 100;
  setStats(p, 0, 0, 0);
  advance(p, 10);
  CHECK_EQ(p.neglectMinutes(), (uint8_t)10);
  uint8_t b = p.bond;
  CHECK(b < 70);
  p.feed();
  advance(p, 1);
  CHECK_EQ(p.neglectMinutes(), (uint8_t)0);
  CHECK(p.bond <= b + 2);  // la baya da su +2, nada mas
  CHECK(p.bond < 100);
}

TEST(death, sin_vinculo_media_hora_mas_y_se_muere) {
  Pet p;
  makePet(p, 4);
  p.bond = 0;
  setStats(p, 0, 0, 0);
  advance(p, DEATH_MIN - 1);
  CHECK(!p.isDying());
  CHECK_EQ(p.deathMinutes(), (uint8_t)(DEATH_MIN - 1));
  advance(p, 1);
  CHECK(p.isDying());
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);  // espera al dialogo
}

TEST(death, de_vinculo_lleno_a_muerto_en_una_hora) {
  Pet p;
  makePet(p, 4);
  p.bond = 100;
  setStats(p, 0, 0, 0);
  advance(p, BOND_FADE_MIN + DEATH_MIN - 1);
  CHECK(!p.isDying());
  advance(p, 1);
  CHECK(p.isDying());
}

TEST(death, un_cuidado_en_la_ultima_media_hora_tambien_la_salva) {
  Pet p;
  makePet(p, 4);
  p.bond = 0;
  setStats(p, 0, 0, 0);
  advance(p, DEATH_MIN - 2);
  p.feed();  // +PLAIN_BERRY_FOOD de comida (un mimo no basta: se va en el mismo minuto)
  advance(p, 5);
  CHECK(!p.isDying());
  CHECK_EQ(p.deathMinutes(), (uint8_t)0);
}

TEST(death, dormido_o_apagado_no_cuenta) {
  Pet p;
  makePet(p, 4);
  p.bond = 50;
  setStats(p, 0, 0, 0);
  p.toggleLight();  // dormido: sube la energia, no hay abandono
  advance(p, 90);
  CHECK_EQ(p.bond, (uint8_t)50);
  CHECK(!p.isDying());
  p.toggleLight();
  setStats(p, 0, 0, 0);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 600 * 60);  // 10 h apagado con todo a cero
  CHECK_EQ(p.bond, (uint8_t)50);
  CHECK_EQ(p.neglectMinutes(), (uint8_t)0);
  CHECK(!p.isDying());
}

TEST(death, la_cuenta_sobrevive_a_un_reinicio) {
  Pet p;
  makePet(p, 4);
  p.bond = 100;
  setStats(p, 0, 0, 0);
  advance(p, 10);
  p.flushSave();
  Pet b;
  b.begin();
  CHECK_EQ(b.neglectMinutes(), (uint8_t)10);
  CHECK_EQ(b.bond, p.bond);
  p.bond = 0;
  advance(p, 12);
  p.flushSave();
  Pet c;
  c.begin();
  CHECK_EQ(c.deathMinutes(), p.deathMinutes());
  CHECK(c.deathMinutes() > 0);
}

TEST(death, muriendose_el_tiempo_se_para_y_nada_funciona) {
  Pet p;
  makePet(p, 4);
  setStats(p, 0, 0, 0);
  p.dbgSetPoops(1);
  p.startDying();
  CHECK(p.isDying());
  uint32_t age = p.ageMinutes;
  advance(p, 30);
  CHECK_EQ(p.ageMinutes, age);
  p.feed();
  p.play();
  p.caress();
  p.toggleLight();
  CHECK(!p.cleanPoop(0));
  CHECK_EQ(p.fullness, (uint8_t)0);
  CHECK_EQ(p.joy, (uint8_t)0);
  CHECK(!p.sleeping);
  CHECK_EQ(p.poops, (uint8_t)1);
  p.items[IT_GOLDEN] = 1;
  CHECK(!p.canUseItem(IT_GOLDEN));
  CHECK(p.addGift(IT_CAKE));
  CHECK(!p.canOpenGift());
  CHECK(!p.canBattle());
  CHECK(!p.canBoxMove());
  p.release();
  p.startFarewell();
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
}

TEST(death, revivir_gasta_uno_y_devuelve_la_mitad) {
  Pet p;
  makePet(p, 4);
  p.bond = 0;
  setStats(p, 0, 0, 0);
  uint8_t mist = p.careMistakes;
  p.startDying();
  CHECK(p.revive());
  CHECK(!p.isDying());
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)(REVIVE_START - 1));
  CHECK_EQ(p.fullness, (uint8_t)REVIVE_NEEDS);
  CHECK_EQ(p.joy, (uint8_t)REVIVE_NEEDS);
  CHECK_EQ(p.energy, (uint8_t)REVIVE_NEEDS);
  CHECK_EQ(p.bond, (uint8_t)0);
  CHECK_EQ(p.careMistakes, (uint8_t)(mist + 1));
  CHECK(!p.revive());  // ya no se esta muriendo
  advance(p, 1);       // y el tiempo vuelve a correr
  CHECK_EQ(p.fullness, (uint8_t)(REVIVE_NEEDS - Pet::foodDrainAt(p.ageMinutes)));
  Pet b;               // guardado al momento
  b.begin();
  CHECK(!b.isDying());
  CHECK_EQ(b.items[IT_REVIVE], (uint8_t)(REVIVE_START - 1));
}

// revision v1.60: un Revivir que aun esperaba envuelto tambien lo salva (muriendose no se abren)
TEST(death, un_revivir_envuelto_tambien_vale) {
  Pet p;
  makePet(p, 4);
  p.setRevives(0);
  CHECK(p.addGift(IT_CAKE));
  CHECK(p.addGift(IT_REVIVE));
  p.startDying();
  CHECK_EQ(p.revivesOwned(), (uint8_t)1);
  CHECK(p.revive());
  CHECK(!p.isDying());
  CHECK_EQ(p.giftCount(), (uint8_t)1);
  CHECK_EQ(p.giftItem(0), (uint8_t)IT_CAKE);
  CHECK_EQ(p.revivesOwned(), (uint8_t)0);
}

TEST(care, las_cacas_de_un_bicho_nuevo_empiezan_por_la_izquierda) {
  Pet p;
  makePet(p, 4);
  p.dbgSetPoops(3);
  CHECK(p.cleanPoop(0));
  CHECK(p.cleanPoop(1));  // queda la del hueco 2
  PetRecord r = p.toRecord();
  r.poops = 1;
  p.fromRecord(r);
  CHECK_EQ(p.poopSlots(), (uint8_t)0b001);
}

TEST(death, sin_revivir_no_hay_salvacion) {
  Pet p;
  makePet(p, 4);
  p.setRevives(0);
  p.startDying();
  CHECK(!p.revive());
  CHECK(p.isDying());
}

TEST(death, dejarlo_ir_es_la_ceremonia_de_la_muerte) {
  Pet p;
  makePet(p, 4);
  p.startDying();
  p.letGo();
  CHECK_EQ(p.ceremony, (uint8_t)CER_DEATH);
  CHECK(!p.revive());  // ya en la ceremonia, no
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
  CHECK(!p.isDying());
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_DEATH);
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)REVIVE_START);  // no se gasto ninguno
}

TEST(death, un_corte_en_la_ceremonia_vuelve_al_dialogo) {
  Pet p;
  makePet(p, 4);
  p.startDying();
  p.letGo();
  mockAdvanceMillis(CEREMONY_MS / 2);
  p.update(millis());
  Pet b;
  b.begin();
  CHECK(!b.isEgg());
  CHECK(b.isDying());
  CHECK_EQ(b.ceremony, (uint8_t)CER_NONE);
  CHECK(b.lastEnd != CER_DEATH);
}

TEST(death, desde_el_nivel_50_deja_un_huevo_de_su_linea) {
  Pet p;
  makePet(p, 6);  // Charizard: el huevo es de Charmander
  p.setLevel(DEATH_EGG_LEVEL);
  mockForceRandom(DEATH_EGG_ODDS - 1);
  p.startDying();
  mockClearForcedRandom();
  CHECK_EQ(p.deathEggSpecies(), (int16_t)4);
  Pet b;  // un reinicio no lo vuelve a sortear
  b.begin();
  CHECK_EQ(b.deathEggSpecies(), (int16_t)4);
  p.letGo();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(!p.isVacant());
  CHECK(p.isEgg());
  CHECK_EQ(p.eggSpecies(), (int16_t)4);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);  // y sin huevo de regalo: ya hay uno en casa
  CHECK(!p.hasFound());
}

TEST(death, por_debajo_del_50_o_sin_suerte_no_hay_huevo) {
  Pet p;
  makePet(p, 6);
  p.setLevel(DEATH_EGG_LEVEL - 1);
  mockForceRandom(0);
  p.startDying();
  mockClearForcedRandom();
  CHECK_EQ(p.deathEggSpecies(), (int16_t)0);
  Pet q;
  makePet(q, 6);
  q.setLevel(DEATH_EGG_LEVEL + 20);
  mockForceRandom(DEATH_EGG_ODDS);
  q.startDying();
  mockClearForcedRandom();
  CHECK_EQ(q.deathEggSpecies(), (int16_t)0);
}

TEST(death, sesenta_por_ciento_de_huevo) {
  int eggs = 0;
  for (int i = 0; i < 400; i++) {
    Pet p;
    makePet(p, 4);
    p.setLevel(DEATH_EGG_LEVEL);
    randomSeed(1000 + i);
    p.startDying();
    if (p.deathEggSpecies()) eggs++;
  }
  CHECK_RANGE(eggs, 200, 280);  // 60 % de 400 = 240
}

TEST(death, un_revivir_no_deja_huevo_pendiente) {
  Pet p;
  makePet(p, 6);
  p.setLevel(DEATH_EGG_LEVEL);
  mockForceRandom(0);
  p.startDying();
  mockClearForcedRandom();
  CHECK(p.revive());
  CHECK_EQ(p.deathEggSpecies(), (int16_t)0);
}

// v1.64: el Revivir tiene una hora
TEST(death, una_hora_para_el_revivir) {
  Pet p;
  makePet(p, 4);
  p.startDying();
  CHECK_EQ(p.reviveMinutesLeft(), (uint8_t)REVIVE_LIMIT_MIN);
  advance(p, REVIVE_LIMIT_MIN - 1);
  CHECK(!p.reviveExpired());
  CHECK_EQ(p.reviveMinutesLeft(), (uint8_t)1);
  CHECK(!p.diedNow);
  advance(p, 1);
  CHECK(p.reviveExpired());
  CHECK(p.diedNow);
  CHECK(p.savePending());
  CHECK_EQ(p.reviveMinutesLeft(), (uint8_t)0);
  CHECK(p.isDying());
  CHECK_MSG(!p.revive(), "pasada la hora, el Revivir ya no sirve");
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)REVIVE_START);
  advance(p, 30);
  CHECK_EQ(p.dyingMinutes(), (uint8_t)REVIVE_LIMIT_MIN);
}

TEST(death, a_tiempo_el_revivir_aun_sirve) {
  Pet p;
  makePet(p, 4);
  p.startDying();
  advance(p, REVIVE_LIMIT_MIN - 1);
  CHECK(p.revive());
  CHECK(!p.isDying());
  CHECK_EQ(p.dyingMinutes(), (uint8_t)0);
}

TEST(death, la_hora_corre_tambien_apagada) {
  Pet p;
  makePet(p, 4);
  p.setClock(at(12, 0));
  p.startDying();
  p.syncClock(at(12, 40));
  CHECK(!p.reviveExpired());
  CHECK_EQ(p.reviveMinutesLeft(), (uint8_t)(REVIVE_LIMIT_MIN - 40));
  Pet q;
  makePet(q, 4);
  q.setClock(at(12, 0));
  q.startDying();
  q.syncClock(at(13, 1));
  CHECK(q.reviveExpired());
  CHECK_MSG(!q.diedNow, "apagada no suena: el dialogo ya lo dice al encender");
  CHECK(!q.revive());
  Pet b;  // y se guardo
  b.begin();
  CHECK(b.reviveExpired());
}

TEST(death, la_cuenta_de_la_hora_sobrevive_a_un_reinicio) {
  Pet p;
  makePet(p, 4);
  p.startDying();
  advance(p, 25);
  p.flushSave();
  Pet b;
  b.begin();
  CHECK(b.isDying());
  CHECK_EQ(b.dyingMinutes(), (uint8_t)25);
}

TEST(death, pasada_la_hora_el_final_deja_su_huevo) {
  Pet p;
  makePet(p, 6);
  p.setLevel(DEATH_EGG_LEVEL);
  mockForceRandom(DEATH_EGG_ODDS - 1);
  p.startDying();
  mockClearForcedRandom();
  advance(p, REVIVE_LIMIT_MIN);
  CHECK(p.reviveExpired());
  p.letGo();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(!p.isDying());
  CHECK(p.isEgg());
  CHECK_EQ(p.eggSpecies(), (int16_t)4);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_DEATH);
}

TEST(death, el_comando_dying_adelanta_la_hora) {
  Pet p;
  makePet(p, 4);
  p.dbgDyingMin(30);
  CHECK_EQ(p.dyingMinutes(), (uint8_t)0);  // sin morirse no hace nada
  p.startDying();
  p.dbgDyingMin(REVIVE_LIMIT_MIN - 1);
  advance(p, 1);
  CHECK(p.reviveExpired());
}

TEST(death, el_comando_neglect_adelanta_la_cuenta) {
  Pet p;
  makePet(p, 4);
  p.dbgNeglect(BOND_FADE_MIN - 1);
  CHECK(p.bond > 0 && p.bond <= 5);
  advance(p, 1);
  CHECK_EQ(p.bond, (uint8_t)0);
  p.dbgNeglect(BOND_FADE_MIN + DEATH_MIN - 1);
  CHECK_EQ(p.bond, (uint8_t)0);
  advance(p, 1);
  CHECK(p.isDying());
}

TEST(ceremony, durante_la_ceremonia_no_se_puede_interactuar) {
  Pet p;
  makePet(p, 4);
  setStats(p, 50, 50, 50);
  p.poops = 2;
  p.release();
  p.feed();
  p.items[IT_CAKE] = 1;
  CHECK(!p.eatCake());
  p.play();
  p.caress();
  p.toggleLight();
  CHECK_EQ(p.fullness, (uint8_t)50);
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.poops, (uint8_t)2);
  CHECK(!p.sleeping);
}

TEST(ceremony, soltar_marca_el_final_como_liberacion) {
  Pet p;
  makePet(p, 4);
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_RELEASE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_RELEASE);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
}

TEST(ceremony, un_huevo_no_se_despide_ni_se_suelta) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.startFarewell();
  p.release();
  p.startDying();
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK(!p.isDying());
}

// ---------------------------------------------------------------- offline
TEST(offline, aplica_el_tiempo_apagado_con_el_suelo_offline) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80);
  p.setClock(at(9, 0));  // de dia: despierto todo el rato (la noche lo acostaria)
  p.syncClock(at(9, 0) + 600 * 60);  // 600 minutos apagado
  CHECK_EQ(p.ageMinutes, (uint32_t)600);
  CHECK_MSG(p.fullness == OFFLINE_FLOOR, "suelo de comida offline");
  CHECK_MSG(p.energy == OFFLINE_FLOOR, "suelo de energia offline");
  CHECK_MSG(p.joy == OFFLINE_FLOOR, "suelo de felicidad offline");
  CHECK_MSG(p.careMistakes == 0, "en ausencia no se acumulan descuidos");
  CHECK_EQ(p.poops, (uint8_t)2);  // una caca cada 4 h
}

// v3.1: las cacas de la ausencia se hacen dentro del repaso, con su edad (no todas "ahora")
TEST(offline, las_cacas_de_la_ausencia_tienen_su_edad) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  uint32_t age0 = p.ageMinutes;
  uint32_t mins = 2 * OFFLINE_POOP_EVERY_MIN + 2;  // la segunda caca, 2 min antes de volver
  p.setClock(at(9, 0));
  p.syncClock(at(9, 0) + mins * 60);
  CHECK_EQ(p.poops, (uint8_t)2);
  uint32_t st[POOP_MAX];
  p.poopStamps(st);
  CHECK_EQ(st[0], age0 + OFFLINE_POOP_EVERY_MIN);
  CHECK_EQ(st[1], age0 + 2 * OFFLINE_POOP_EVERY_MIN);
  CHECK_EQ(p.ageMinutes, age0 + mins);
  CHECK_EQ(p.stalePoops(), (uint8_t)1);  // la primera es vieja; la segunda lleva 2 min
  CHECK_MSG(p.joy >= OFFLINE_FLOOR, "las viejas bajan la felicidad con el suelo de la ausencia");
}

TEST(offline, las_cacas_viejas_bajan_la_felicidad_hasta_el_suelo) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.dbgSetPoops(3);
  p.ageMinutes += 100;
  p.setClock(at(9, 0));
  p.syncClock(at(9, 0) + 60 * 60);  // 1 h apagado
  // sin cacas viejas bajaria (60 / JOY_DRAIN_EVERY) * JOY_DRAIN; con las 3 viejas, mas
  CHECK_MSG(p.joy < 100 - (60 / JOY_DRAIN_EVERY) * JOY_DRAIN, "las tres viejas drenan ademas del ritmo normal");
  CHECK_MSG(p.joy >= OFFLINE_FLOOR, "sin bajar del suelo");
}

TEST(offline, tope_de_dos_semanas) {
  Pet p;
  makePet(p, 4);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 90u * 86400);  // 90 dias
  CHECK_EQ(p.ageMinutes, (uint32_t)(14u * 24 * 60));
}

TEST(offline, menos_de_dos_minutos_no_hace_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 90);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.fullness, (uint8_t)80);
}

TEST(offline, el_huevo_eclosiona_en_tu_ausencia) {
  Pet p;
  makePet(p, 4);
  p.newEgg();  // ya hay pokedex: no pide inicial
  CHECK(!p.awaitingStarter());
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 600);  // 10 minutos
  CHECK(!p.isEgg());
  CHECK_RANGE(p.speciesId, (int16_t)1, (int16_t)DEX_COUNT);
}

TEST(offline, durmiendo_se_descansa_tambien_apagado) {
  Pet p;
  makePet(p, 4);
  setStats(p, 90, 90, 20);
  p.toggleLight();
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 120 * 60);
  CHECK_EQ(p.energy, (uint8_t)100);
  CHECK_MSG(p.fullness >= 30, "suelos de sueno tambien offline");
  CHECK_MSG(p.poops == 0, "durmiendo no ensucia");
}

TEST(offline, sin_reloj_no_se_aplica_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80);
  p.syncClock(0);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.fullness, (uint8_t)80);
}

// ---------------------------------------------------------------- guardado
TEST(save, el_estado_sobrevive_a_un_reinicio) {
  Pet a;
  makePet(a, 25);  // PIKACHU
  a.ageMinutes = 1234;
  a.streak = 9;
  a.bestStreak = 11;
  a.bond = 44;
  a.trAtk = 17;
  a.weight = 33;
  a.gameHi = 21;
  a.rename("SPARKY");  // rename persiste todo el estado

  Pet b;
  b.begin();  // mismo "NVS": simula un reinicio
  CHECK_EQ(b.speciesId, (int16_t)25);
  CHECK_EQ(b.ageMinutes, (uint32_t)1234);
  CHECK_EQ(b.streak, (uint16_t)9);
  CHECK_EQ(b.bestStreak, (uint16_t)11);
  CHECK_EQ(b.bond, (uint8_t)44);
  CHECK_EQ(b.trAtk, (uint8_t)17);
  CHECK_EQ(b.weight, (uint8_t)33);
  CHECK_EQ(b.gameHi, (uint16_t)21);
  CHECK_STREQ(b.nick, "SPARKY");
  CHECK(b.isRegistered(25));
  CHECK(!b.awaitingStarter());
}

TEST(save, el_apodo_se_recorta_a_11_caracteres) {
  Pet p;
  makePet(p, 4);
  p.rename("NOMBRE-LARGUISIMO-QUE-NO-CABE");
  CHECK_EQ((int)strlen(p.nick), 11);
  CHECK_STREQ(p.nick, "NOMBRE-LARG");
}

TEST(save, borrado_de_fabrica_deja_todo_como_nuevo) {
  Pet a;
  makePet(a, 4);
  a.factoryReset();
  Pet b;
  b.begin();
  CHECK(b.isEgg());
  CHECK(b.awaitingStarter());
  CHECK_EQ(b.registeredCount(), (uint16_t)0);
}

TEST(save, el_autoguardado_se_marca_y_se_vuelca) {
  Pet p;
  makePet(p, 4);
  CHECK(!p.savePending());
  advance(p, 5);
  CHECK_MSG(p.savePending(), "cada 5 ticks queda un guardado pendiente");
  p.flushSave();
  CHECK(!p.savePending());
}

// ---------------------------------------------------------------- pasos (Tarea 1)
static const uint32_t DIA = 20000;  // un dia cualquiera (numero de dia unix)

// mascota recien nacida con reloj, sin hallazgos ni cacas por medio
static void makeWalker(Pet &p, int16_t dex = 4) {
  makePet(p, dex);
  p.setClock(DIA * 86400 + 10 * 3600);
  p.flushSave();
}

// lo que hay ahora mismo en la "NVS" (un reinicio lo leeria asi)
static uint32_t savedStepsToday() {
  Pet b;
  b.begin();
  return b.stepsToday;
}

TEST(steps, felicidad_peso_y_vinculo_por_pasos_con_restos) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  p.weight = 20;
  mockForceRandom(400);  // primer hallazgo a 1200 pasos: lejos
  p.addSteps(99, DIA);
  CHECK_EQ(p.joy, (uint8_t)50);  // 99: aun no
  p.addSteps(1, DIA);
  CHECK_EQ(p.joy, (uint8_t)51);  // el resto no se pierde entre lecturas
  p.addSteps(150, DIA);          // 250 en total
  CHECK_EQ(p.joy, (uint8_t)52);
  CHECK_EQ(p.weight, (uint8_t)20);  // 250 pasos ya no queman: hacen falta 1000
  CHECK_EQ(p.bond, (uint8_t)0);
  p.addSteps(750, DIA);          // 1000 en total
  CHECK_EQ(p.bond, (uint8_t)1);
  CHECK_EQ(p.weight, (uint8_t)19);
  CHECK_EQ(p.joy, (uint8_t)60);
  CHECK_EQ(p.stepsToday, (uint32_t)1000);
  CHECK_EQ(p.stepsTotal, (uint32_t)1000);
  CHECK_EQ(p.energy, (uint8_t)80);  // caminar no gasta energia
}

TEST(steps, la_felicidad_por_pasos_tiene_tope_diario) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 10, 80);
  mockForceRandom(400);
  for (int i = 0; i < 40; i++) p.addSteps(100, DIA);  // 4000 pasos: 40 puntos, tope 30
  CHECK_EQ(p.stepJoyToday, (uint8_t)STEP_JOY_DAY_CAP);
  CHECK_EQ(p.joy, (uint8_t)(10 + STEP_JOY_DAY_CAP + GOAL_JOY));
}

TEST(steps, huevo_o_dormido_cuentan_pasos_sin_premio) {
  mockNvsReset();
  Pet egg;
  egg.begin();
  egg.chooseStarter(4);
  egg.setClock(DIA * 86400);
  egg.addSteps(1500, DIA);
  CHECK(egg.isEgg());
  CHECK_EQ(egg.stepsToday, (uint32_t)1500);
  CHECK_EQ(egg.findsToday, (uint8_t)0);

  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  p.toggleLight();  // a dormir
  p.addSteps(2000, DIA);
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.findsToday, (uint8_t)0);
  CHECK_EQ(p.stepsToday, (uint32_t)2000);
  CHECK_EQ(p.stepsTotal, (uint32_t)2000);
}

TEST(steps, a_medianoche_hoy_vuelve_a_cero_y_el_total_no) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 10, 80);
  mockForceRandom(0);
  for (int i = 0; i < 40; i++) p.addSteps(100, DIA);  // agota felicidad y hallazgos
  CHECK_EQ(p.stepJoyToday, (uint8_t)STEP_JOY_DAY_CAP);
  CHECK_EQ(p.randomFindsToday(), (uint8_t)FINDS_PER_DAY);
  CHECK_EQ(p.bonusFindsToday, (uint8_t)1);  // el regalo de la meta de 3000
  p.addSteps(10, DIA + 1);
  CHECK_EQ(p.bonusFindsToday, (uint8_t)0);
  CHECK_EQ(p.stepsToday, (uint32_t)10);
  CHECK_EQ(p.stepsTotal, (uint32_t)4010);
  CHECK_EQ(p.findsToday, (uint8_t)0);
  CHECK_EQ(p.stepJoyToday, (uint8_t)0);
  CHECK_EQ(p.stepsOn(DIA + 1), (uint32_t)10);
  CHECK_EQ(p.stepsOn(DIA + 2), (uint32_t)0);  // otro dia sin pasos aun: 0
  p.addSteps(0, DIA + 2);                     // cero pasos tambien pasan el dia
  CHECK_EQ(p.stepsToday, (uint32_t)0);
}

TEST(steps, la_meta_salta_una_vez_al_dia_con_regalo_y_racha) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 40, 80);
  mockForceRandom(400);  // hallazgos cada 1200 pasos
  p.addSteps(2999, DIA);
  CHECK(!p.goalDoneOn(DIA));
  CHECK_EQ(p.findsToday, (uint8_t)2);
  CHECK_EQ(p.streak, (uint16_t)0);
  uint8_t joy = p.joy;
  p.flushSave();
  p.addSteps(1, DIA);
  CHECK(p.goalDoneOn(DIA));
  CHECK(p.takeGoalBanner());
  CHECK(!p.takeGoalBanner());
  CHECK_EQ(p.joy, (uint8_t)(joy + 1 + GOAL_JOY));  // el paso 3000 completa un punto, mas la meta
  CHECK_EQ(p.findsToday, (uint8_t)3);  // el regalo de la meta
  CHECK_EQ(p.streak, (uint16_t)1);     // cuenta como dia de cuidado
  CHECK_MSG(p.savePending() && savedStepsToday() < 3000, "la meta no escribe en flash al momento");
  joy = p.joy;
  p.addSteps(1000, DIA);
  CHECK(!p.takeGoalBanner());  // no repite el mismo dia
  CHECK_EQ(p.joy, (uint8_t)joy);
  p.setClock((DIA + 1) * 86400 + 3600);  // el reloj (lastSeenEpoch) y el dia van juntos
  p.addSteps(3000, DIA + 1);
  CHECK(p.takeGoalBanner());   // al dia siguiente, otra vez
  CHECK_EQ(p.streak, (uint16_t)2);
}

TEST(steps, hallazgo_al_umbral_sorteado) {
  Pet p;
  makeWalker(p);
  mockForceRandom(0);  // umbral 800, baya dorada
  p.addSteps(799, DIA);
  CHECK_EQ(p.giftCount(), (uint8_t)0);
  p.addSteps(1, DIA);
  // v1.55: llega envuelto, sin aviso, y no entra en la mochila hasta abrirlo
  CHECK_EQ(p.giftCount(), (uint8_t)1);
  CHECK_EQ(p.giftItem(0), (uint8_t)IT_GOLDEN);
  CHECK(!p.hasFound());
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)0);
  p.addSteps(1600, DIA);  // dos mas en una sola lectura: se encolan
  CHECK_EQ(p.findsToday, (uint8_t)3);
  CHECK_EQ(p.giftCount(), (uint8_t)3);
}

TEST(steps, tope_de_hallazgos_al_dia) {
  Pet p;
  makeWalker(p);
  mockForceRandom(0);
  p.addSteps(2900, DIA);  // 3 hallazgos, sin la meta
  p.addSteps(20000, DIA + 1);  // otro dia: 5 al azar, y aparte los regalos de 3000 y 6000
  CHECK_EQ(p.randomFindsToday(), (uint8_t)FINDS_PER_DAY);
  CHECK_EQ(p.bonusFindsToday, (uint8_t)(STEP_GOAL_TIERS - 1));  // v1.36: la de 10000 da niveles, no objeto
  CHECK_EQ(p.findsToday, (uint8_t)(FINDS_PER_DAY + STEP_GOAL_TIERS - 1));
  // azar 0: todo bayas (3 + 5 + 2). v1.55: 8 envueltas (GIFT_MAX) y las 2 que no caben en la cola
  // de regalos van derechas a la mochila, con su aviso de siempre
  CHECK_EQ(p.giftCount(), (uint8_t)GIFT_MAX);
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)2);
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)0);
  uint8_t n = 0;  // (los 20000 pasos tambien encuentran algun huevo: con la cola llena, otro aviso)
  while (p.hasFound()) { n += p.peekFound() == IT_GOLDEN; p.popFound(); }
  CHECK_EQ(n, (uint8_t)2);
  // al abrirlas, la mochila llega al tope y la ultima se queda envuelta
  bool full = false;
  p.items[IT_GOLDEN] = GOLDEN_MAX - 7;
  for (int i = 0; i < 7; i++) CHECK_EQ(p.openGift(&full), (uint8_t)IT_GOLDEN);
  CHECK(!full);
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)GOLDEN_MAX);
  CHECK_EQ(p.openGift(&full), (uint8_t)IT_GOLDEN);
  CHECK(full);
  CHECK_EQ(p.giftCount(), (uint8_t)1);
}

TEST(steps, probabilidades_de_cada_objeto) {
  Pet p;
  makeWalker(p);
  // los tramos salen de ODDS_* (tuning.h), en el orden baya dorada, tarta, vitamina, amuleto, revivir, baya de color
  // y (v3.33) Bebida energetica
  const int vit0 = ODDS_GOLDEN + ODDS_CAKE, chm0 = vit0 + ODDS_VITAMIN, rev0 = chm0 + ODDS_CHARM, col0 = rev0 + ODDS_REVIVE;
  const int drk0 = col0 + ODDS_COLORED;
  mockForceRandom(ODDS_GOLDEN - 1);
  p.addSteps(FIND_MIN_STEPS + 34, DIA);
  CHECK_EQ(p.giftItem(0), (uint8_t)IT_GOLDEN);
  mockForceRandom(vit0 - 1);
  p.addSteps(FIND_MIN_STEPS + 50, DIA);
  CHECK_EQ(p.giftItem(1), (uint8_t)IT_CAKE);
  mockForceRandom(chm0 - 1);  // vitamina (random(3) forzado = 2: carburante)
  p.addSteps(FIND_MIN_STEPS + 75, DIA);
  CHECK_EQ(p.giftItem(2), (uint8_t)IT_CARBOS);
  mockForceRandom(rev0 - 1);  // amuleto (otro dia: con cuatro hallazgos se cruzaria la meta de 3000)
  p.addSteps(FIND_MIN_STEPS + 90, DIA + 1);
  CHECK_EQ(p.giftItem(3), (uint8_t)IT_CHARM);
  p.addSteps(FIND_MIN_STEPS + 90, DIA + 2);  // otro amuleto: envuelto aun no se sabe que ya hay uno
  CHECK_EQ(p.giftItem(4), (uint8_t)IT_CHARM);
  mockForceRandom(col0 - 1);  // Revivir (v1.59)
  p.addSteps(FIND_MIN_STEPS + 97, DIA + 3);
  CHECK_EQ(p.giftItem(5), (uint8_t)IT_REVIVE);
  mockForceRandom(drk0 - 1);  // v3.2: la baya de color (random(6) forzado = el ultimo color)
  p.addSteps(FIND_MIN_STEPS + 99, DIA + 4);
  CHECK(p.giftItem(6) >= IT_BERRY_R && p.giftItem(6) <= IT_BERRY_O);
  mockForceRandom(drk0);  // v3.33: la Bebida energetica (el primero de su tramo)
  p.addSteps(FIND_MIN_STEPS + 99, DIA + 5);
  CHECK_EQ(p.giftItem(7), (uint8_t)IT_EDRINK);
  mockForceRandom(99);  // v4.8: el Cebo, el ultimo del tramo (con la cola llena va derecho a la mochila)
  p.addSteps(FIND_MIN_STEPS + 99, DIA + 6);
  CHECK_EQ(p.items[IT_LURE], (uint8_t)1);
  while (p.giftCount()) p.openGift();  // al abrirlo, el segundo amuleto se vuelve baya
  CHECK_EQ(p.items[IT_CHARM], (uint8_t)1);
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)2);
  CHECK_EQ(p.items[IT_CAKE], (uint8_t)1);
  CHECK_EQ(p.items[IT_CARBOS], (uint8_t)1);
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)(REVIVE_START + 1));
  uint8_t berries = 0;
  for (uint8_t c = IT_BERRY_R; c <= IT_BERRY_O; c++) berries += p.items[c];
  CHECK_EQ(berries, (uint8_t)1);  // una baya de color llegada envuelta se abre como los demas objetos
  CHECK_EQ(p.items[IT_EDRINK], (uint8_t)1);
}

TEST(steps, las_tres_vitaminas_salen_con_el_azar_real) {
  Pet p;
  makeWalker(p);
  for (uint32_t d = 0; d < 60; d++) p.addSteps(6000, DIA + d);
  CHECK(p.items[IT_PROTEIN] > 0);
  CHECK(p.items[IT_IRON] > 0);
  CHECK(p.items[IT_CARBOS] > 0);
}

// v4.8: el Cebo sale de lo que se encuentra paseando, ODDS_LURE de cada 100 (tuning.h)
TEST(steps, el_cebo_sale_de_los_hallazgos_a_su_probabilidad) {
  Pet p;
  makeWalker(p);
  mockClearForcedRandom();
  randomSeed(12);
  int finds = 0, lure = 0;
  for (uint32_t d = 0; d < 800; d++) {
    p.addSteps(FINDS_PER_DAY * FIND_MAX_STEPS, DIA + d);  // los hallazgos del dia (y los regalos de las metas)
    for (uint8_t i = 0; i < p.giftCount(); i++) {
      if (p.giftItem(i) == IT_LURE) lure++;
    }
    finds += p.findsToday;  // al azar y los regalos de las metas: todos salen de findItem
    while (p.giftCount()) {
      bool full = false;
      p.openGift(&full);
      if (full) for (uint8_t it = 0; it < IT_COUNT; it++) p.items[it] = 0;
    }
    for (uint8_t it = 0; it < IT_COUNT; it++) p.items[it] = 0;  // la mochila vacia: ningun regalo se queda envuelto
  }
  CHECK(finds > 3500);
  CHECK_RANGE(lure * 100.0 / finds, ODDS_LURE - 1.5, ODDS_LURE + 1.5);
}

TEST(steps, la_mochila_tiene_tope_por_objeto) {
  Pet p;
  makeWalker(p);
  p.items[IT_GOLDEN] = GOLDEN_MAX;
  mockForceRandom(0);
  p.addSteps(800, DIA);
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)GOLDEN_MAX);
  // v1.55: al abrirlo no cabe; se ve lo que es ("mochila llena") y se queda envuelto
  bool full = false;
  CHECK_EQ(p.openGift(&full), (uint8_t)IT_GOLDEN);
  CHECK(full);
  CHECK_EQ(p.giftCount(), (uint8_t)1);
  CHECK_EQ(p.peekFound(&full), (uint8_t)IT_GOLDEN);
  CHECK(full);
  p.items[IT_GOLDEN]--;  // con sitio, ya se abre
  CHECK_EQ(p.openGift(&full), (uint8_t)IT_GOLDEN);
  CHECK(!full);
  CHECK_EQ(p.giftCount(), (uint8_t)0);
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)GOLDEN_MAX);
}

TEST(steps, addSteps_nunca_escribe_en_flash) {
  Pet p;
  makeWalker(p);
  CHECK(!p.savePending());
  mockForceRandom(0);
  p.addSteps(900, DIA);  // con hallazgo
  CHECK(p.savePending());
  CHECK_EQ(savedStepsToday(), (uint32_t)0);
  p.flushSave();
  CHECK_EQ(savedStepsToday(), (uint32_t)900);
}

TEST(items, baya_dorada_y_vitaminas) {
  Pet p;
  makeWalker(p);
  setStats(p, 30, 40, 80);
  p.items[IT_GOLDEN] = 1;
  p.items[IT_PROTEIN] = 1;
  p.items[IT_IRON] = 1;
  p.items[IT_CARBOS] = 1;
  CHECK(p.useItem(IT_GOLDEN));
  CHECK_EQ(p.fullness, (uint8_t)(30 + GOLDEN_FOOD));
  CHECK_EQ(p.joy, (uint8_t)(40 + GOLDEN_JOY));
  CHECK(p.showHeart());
  CHECK_EQ(p.items[IT_GOLDEN], (uint8_t)0);
  CHECK(!p.useItem(IT_GOLDEN));  // ya no queda
  uint8_t a = p.trAtk, d = p.trDef, s = p.trSpe;
  CHECK(p.useItem(IT_PROTEIN));
  CHECK(p.useItem(IT_IRON));
  CHECK(p.useItem(IT_CARBOS));
  CHECK_EQ(p.trAtk, (uint8_t)(a + VITAMIN_TRAIN));
  CHECK_EQ(p.trDef, (uint8_t)(d + VITAMIN_TRAIN));
  CHECK_EQ(p.trSpe, (uint8_t)(s + VITAMIN_TRAIN));
  CHECK_EQ(p.itemCount(), (uint8_t)(REVIVE_START + BALL_START));  // solo quedan los Revivir y las Poke Balls de la partida nueva
}

TEST(items, topes_y_cuando_no_se_pueden_usar) {
  Pet p;
  makeWalker(p);
  p.items[IT_PROTEIN] = 2;
  p.trAtk = 99;
  CHECK(p.useItem(IT_PROTEIN));
  CHECK_EQ(p.trAtk, (uint8_t)100);
  CHECK(!p.canUseItem(IT_PROTEIN));  // entrenamiento al maximo: no se gasta
  CHECK_EQ(p.items[IT_PROTEIN], (uint8_t)1);
  p.items[IT_CHARM] = 1;
  CHECK(!p.useItem(IT_CHARM));  // el amuleto no se usa a mano
  p.items[IT_GOLDEN] = 1;
  p.toggleLight();
  CHECK(!p.useItem(IT_GOLDEN));  // dormido no come
  CHECK(!p.useItem(IT_COUNT));
}

TEST(items, el_amuleto_lo_gasta_el_siguiente_huevo_y_no_el_inicial) {
  // primera partida: el amuleto no se toca al elegir inicial
  mockNvsReset();
  Pet a;
  a.items[IT_CHARM] = 1;
  a.begin();  // newEgg() del inicial
  CHECK(a.awaitingStarter());
  CHECK_EQ(a.items[IT_CHARM], (uint8_t)1);

  Pet p;
  makeWalker(p);
  p.items[IT_CHARM] = 1;
  p.items[IT_EGG] = 1;  // v1.39: el huevo sale de la mochila
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());  // fin de la ceremonia: la casa vacia (v1.41), el amuleto aun sin gastar
  CHECK(p.isVacant());
  CHECK_EQ(p.items[IT_CHARM], (uint8_t)1);
  CHECK(p.hatchFromBag());  // el boton de la casa vacia: huevo nuevo
  CHECK(p.isEgg());
  CHECK(!p.isVacant());
  CHECK_EQ(p.items[IT_EGG], (uint8_t)0);
  CHECK_EQ(p.items[IT_CHARM], (uint8_t)0);

  // x3: 1/16 en vez de 1/48 tras una liberacion, sin racha ni vinculo
  CHECK_EQ(p.shinyOdds(false), 48);
  CHECK_EQ(p.shinyOdds(true), 16);
  p.lastEnd = CER_FAREWELL;  // 1/24 -> 1/8, el suelo de siempre
  CHECK_EQ(p.shinyOdds(true), 8);
  p.streak = 30;             // racha y vinculo a tope: 1/10, y con amuleto el suelo
  p.bond = 100;
  CHECK_EQ(p.shinyOdds(false), 10);
  CHECK_EQ(p.shinyOdds(true), 8);
  // la tirada usa ese denominador: con 0 forzado sale shiny
  p.items[IT_CHARM] = 1;
  mockForceRandom(0);
  p.newEgg();
  mockClearForcedRandom();
  CHECK_EQ(p.items[IT_CHARM], (uint8_t)0);
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK(p.shiny);
}

TEST(items, la_simulacion_de_huevos_no_gasta_el_amuleto) {
  Pet p;
  makeWalker(p);
  p.items[IT_CHARM] = 1;
  for (int i = 0; i < 20; i++) p.pickEggSpecies();  // comando EGGS
  CHECK_EQ(p.items[IT_CHARM], (uint8_t)1);
}

TEST(steps, mochila_y_pasos_sobreviven_a_un_reinicio_y_a_un_huevo_nuevo) {
  Pet a;
  makeWalker(a);
  mockForceRandom(0);
  a.addSteps(1234, DIA);
  a.items[IT_IRON] = 4;
  a.flushSave();

  Pet b;
  b.begin();
  CHECK_EQ(b.stepsToday, (uint32_t)1234);
  CHECK_EQ(b.stepsTotal, (uint32_t)1234);
  CHECK_EQ(b.stepDay, DIA);
  CHECK_EQ(b.findsToday, (uint8_t)1);
  CHECK_EQ(b.giftCount(), (uint8_t)1);  // v1.55: envuelto, tambien tras un reinicio
  CHECK_EQ(b.giftItem(0), (uint8_t)IT_GOLDEN);
  CHECK_EQ(b.items[IT_IRON], (uint8_t)4);
  b.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  b.update(millis());  // huevo nuevo
  CHECK(b.isEgg());
  CHECK_EQ(b.stepsToday, (uint32_t)1234);
  CHECK_EQ(b.items[IT_IRON], (uint8_t)4);
}

TEST(steps, los_restos_sobreviven_a_un_reinicio) {
  Pet a;
  makeWalker(a);
  setStats(a, 80, 50, 80);
  mockForceRandom(400);
  a.addSteps(1234, DIA);  // 12 puntos de felicidad y 34 pasos de resto
  CHECK_EQ(a.joy, (uint8_t)62);
  a.flushSave();
  Pet b;
  b.begin();
  b.addSteps(66, DIA);    // 34 + 66 = otro punto
  CHECK_EQ(b.joy, (uint8_t)63);
  CHECK_EQ(b.stepJoyToday, (uint8_t)13);
}

TEST(steps, un_guardado_antiguo_carga_con_todo_a_cero) {
  Pet a;
  makePet(a, 4);  // guardado de la v1.19: sin claves de pasos
  Pet b;
  b.begin();
  CHECK_EQ(b.stepsToday, (uint32_t)0);
  CHECK_EQ(b.stepsTotal, (uint32_t)0);
  CHECK_EQ(b.itemCount(), (uint8_t)(REVIVE_START + BALL_START));  // nada mas que los Revivir (v1.59) y las Poke Balls (v2.2)
}

// ---------------------------------------------------------------- Revivir (v1.59)
TEST(revive, una_partida_nueva_empieza_con_tres) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)REVIVE_START);
  Pet b;  // un reinicio no da mas
  b.begin();
  CHECK_EQ(b.items[IT_REVIVE], (uint8_t)REVIVE_START);
}

TEST(revive, un_guardado_de_antes_recibe_tres_una_vez) {
  Pet a;
  makePet(a, 4);
  {
    Preferences raw;  // como lo dejaba la v1.58: sin "rvg" y la mochila de 8
    raw.begin("tamapoke");
    raw.remove("rvg");
    uint8_t eight[8] = { 2, 0, 0, 0, 0, 1, 0, 3 };
    raw.putBytes("bpack", eight, sizeof(eight));
  }
  Pet b;
  b.begin();
  CHECK_EQ(b.items[IT_GOLDEN], (uint8_t)2);
  CHECK_EQ(b.items[IT_CAKE], (uint8_t)3);
  CHECK_EQ(b.items[IT_REVIVE], (uint8_t)REVIVE_START);
  b.flushSave();
  Pet c;  // el siguiente arranque ya no los da
  c.begin();
  CHECK_EQ(c.items[IT_REVIVE], (uint8_t)REVIVE_START);
}

TEST(revive, el_regalo_de_la_actualizacion_respeta_el_tope) {
  Pet a;
  makePet(a, 4);
  {
    Preferences raw;
    raw.begin("tamapoke");
    raw.remove("rvg");
    uint8_t nine[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 8 };
    raw.putBytes("bpack", nine, sizeof(nine));
  }
  Pet b;
  b.begin();
  CHECK_EQ(b.items[IT_REVIVE], (uint8_t)ITEM_MAX);
}

TEST(revive, no_se_usa_a_mano) {
  Pet p;
  makePet(p, 4);
  CHECK(p.items[IT_REVIVE] > 0);
  CHECK(!p.canUseItem(IT_REVIVE));
  CHECK(!p.useItem(IT_REVIVE));
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)REVIVE_START);
}

TEST(revive, se_puede_regalar_y_abrir) {
  Pet p;
  makePet(p, 4);
  CHECK(p.addGift(IT_REVIVE));
  CHECK_EQ(p.openGift(), (uint8_t)IT_REVIVE);
  CHECK_EQ(p.items[IT_REVIVE], (uint8_t)(REVIVE_START + 1));
}

TEST(care, el_tope_diario_de_vinculo_vuelve_a_cero_a_medianoche) {
  Pet p;
  makeWalker(p);
  for (int i = 0; i < 20; i++) p.play();
  CHECK_EQ(p.bond, (uint8_t)(BOND_DAY_CAP + BOND_CARE_DAY));  // tope + primer cuidado del dia
  p.setClock((DIA + 1) * 86400 + 3600);
  p.addSteps(1000, DIA + 1);  // +1 de vinculo caminando, sin cuidado previo hoy
  CHECK_EQ(p.bond, (uint8_t)(BOND_DAY_CAP + BOND_CARE_DAY + 1));
}

// v1.22: mimar no llena el tope del dia a toques; da vinculo cada PET_BOND_COOLDOWN_MS
TEST(care, mimar_da_vinculo_con_enfriamiento) {
  Pet p;
  makePet(p, 4);
  p.joy = 20;
  mockAdvanceMillis(1000);
  for (int i = 0; i < 10; i++) p.caress();
  CHECK_EQ(p.bond, (uint8_t)1);  // diez toques seguidos: uno solo cuenta
  CHECK_EQ(p.joy, (uint8_t)(20 + 10 * CARESS_JOY > 100 ? 100 : 20 + 10 * CARESS_JOY));  // la felicidad si sube con cada toque (tope 100)
  mockAdvanceMillis(PET_BOND_COOLDOWN_MS - 1);
  p.caress();
  CHECK_EQ(p.bond, (uint8_t)1);
  mockAdvanceMillis(1);
  p.caress();
  CHECK_EQ(p.bond, (uint8_t)2);
}

// v1.22: un +2 a un punto del tope no lo pasa (antes 19 + 2 = 21)
TEST(care, el_tope_de_vinculo_no_se_pasa) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < BOND_DAY_CAP - 1; i++) {  // +1 cada mimo (pasado su enfriamiento): tope - 1
    mockAdvanceMillis(PET_BOND_COOLDOWN_MS + 1);
    p.caress();
  }
  CHECK_EQ(p.bond, (uint8_t)(BOND_DAY_CAP - 1));
  p.play();  // +2
  CHECK_EQ(p.bond, (uint8_t)BOND_DAY_CAP);
}

// v1.22: el vinculo maximo cuesta 5-8 dias aun cuidandolo al maximo cada dia
TEST(care, el_vinculo_maximo_cuesta_mas_de_cinco_dias) {
  Pet p;
  makeWalker(p);
  int dayFull = 0;
  for (int d = 0; d < 12 && !dayFull; d++) {
    p.setClock((DIA + d) * 86400 + 10 * 3600);
    for (int i = 0; i < 30; i++) p.play();  // muchisimo cuidado
    mockAdvanceMillis(PET_BOND_COOLDOWN_MS);
    p.caress();
    if (p.bond >= 100) dayFull = d + 1;
  }
  CHECK_MSG(dayFull >= 5 && dayFull <= 8, "vinculo 100 entre el dia 5 y el 8");
  CHECK_EQ(dayFull, 8);
}

// ---------------------------------------------------------------- metas de 3000 / 6000 / 10000 (v1.25)
TEST(steps, las_tres_metas_saltan_una_vez_al_dia_y_en_orden) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 20, 80);
  mockForceRandom(400);  // hallazgos al azar cada 1200 pasos
  uint8_t lv = 0;
  CHECK_EQ(p.level(), (uint16_t)1);
  p.addSteps(3000, DIA);
  CHECK_EQ(p.goalTierOn(DIA), (uint8_t)1);
  CHECK_EQ(p.takeGoalBanner(&lv), (uint8_t)1);
  CHECK_EQ(lv, (uint8_t)1);
  CHECK_EQ(p.level(), (uint16_t)2);  // v1.36: +1 nivel
  CHECK_EQ(p.streak, (uint16_t)1);
  uint8_t joy = p.joy, bond = p.bond, bonus = p.bonusFindsToday;
  p.addSteps(2999, DIA);
  CHECK_EQ(p.goalTierOn(DIA), (uint8_t)1);
  CHECK_EQ(p.takeGoalBanner(), (uint8_t)0);
  CHECK_EQ(p.level(), (uint16_t)2);
  p.addSteps(1, DIA);  // 6000
  CHECK_EQ(p.goalTierOn(DIA), (uint8_t)2);
  CHECK_EQ(p.takeGoalBanner(&lv), (uint8_t)2);
  CHECK_EQ(lv, (uint8_t)1);
  CHECK_EQ(p.level(), (uint16_t)3);  // +1 mas
  CHECK_EQ(p.bonusFindsToday, (uint8_t)(bonus + 1));
  CHECK_MSG(p.joy >= joy + GOAL2_JOY, "la meta de 6000 da felicidad");
  CHECK_MSG(p.bond >= bond + GOAL2_BOND, "y vinculo");
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)0);
  bonus = p.bonusFindsToday;
  p.addSteps(4000, DIA);  // 10000
  CHECK_EQ(p.goalTierOn(DIA), (uint8_t)3);
  CHECK_EQ(p.takeGoalBanner(&lv), (uint8_t)3);
  CHECK_EQ(lv, (uint8_t)2);
  CHECK_EQ(p.level(), (uint16_t)5);  // +2: la de 10000 ya no da Caramelo Raro
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)0);
  CHECK_EQ(p.bonusFindsToday, bonus);  // ni un regalo en la mochila
  CHECK_EQ(p.medalValue(MD_MARATHON), (uint32_t)1);  // v3.4: un dia de 10000 pasos (medalla del jugador)
  CHECK_EQ(p.streak, (uint16_t)1);  // la racha solo la cuenta la primera
  p.addSteps(5000, DIA);
  CHECK_EQ(p.takeGoalBanner(), (uint8_t)0);  // ninguna se repite el mismo dia
  CHECK_EQ(p.level(), (uint16_t)5);
  // al dia siguiente, otra vez las tres; la medalla no se cuenta dos veces
  p.setClock((DIA + 1) * 86400 + 3600);
  p.addSteps(10000, DIA + 1);
  CHECK_EQ(p.takeGoalBanner(&lv), (uint8_t)3);  // cruzadas de golpe: el banner muestra la mas alta
  CHECK_EQ(lv, (uint8_t)4);                     // y los niveles de las tres
  CHECK_EQ(p.level(), (uint16_t)9);
  CHECK_EQ(p.goalTierOn(DIA + 1), (uint8_t)3);
  CHECK_EQ(p.goalTierOn(DIA), (uint8_t)0);
  CHECK_EQ(p.bonusFindsToday, (uint8_t)(STEP_GOAL_TIERS - 1));  // los regalos de 3000 y 6000
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)0);
  CHECK_EQ(p.streak, (uint16_t)2);
  CHECK_EQ(p.medalValue(MD_MARATHON), (uint32_t)2);  // otro dia, otro (una vez por dia)
}

// v1.36: la barra conserva lo que llevaba y la edad no cambia
TEST(steps, los_niveles_de_las_metas_no_tiran_el_progreso_ni_envejecen) {
  Pet p;
  makeWalker(p);
  p.growMin = levelStart(31) + 44;  // nivel 31 a medio camino (89 min)
  uint32_t age = p.ageMinutes;
  p.addSteps(3000, DIA);
  CHECK_EQ(p.level(), (uint16_t)32);
  CHECK_EQ(p.levelMinutesInto(), (uint16_t)(44 * levelCost(32) / levelCost(31)));
  CHECK_EQ(p.ageMinutes, age);
}

TEST(steps, los_niveles_de_las_metas_se_paran_en_el_tope) {
  Pet p;
  makeWalker(p);
  p.setLevel(LEVEL_MAX - 1);
  uint8_t lv = 0;
  p.addSteps(10000, DIA);  // +4, pero solo queda 1
  CHECK_EQ(p.level(), (uint16_t)LEVEL_MAX);
  CHECK_EQ(p.takeGoalBanner(&lv), (uint8_t)3);
  CHECK_EQ(lv, (uint8_t)1);
}

// el nivel 10 de una meta cuenta para la medalla del jugador al momento, no en el siguiente minuto
TEST(steps, un_nivel_de_meta_cuenta_para_la_medalla_de_nivel) {
  Pet p;
  makeWalker(p);
  p.setLevel(9);
  uint32_t before = p.medalValue(MD_LV10);
  p.addSteps(3000, DIA);
  CHECK_EQ(p.level(), (uint16_t)10);
  CHECK(p.counted & PMB_LV10);
  CHECK_EQ(p.medalValue(MD_LV10), before + 1);
}

TEST(steps, el_vinculo_de_las_metas_va_fuera_del_tope_diario) {
  Pet p;
  makeWalker(p);
  for (int i = 0; i < 20; i++) p.play();  // tope del dia lleno
  uint8_t bond = p.bond;
  mockForceRandom(400);
  p.addSteps(6000, DIA);  // la de 3000 (ya cuidado hoy: sin +4) y la de 6000
  CHECK_EQ(p.bond, (uint8_t)(bond + GOAL2_BOND));
  p.addSteps(4000, DIA);
  CHECK_EQ(p.bond, (uint8_t)(bond + GOAL2_BOND + GOAL3_BOND));
}

TEST(steps, dormido_las_metas_marcan_el_dia_sin_premio) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  p.toggleLight();  // a dormir
  uint16_t lvBefore = p.level();
  uint8_t lv = 9;
  p.addSteps(10000, DIA);
  CHECK_EQ(p.goalTierOn(DIA), (uint8_t)3);
  CHECK_EQ(p.takeGoalBanner(&lv), (uint8_t)3);
  CHECK_EQ(lv, (uint8_t)0);                 // v1.36: dormido, sin niveles...
  CHECK_EQ(p.level(), lvBefore);
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)0);
  CHECK_EQ(p.medalValue(MD_MARATHON), (uint32_t)1);  // v3.4: el dia de 10000 pasos es del jugador (dormido tambien)
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.streak, (uint16_t)1);  // la racha si: es el dia del jugador
}

TEST(items, el_caramelo_raro_sube_un_nivel_y_abre_la_evolucion) {
  Pet p;
  makePet(p, 4);  // Charmander: evoluciona a Charmeleon a nivel 16
  setStats(p, 80, 80, 80);
  p.growMin = levelStart(15) + 40;  // nivel 15 (57 min), a dos tercios del 16
  uint32_t age = p.ageMinutes;
  CHECK_EQ(p.level(), (uint16_t)15);
  CHECK(!p.canEvolveNow());
  CHECK(!p.canUseItem(IT_RARECANDY));  // no hay
  p.items[IT_RARECANDY] = 2;
  CHECK(p.useItem(IT_RARECANDY));
  CHECK_EQ(p.level(), (uint16_t)(15 + RARE_CANDY_LEVELS));
  CHECK_EQ(p.levelMinutesInto(), (uint16_t)(40 * levelCost(16) / levelCost(15)));  // la barra conserva lo que llevaba
  CHECK_EQ(p.ageMinutes, age);  // v1.35: no envejece
  CHECK(p.canEvolveNow());
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)1);
  p.toggleLight();
  CHECK(!p.useItem(IT_RARECANDY));  // dormido no
  p.toggleLight();
  p.counted &= (uint8_t)~PMB_LV10;  // v3.4: cuenta para la medalla del jugador al cruzar el 10
  p.growMin = levelStart(9) + 19;  // nivel 9
  CHECK(p.useItem(IT_RARECANDY));
  CHECK_EQ(p.level(), (uint16_t)10);
  CHECK(p.counted & PMB_LV10);
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)0);
  // en el tope (LEVEL_MAX = 100) no se puede gastar un Caramelo Raro
  p.setLevel(LEVEL_MAX);
  p.items[IT_RARECANDY] = 1;
  CHECK(!p.canUseItem(IT_RARECANDY));
  CHECK(!p.useItem(IT_RARECANDY));
  CHECK_EQ(p.items[IT_RARECANDY], (uint8_t)1);
}

TEST(save, metas_y_caramelo_sobreviven_y_un_guardado_de_la_v124_migra) {
  Pet p;
  makeWalker(p);
  mockForceRandom(400);
  p.addSteps(6000, DIA);
  p.items[IT_RARECANDY] = 3;
  p.flushSave();
  Pet b;
  b.begin();
  CHECK_EQ(b.goalTierOn(DIA), (uint8_t)2);
  CHECK_EQ(b.bonusFindsToday, p.bonusFindsToday);
  CHECK_EQ(b.items[IT_RARECANDY], (uint8_t)3);

  // v1.24: una sola meta (goalD) y una mochila de 5 objetos
  {
    Preferences raw;
    raw.begin("tamapoke", false);
    raw.remove("goalN");
    raw.remove("fndB");
    uint8_t old[5] = { 2, 1, 0, 3, 1 };
    raw.putBytes("bpack", old, sizeof(old));
    raw.end();
  }
  Pet c;
  c.begin();
  CHECK_EQ(c.goalTierOn(DIA), (uint8_t)1);  // tenia la meta: cuenta como la primera
  CHECK_EQ(c.bonusFindsToday, (uint8_t)0);
  CHECK_EQ(c.items[IT_GOLDEN], (uint8_t)2);
  CHECK_EQ(c.items[IT_CHARM], (uint8_t)1);
  CHECK_EQ(c.items[IT_RARECANDY], (uint8_t)0);
  c.addSteps(1, DIA);  // 6001: la de 3000 no se repite, la de 6000 ya estaba cruzada
  CHECK_EQ(c.goalTierOn(DIA), (uint8_t)2);
  CHECK_EQ(c.takeGoalBanner(), (uint8_t)2);
}

// ---------------------------------------------------------------- trucos del IMU (Tarea 2)
TEST(imu, agitarlo_dormido_lo_despierta_de_mal_humor) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  p.toggleLight();
  uint16_t streak = p.streak;
  p.wakeGrumpy();
  CHECK(!p.sleeping);
  CHECK_EQ(p.joy, (uint8_t)(50 - GRUMPY_JOY));
  CHECK_EQ(p.emote(), (uint8_t)EMOTE_ANGRY);
  CHECK_EQ(p.streak, streak);  // sin credito de cuidado
  mockAdvanceMillis(EMOTE_MS + 1);
  CHECK_EQ(p.emote(), (uint8_t)EMOTE_NONE);
  // otra vez antes de 60 s: no resta mas
  p.sleepDeferred();
  p.wakeGrumpy();
  CHECK_EQ(p.joy, (uint8_t)(50 - GRUMPY_JOY));
  mockAdvanceMillis(GRUMPY_COOLDOWN_MS);
  p.sleepDeferred();
  p.wakeGrumpy();
  CHECK_EQ(p.joy, (uint8_t)(50 - 2 * GRUMPY_JOY));
  p.wakeGrumpy();  // ya despierto: nada
  CHECK_EQ(p.joy, (uint8_t)(50 - 2 * GRUMPY_JOY));
}

TEST(imu, tres_sacudidas_en_dos_minutos_marean_y_restan) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  p.shaken();
  CHECK_EQ(p.emote(), (uint8_t)EMOTE_DIZZY);
  mockAdvanceMillis(30000);
  p.shaken();
  CHECK_EQ(p.joy, (uint8_t)50);
  mockAdvanceMillis(30000);
  p.shaken();
  CHECK_EQ(p.joy, (uint8_t)(50 - DIZZY_JOY));
  for (int i = 0; i < 6; i++) { mockAdvanceMillis(20000); p.shaken(); }
  CHECK_MSG(p.joy == 50 - DIZZY_JOY, "como mucho una vez cada 10 minutos");
  mockAdvanceMillis(DIZZY_COOLDOWN_MS);
  p.shaken(); p.shaken(); p.shaken();
  CHECK_EQ(p.joy, (uint8_t)(50 - 2 * DIZZY_JOY));
}

TEST(imu, sacudidas_espaciadas_no_restan) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  for (int i = 0; i < 6; i++) { p.shaken(); mockAdvanceMillis(70000); }
  CHECK_EQ(p.joy, (uint8_t)50);
}

TEST(imu, el_huevo_se_tambalea) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(4);
  p.shaken();
  CHECK_EQ(p.emote(), (uint8_t)EMOTE_WOBBLE);
  CHECK(p.isEgg());
}

TEST(imu, boca_abajo_lo_duerme_sin_guardar_al_momento) {
  Pet p;
  makeWalker(p);
  p.flushSave();
  p.sleepDeferred();
  CHECK(p.sleeping);
  CHECK(p.savePending());
  Pet b;
  b.begin();
  CHECK_MSG(!b.sleeping, "no escribe en flash hasta flushSave()");
  p.flushSave();
  Pet c;
  c.begin();
  CHECK(c.sleeping);
}

TEST(imu, nada_de_esto_en_una_ceremonia) {
  Pet p;
  makeWalker(p);
  setStats(p, 80, 50, 80);
  p.release();
  p.shaken();
  p.sleepDeferred();
  CHECK(!p.sleeping);
  CHECK_EQ(p.emote(), (uint8_t)EMOTE_NONE);
  CHECK_EQ(p.joy, (uint8_t)50);
}

// ---------------------------------------------------------------- la noche (v1.63)

// minutos en vivo con el reloj andando (en el sketch, el loop pone lastSeenEpoch cada 30 s)
static void liveMinutes(Pet &p, uint32_t minutes) {
  for (uint32_t i = 0; i < minutes; i++) {
    p.lastSeenEpoch += 60;
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

TEST(night, tiene_sueno_desde_las_22) {
  Pet p;
  makePet(p, 4);
  CHECK_MSG(!p.sleepy(), "sin reloj no hay noche");
  p.lastSeenEpoch = at(21, 59);
  CHECK(!p.sleepy());
  p.lastSeenEpoch = at(22, 0);
  CHECK(p.sleepy());
  p.lastSeenEpoch = at(WAKE_HOUR - 1, 59);
  CHECK(p.sleepy());
  p.lastSeenEpoch = at(WAKE_HOUR, 0);
  CHECK(!p.sleepy());
  p.lastSeenEpoch = at(22, 30);
  p.toggleLight();
  CHECK_MSG(!p.sleepy(), "dormido no tiene sueño: duerme");
}

TEST(night, a_las_23_se_duerme_solo_sin_vinculo) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.bond = 20;
  p.lastSeenEpoch = at(22, 57);
  liveMinutes(p, 2);  // 22:59
  CHECK(!p.sleeping);
  liveMinutes(p, 1);  // 23:00
  CHECK(p.sleeping);
  CHECK(p.nightSlept());
  CHECK_EQ(p.bond, (uint8_t)20);
  CHECK(p.savePending());
}

TEST(night, con_un_juego_abierto_espera_a_que_acabe) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.lastSeenEpoch = at(22, 58);
  liveMinutes(p, 1);
  p.nightHold = true;
  liveMinutes(p, 5);  // 23:04, jugando
  CHECK(!p.sleeping);
  p.nightHold = false;
  liveMinutes(p, 1);
  CHECK_MSG(p.sleeping, "al acabar el juego se duerme ya, sin esperar otra media hora");
}

TEST(night, despertado_de_noche_se_vuelve_a_dormir_a_la_media_hora) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.lastSeenEpoch = at(1, 0);
  p.toggleLight();
  CHECK(p.sleeping);
  p.toggleLight();  // lo despiertas a la 1
  CHECK(!p.sleeping);
  liveMinutes(p, NIGHT_RESLEEP_MIN - 1);
  CHECK(!p.sleeping);
  liveMinutes(p, 1);
  CHECK(p.sleeping);
  // agitarlo tambien lo despierta, y tambien vuelve a dormirse
  p.wakeGrumpy();
  CHECK(!p.sleeping);
  liveMinutes(p, NIGHT_RESLEEP_MIN);
  CHECK(p.sleeping);
}

TEST(night, de_dia_despierto_no_se_duerme) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100);
  p.lastSeenEpoch = at(8, 0);
  liveMinutes(p, 13 * 60);  // hasta las 21:00
  CHECK(!p.sleeping);
  Pet q;
  makePet(q, 4);
  setStats(q, 100, 100, 100);
  liveMinutes(q, 600);  // sin reloj (lastSeenEpoch 0 hasta que el loop lo pone): nada
  CHECK(!q.sleeping);
}

TEST(night, acostarlo_con_sueno_da_vinculo_una_vez_por_noche) {
  Pet p;
  makePet(p, 4);
  p.bond = 20;
  p.lastSeenEpoch = at(21, 0);
  p.toggleLight();
  CHECK_MSG(p.nightSlept(), "desde las 20 cuenta como dormir de noche");
  CHECK_MSG(p.bond == 20, "antes de las 22 no tiene sueño: sin vinculo");
  p.toggleLight();
  p.lastSeenEpoch = at(22, 30);
  p.toggleLight();
  CHECK_EQ(p.bond, (uint8_t)(20 + BED_BOND));
  p.toggleLight();
  p.lastSeenEpoch = at(2, 0, 1001);  // la misma noche, de madrugada
  p.toggleLight();
  CHECK_EQ(p.bond, (uint8_t)(20 + BED_BOND));
  p.toggleLight();
  p.lastSeenEpoch = at(22, 30, 1001);  // la noche siguiente
  p.sleepDeferred();                   // boca abajo tambien cuenta
  CHECK_EQ(p.bond, (uint8_t)(20 + 2 * BED_BOND));
}

TEST(night, el_vinculo_de_acostarlo_no_gasta_el_tope_diario) {
  Pet p;
  makePet(p, 4);
  p.bond = 20;
  p.lastSeenEpoch = at(22, 30);
  p.toggleLight();
  p.toggleLight();
  uint8_t b = p.bond;
  p.caress();  // un mimo sigue dando vinculo
  CHECK(p.bond > b);
}

TEST(night, por_la_manana_se_despierta_solo_y_suena) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = at(23, 30);
  p.toggleLight();
  p.lastSeenEpoch = at(WAKE_HOUR - 1, 58, 1001);
  liveMinutes(p, 1);  // WAKE_HOUR - 1:59
  CHECK(p.sleeping);
  CHECK(!p.morningWake);
  liveMinutes(p, 1);  // WAKE_HOUR:00
  CHECK(!p.sleeping);
  CHECK(!p.nightSlept());
  CHECK(p.morningWake);
  CHECK(p.savePending());
}

TEST(night, acostado_a_las_21_sigue_dormido_hasta_las_WAKE_HOUR) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = at(20, 0);
  p.toggleLight();
  CHECK(p.nightSlept());
  liveMinutes(p, 1);  // 20:01: antes se despertaba aqui, solo
  CHECK(p.sleeping);
  liveMinutes(p, (24 - 20 + WAKE_HOUR) * 60 - 2);  // WAKE_HOUR - 1:59
  CHECK(p.sleeping);
  CHECK(!p.morningWake);
  liveMinutes(p, 1);  // WAKE_HOUR:00
  CHECK(!p.sleeping);
  CHECK(p.morningWake);
  Pet q;  // a las 21:30, igual
  makePet(q, 4);
  q.lastSeenEpoch = at(21, 30);
  q.toggleLight();
  liveMinutes(q, 60);
  CHECK(q.sleeping);
}

TEST(night, una_siesta_de_tarde_no_se_despierta_sola) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = at(15, 0);
  p.toggleLight();
  CHECK(!p.nightSlept());
  liveMinutes(p, 120);
  CHECK(p.sleeping);
}

TEST(night, una_siesta_que_llega_a_la_noche_amanece_a_las_WAKE_HOUR) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = at(18, 0);
  p.toggleLight();
  liveMinutes(p, (24 - 18 + WAKE_HOUR) * 60);  // hasta las WAKE_HOUR
  CHECK(!p.sleeping);
  CHECK(p.morningWake);
}

TEST(night, dormido_de_noche_amanece_con_todo_a_50_o_mas) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 20);
  p.lastSeenEpoch = at(22, 59);
  liveMinutes(p, 1);  // 23:00, se duerme solo
  CHECK(p.sleeping);
  liveMinutes(p, 9 * 60 - 1);  // 07:59
  CHECK(p.sleeping);
  CHECK(p.fullness >= NIGHT_FOOD_FLOOR);
  CHECK(p.joy >= NIGHT_JOY_FLOOR);
  CHECK_EQ(p.energy, (uint8_t)100);
  CHECK_EQ(p.poops, (uint8_t)0);
  // y a la mitad de una siesta: en 2 h la comida baja 1 cada NIGHT_FOOD_JOY_EVERY min de noche y 1 cada NAP_FOOD_JOY_EVERY en una siesta de dia
  Pet q;
  makePet(q, 4);
  setStats(q, 100, 100, 100);
  q.lastSeenEpoch = at(23, 0);
  q.toggleLight();
  liveMinutes(q, 2 * 60);
  CHECK_EQ(q.fullness, (uint8_t)(100 - 120 / NIGHT_FOOD_JOY_EVERY));
  Pet n;
  makePet(n, 4);
  setStats(n, 100, 100, 100);
  n.lastSeenEpoch = at(13, 0);
  n.toggleLight();
  liveMinutes(n, 2 * 60);
  CHECK_EQ(n.fullness, (uint8_t)(100 - 120 / NAP_FOOD_JOY_EVERY));
}

TEST(night, por_debajo_del_suelo_no_baja_mas) {
  Pet p;
  makePet(p, 4);
  setStats(p, 40, 30, 100);
  p.lastSeenEpoch = at(23, 0);
  p.toggleLight();
  liveMinutes(p, 6 * 60);
  CHECK_EQ(p.fullness, (uint8_t)40);
  CHECK_EQ(p.joy, (uint8_t)30);
}

// fija a proposito una promesa del juego (README): acostado bien cuidado, amanece con todo a 50 o mas.
// Si falla tras tocar tuning.h (FOOD_DRAIN, JOY_DRAIN, los suelos de la noche...), el cambio la rompe.
TEST(night, apagado_toda_la_noche_duerme_y_amanece) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 50);
  p.setClock(at(22, 50));
  p.syncClock(at(WAKE_HOUR, 5, 1001));  // apagada de 22:50 a WAKE_HOUR:05
  CHECK_MSG(!p.sleeping, "a las WAKE_HOUR se desperto");
  CHECK_MSG(!p.morningWake, "apagada no suena");
  CHECK_MSG(p.energy >= 90, "durmio toda la noche (la energia volvio)");
  CHECK(p.fullness >= 30);  // 50 de noche, y 5 min despierto
  CHECK(p.joy >= 40);
}

TEST(night, la_noche_sobrevive_a_un_reinicio) {
  Pet p;
  makePet(p, 4);
  p.lastSeenEpoch = at(22, 30);
  p.toggleLight();  // guarda
  Pet q;
  q.begin();
  CHECK(q.sleeping);
  CHECK(q.nightSlept());
  CHECK_EQ(q.bedNightId(), Pet::nightId(at(22, 30)));
  q.lastSeenEpoch = at(23, 0);
  q.toggleLight();
  q.toggleLight();
  CHECK_MSG(q.bond == p.bond, "tras reiniciar, la misma noche no da otra vez");
}

TEST(night, huevo_ni_ceremonia_ni_moribundo) {
  mockNvsReset();
  Pet e;
  e.begin();
  e.chooseStarter(4);
  e.lastSeenEpoch = at(22, 59);
  liveMinutes(e, 1);
  CHECK(!e.sleeping);
  CHECK(!e.sleepy());
  Pet p;
  makePet(p, 4);
  p.startDying();
  p.lastSeenEpoch = at(22, 59);
  CHECK(!p.sleepy());
  liveMinutes(p, 1);
  CHECK(!p.sleeping);
}

// ---------------------------------------------------------------- combate de practica (Tarea 3a)
TEST(battle, solo_combate_nacido_dormido_o_despierto) {
  mockNvsReset();
  Pet egg;
  egg.begin();
  CHECK(!egg.canBattle());  // huevo (y eligiendo inicial)
  egg.chooseStarter(4);
  CHECK(!egg.canBattle());
  Pet p;
  makePet(p, 4);
  CHECK(p.canBattle());
  p.toggleLight();
  CHECK(p.canBattle());  // v3.12: dormido tambien
  p.toggleLight();
  p.release();
  CHECK(!p.canBattle());
}

// la felicidad del final de un estadio (la del antiguo combate de practica): perdido, sin premio del jefe
static uint8_t stageJoy(Pet &p) { return p.stageDone(0, false, nullptr, 0).joy; }

TEST(battle, el_estadio_da_felicidad_una_vez_por_hora) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 50, 80);
  CHECK(p.practiceRewardReady());
  CHECK_EQ(stageJoy(p), (uint8_t)PRACTICE_JOY);
  CHECK_EQ(p.joy, (uint8_t)(50 + PRACTICE_JOY));
  CHECK(!p.practiceRewardReady());
  mockAdvanceMillis(PRACTICE_EVERY_MS - 1000);
  CHECK_EQ(stageJoy(p), (uint8_t)0);  // otro dentro de la hora: sin premio
  CHECK_EQ(p.joy, (uint8_t)(50 + PRACTICE_JOY));
  mockAdvanceMillis(1000);
  CHECK_EQ(stageJoy(p), (uint8_t)PRACTICE_JOY);
  CHECK_EQ(p.joy, (uint8_t)(50 + 2 * PRACTICE_JOY));
  p.joy = 99;
  mockAdvanceMillis(PRACTICE_EVERY_MS);
  CHECK_EQ(stageJoy(p), (uint8_t)1);  // tope de 100: dice lo que de verdad dio
  CHECK_EQ(p.joy, (uint8_t)100);
}

TEST(battle, el_estadio_no_toca_energia_ni_comida) {
  Pet p;
  makePet(p, 25);
  setStats(p, 60, 50, 40);
  stageJoy(p);
  CHECK_EQ(p.fullness, (uint8_t)60);
  CHECK_EQ(p.energy, (uint8_t)40);
}

// ---------------------------------------------------------------- efectos (v1.30, fx.h)
// El bicho ya no cronometra ni hace sonar sus celebraciones: deja pendientes que la UI recoge
// y ensena cuando se pueden ver. Asi una medalla ganada con la pantalla apagada no caduca.
// v3.4: la medalla del jugador queda pendiente (takeMedalNews) y el bicho no la hace sonar
TEST(fx_pet, la_medalla_se_recoge_una_vez_y_el_bicho_no_la_hace_sonar) {
  Pet p;
  makePet(p, 4);
  mockSfxReset();
  p.dbgMedalCount(MD_EVOLVE, (uint16_t)MEDAL_T[MD_EVOLVE][0]);  // el Bronce de Evolucion
  CHECK_EQ(p.medalTierPaid(MD_EVOLVE), (uint8_t)MTIER_BRONZE);
  CHECK_EQ(mockSfxCount(SFX_MEDAL), 0);  // suena al verse el banner, no al ganarla
  mockAdvanceMillis(60UL * 60 * 1000);   // una hora despues sigue pendiente
  MedalNews n;
  CHECK(p.takeMedalNews(&n));
  CHECK_EQ(n.medal, (uint8_t)MD_EVOLVE);
  CHECK(!p.takeMedalNews(&n));
}

TEST(fx_pet, subir_de_nivel_no_suena_en_el_bicho) {
  Pet p;
  makePet(p, 4);
  mockSfxReset();
  uint16_t lv = p.level();
  advance(p, levelCost(lv));
  CHECK_EQ(p.level(), (uint16_t)(lv + 1));
  CHECK_EQ(mockSfxCount(SFX_LEVEL), 0);  // la UI lo detecta y suena SFX_LEVELUP
  CHECK_EQ(mockSfxTotal(), 0);
}

TEST(fx_pet, la_eclosion_no_suena_en_el_bicho) {
  Pet p;
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  mockSfxReset();
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK(!p.isEgg());
  CHECK_EQ(mockSfxCount(SFX_HATCH), 0);  // suena en el destello de la animacion (UI)
}

TEST(fx_pet, el_hito_de_racha_queda_pendiente_hasta_recogerlo) {
  Pet p;
  makePet(p, 4);
  for (uint32_t d = 200; d < 207; d++) {
    p.setClock(d * 86400);
    p.caress();
  }
  CHECK_EQ(p.streak, (uint16_t)7);
  CHECK_EQ(p.takeMilestone(), (uint16_t)7);  // el de 3 dias se piso con el de 7: se ve el ultimo
  CHECK_EQ(p.takeMilestone(), (uint16_t)0);
}

TEST(fx_pet, las_estadisticas_a_un_nivel_cuadran_con_las_de_ahora) {
  Pet p;
  makePet(p, 4);
  p.setLevel(13);
  uint16_t lv = p.level();
  CHECK_EQ(p.statAt(0, lv), p.atkStat());
  CHECK_EQ(p.statAt(1, lv), p.defStat());
  CHECK_EQ(p.statAt(2, lv), p.speStat());
  for (uint8_t w = 0; w < 3; w++) CHECK(p.statAt(w, lv + 6) > p.statAt(w, lv));  // 6 niveles mas: sube
  Pet egg;
  mockNvsReset();
  egg.begin();
  CHECK_EQ(egg.statAt(0, 10), (uint16_t)0);
}

// =========================================================================
// Evoluciones ramificadas y huevo especial de Shedinja (Lv 20)
// =========================================================================

TEST(evopick, carrusel_paso_e_inicio_en_primera_no_registrada) {
  CHECK_EQ(evoPickStep(0, -1, 5), (uint8_t)0);
  CHECK_EQ(evoPickStep(0, 1, 5), (uint8_t)1);
  CHECK_EQ(evoPickStep(4, 1, 5), (uint8_t)4);
  CHECK_EQ(evoPickStep(4, -1, 5), (uint8_t)3);
  bool r1[] = { true, true, false, false, true };
  CHECK_EQ(evoPickInitial(r1, 5), (uint8_t)2);
  bool r2[] = { true, true, true };
  CHECK_EQ(evoPickInitial(r2, 3), (uint8_t)0);
}

TEST(evolve, todas_las_ramas_permiten_elegir_destino_y_rechazan_invalidos) {
  for (uint8_t b = 0; b < EVO_BRANCH_COUNT; b++) {
    int16_t src = EVO_BRANCH_TBL[b].from;
    CHECK(dexHasBranches(src));
    for (uint8_t j = 0; j < EVO_BRANCH_TBL[b].count; j++) {
      int16_t dst = EVO_BRANCH_TBL[b].to[j];
      Pet p;
      makePet(p, src);
      p.setLevel(DEX_TBL[src].evolveLevel);
      setStats(p, 80, 80, 80);
      CHECK(p.canEvolveNow());
      // destino invalido: no evoluciona
      p.evolve(1);
      CHECK_EQ(p.speciesId, src);
      // destino elegido: evoluciona exactamente a esa rama
      p.evolve(dst);
      CHECK_EQ(p.speciesId, dst);
      CHECK(p.isRegistered(dst));
    }
  }
}

TEST(evolve, lineHasUnregistered_recorre_ramas_y_shedinja) {
  auto reg = [](Pet &p, int16_t d) { p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7)); };
  Pet p;
  makePet(p, 265);  // Wurmple
  CHECK(p.lineHasUnregistered(265));
  reg(p, 266);  // Silcoon
  reg(p, 267);  // Beautifly
  CHECK(p.lineHasUnregistered(265));  // faltan Cascoon y Dustox
  reg(p, 268);  // Cascoon
  CHECK(p.lineHasUnregistered(265));  // falta Dustox
  reg(p, 269);  // Dustox
  CHECK(!p.lineHasUnregistered(265));

  Pet p2;
  makePet(p2, DEX_NINCADA);
  reg(p2, 291);  // Ninjask
  CHECK(p2.lineHasUnregistered(DEX_NINCADA));  // falta Shedinja
  reg(p2, DEX_SHEDINJA);
  CHECK(!p2.lineHasUnregistered(DEX_NINCADA));
}

TEST(evolve, nincada_da_huevo_de_shedinja_lv20_y_hereda_shiny) {
  Pet p;
  makePet(p, DEX_NINCADA);
  p.shiny = true;
  p.setLevel(20);
  setStats(p, 80, 80, 80);
  uint8_t eggsBefore = p.items[IT_EGG];
  CHECK(!dexHasBranches(DEX_NINCADA));
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)291);  // Ninjask
  CHECK(p.lastEvolveGaveShedinja);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)(eggsBefore + 1));
  CHECK_EQ(p.knownEggs(), (uint8_t)1);
  CHECK_EQ(p.knownEggSpecies(0), (int16_t)DEX_SHEDINJA);
  CHECK(p.knownEggShiny(0));
  CHECK_EQ(p.knownEggOrigin(0), (uint8_t)EGO_SHEDINJA);

  // Al sacar ese huevo al hueco vacio 1: temporizador corto (30 min) y al eclosionar nace al Lv 20
  p.timedEggs = true;
  p.setClock(1700000000UL);
  CHECK(p.hatchFromBagTo(1, 0));
  CHECK(p.home(1).isEgg());
  CHECK_EQ(p.home(1).eggTarget, (int16_t)DEX_SHEDINJA);
  CHECK(p.home(1).eggCap);
  CHECK_EQ(p.eggMinutesLeftOf(p.home(1)), (uint16_t)CAPTURE_EGG_MIN);
  // Guardar y despertar de la caja conserva origen EGO_SHEDINJA y temporizador corto
  CHECK(p.store(0, 1));
  CHECK(recordIsEgg(p.boxRecord(0)));
  CHECK_EQ(eggRecordOrigin(p.boxRecord(0)), (uint8_t)EGO_SHEDINJA);
  CHECK(eggRecordNamed(p.boxRecord(0)));
  CHECK(p.wake(0, 1));
  CHECK(p.home(1).eggCap);
  // Al eclosionar (30 min despues), nace Shedinja shiny al Lv 20
  p.syncClock(1700000000UL + (CAPTURE_EGG_MIN + 1) * 60UL);
  CHECK(p.home(1).hatched());
  CHECK_EQ(p.home(1).speciesId, (int16_t)DEX_SHEDINJA);
  CHECK(p.home(1).shiny);
  CHECK_EQ(p.home(1).level(), (uint16_t)SHEDINJA_EGG_LV);
}

TEST(evolve, nincada_con_mochila_llena_no_rompe_y_no_da_huevo) {
  Pet p;
  makePet(p, DEX_NINCADA);
  p.items[IT_EGG] = EGG_MAX;
  p.setLevel(20);
  setStats(p, 80, 80, 80);
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)291);
  CHECK(!p.lastEvolveGaveShedinja);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)EGG_MAX);
}
