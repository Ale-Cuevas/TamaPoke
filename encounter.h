#pragma once
// Encuentros salvajes (v2.2): de vez en cuando algo se mueve en el patio (un arbusto, una roca o un
// monton de arena, segun el mapa). Tocarlo saca al bicho salvaje; se le planta cara con uno de los
// tuyos y, si gana, una Poke Ball lo captura como un huevo que nace a nivel 1 (su forma base).
// Logica pura, sin Arduino (test/test_encounter.cpp): las probabilidades del dia, la hora de la tirada
// base, el nivel, la especie y lo que dura en el patio. Pet (pet.cpp) guarda el estado y llama aqui.
//
// El dia (v3.11): solo UNO a la vez en el patio, y hasta 4 al dia:
//   - la base: un 60 % (ENC_BASE_PERMIL) a una hora al azar entre las 9:00 y las 20:00 (la misma para
//     ese dia, sale del numero de dia: un reinicio no la cambia);
//   - viajar: cada viaje que vuelve tira un 3 % por hora de viaje (1 h: 3 %, 3 h: 9 %, 8 h: 24 %);
//   - pasear: al llegar el dia a cada umbral de ENC_WALK_AT (2000, 4000, 6000, 8000 y 10000 pasos), una tirada al
//     70 % (ENC_WALK_PERMIL) por umbral.
// Si sale uno de la base o de un viaje (ENC_ROLL_SPAWNED), ya no se tiran mas bases ni viajes ese dia;
// las de pasear siguen. Un umbral cruzado con otro en el patio tira cuando el patio queda libre.
// Cada uno se queda ENC_LIFETIME_MIN minutos en el patio.
#include <stdint.h>
#include "dex.h"
#include "battle.h"  // battleRand, evolveForLevel
#include "stage.h"   // STAGES: el nivel sale del ultimo estadio vencido
#include "noart.h"   // v4.0: speciesHasArt()
#include "tuning.h"  // las probabilidades, la hora, lo que dura y el nivel (ENC_*): se afinan alli

// lo que se mueve en el patio, segun el mapa
enum : uint8_t { ENC_OBJ_BUSH = 0, ENC_OBJ_ROCK, ENC_OBJ_SAND };

// las tiradas del dia (la mascara que guarda Pet)
// (el umbral i de pasear usa el bit ENC_ROLL_WALK0 << i; ENC_ROLL_SPAWNED: ya salio el de la base o un viaje)
enum : uint8_t { ENC_ROLL_BASE = 0x01, ENC_ROLL_WALK0 = 0x02, ENC_ROLL_SPAWNED = 0x80 };
static_assert((ENC_ROLL_WALK0 << (ENC_WALK_TIERS - 1)) < ENC_ROLL_SPAWNED, "los umbrales de pasear caben bajo 0x80");

// las especies que solo salen aqui (dex.h: R_ENCUENTRO) y su peso dentro del 5 %
struct EncExclusive {
  int16_t dex;
  uint8_t w;
};
// v4.0: los legendarios de gen 2 y gen 3. Los pesos salen de tuning.h (ENC_EXCL_W_*)
#define ENC_L ENC_EXCL_W_LEGEND
static const EncExclusive ENC_EXCL[] = {
  { 138, ENC_EXCL_W_COMMON }, { 140, ENC_EXCL_W_COMMON }, { 142, ENC_EXCL_W_COMMON }, { 147, ENC_EXCL_W_COMMON },
  { 151, ENC_EXCL_W_MEW },
  { 243, ENC_L }, { 244, ENC_L }, { 245, ENC_L }, { 249, ENC_L }, { 250, ENC_L }, { 251, ENC_L },
  { 377, ENC_L }, { 378, ENC_L }, { 379, ENC_L }, { 380, ENC_L }, { 381, ENC_L }, { 382, ENC_L }, { 383, ENC_L },
  { 384, ENC_L }, { 385, ENC_L }, { 386, ENC_L },
};
#undef ENC_L
#define ENC_EXCL_N (sizeof(ENC_EXCL) / sizeof(ENC_EXCL[0]))

// Mew y los legendarios de gen 2/3: las exclusivas que no pesan ENC_EXCL_W_COMMON (fosiles y Dratini son normales)
static inline bool encIsLegendWild(int16_t dex) {
  for (const auto &e : ENC_EXCL)
    if (e.dex == dex) return e.w != ENC_EXCL_W_COMMON;
  return false;
}
static inline uint8_t encLevelCap(int16_t dex) { return encIsLegendWild(dex) ? ENC_LV_MAX_LEGEND : ENC_LV_MAX_NORMAL; }

// el bicho salvaje tal cual sale de la tirada
struct EncWild {
  int16_t dex = 0;
  uint8_t level = 1;
  uint8_t tAtk = 0, tDef = 0, tSpe = 0;
  bool exclusive = false;
};

static inline bool encHit(uint16_t permil, uint32_t &rng) { return (battleRand(rng) % 1000) < permil; }

// la tirada de un viaje de `hours` horas (por mil)
static inline uint16_t encTravelPermil(uint16_t hours) {
  uint32_t p = (uint32_t)hours * ENC_TRAVEL_PERMIL_H;
  return p > 1000 ? 1000 : (uint16_t)p;
}

// el minuto del dia (ENC_FIRST_MIN..ENC_LAST_MIN) de la tirada base de ese dia: sale del numero de dia
static inline uint16_t encBaseMinute(uint32_t day) {
  uint32_t z = day * 0x9E3779B9u + 0x7F4A7C15u;
  z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
  z = (z ^ (z >> 13)) * 0xC2B2AE35u;
  z ^= z >> 16;
  return (uint16_t)(ENC_FIRST_MIN + z % (ENC_LAST_MIN - ENC_FIRST_MIN + 1));
}

// sigue en el patio: aun no pasaron ENC_LIFETIME_MIN minutos. Un reloj que vuelve atras mas de eso
// tambien lo da por acabado (no se queda dias)
static inline bool encAlive(uint32_t spawn, uint32_t now) {
  if (!spawn) return false;
  const uint32_t life = (uint32_t)ENC_LIFETIME_MIN * 60;
  if (now >= spawn) return now - spawn < life;
  return spawn - now < life;
}
static inline uint16_t encMinutesLeft(uint32_t spawn, uint32_t now) {
  if (!encAlive(spawn, now)) return 0;
  uint32_t gone = now >= spawn ? (now - spawn) / 60 : 0;
  return (uint16_t)(ENC_LIFETIME_MIN - gone);
}

static inline uint8_t encMapObject(uint8_t map) {
  switch (map) {
    case 2:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 13:
    case 15:
    case 16:
    case 17: return ENC_OBJ_ROCK;  // cantera, ruinas, volcan, central, torre, distrito, glaciar, astral, dragon, lunar, fundicion
    case 4:
    case 11:
    case 12: return ENC_OBJ_SAND;  // playa, patio dojo, dunas del canon
    default: return ENC_OBJ_BUSH;  // prado, bosque, claro ambar, claro encantado y el suelo liso
  }
}

// los tipos de cada mapa (TY_NONE: solo uno o ninguno). 0 = el suelo liso: todos igual
static inline void encMapTypes(uint8_t map, uint8_t &t1, uint8_t &t2) {
  t1 = t2 = TY_NONE;
  switch (map) {
    case 1:  t1 = TY_NORMAL; break;     // prado
    case 2:  t1 = TY_ROCA; break;       // cantera
    case 3:  t1 = TY_PLANTA; break;     // bosque
    case 4:  t1 = TY_AGUA; break;       // playa
    case 5:  t1 = TY_FANTASMA; break;   // ruinas (re-etiquetado a fantasma)
    case 6:  t1 = TY_FUEGO; break;      // volcan
    case 7:  t1 = TY_ELECTRICO; break;  // central electrica
    case 8:  t1 = TY_VOLADOR; break;    // torre del cielo
    case 9:  t1 = TY_VENENO; break;     // distrito toxico
    case 10: t1 = TY_HIELO; break;      // glaciar helado
    case 11: t1 = TY_LUCHA; break;      // patio dojo
    case 12: t1 = TY_TIERRA; break;     // dunas del canon
    case 13: t1 = TY_PSIQUICO; break;   // santuario astral
    case 14: t1 = TY_BICHO; break;      // claro ambar
    case 15: t1 = TY_DRAGON; break;     // santuario dragon
    case 16: t1 = TY_SINIESTRO; break;  // claro lunar
    case 17: t1 = TY_ACERO; break;      // fundicion
    case 18: t1 = TY_HADA; break;       // claro encantado
  }
}

// peso de una forma base en el sorteo normal: 0 = no sale (exclusivas, legendarias, evoluciones)
static inline uint8_t encLineWeight(int16_t base, uint8_t map) {
  if (base < 1 || base > DEX_COUNT || !speciesHasArt(base)) return 0;
  const DexEntry &d = DEX_TBL[base];
  if (d.rarity != R_COMUN && d.rarity != R_RARO) return 0;
  uint8_t t1, t2;
  encMapTypes(map, t1, t2);
  bool match = (t1 != TY_NONE && (d.type1 == t1 || d.type2 == t1)) || (t2 != TY_NONE && (d.type1 == t2 || d.type2 == t2));
  return match ? ENC_MAP_WEIGHT : 1;
}

// la forma base del encuentro: un 5 % exclusiva (con sus pesos), si no una linea comun o rara
static inline int16_t encPickBase(uint8_t map, uint32_t &rng, bool &exclusive) {
  exclusive = (battleRand(rng) % 100) < ENC_EXCL_PCT;
  if (exclusive) {
    uint32_t tot = 0;
    for (const auto &e : ENC_EXCL) tot += speciesHasArt(e.dex) ? e.w : 0;
    uint32_t r = battleRand(rng) % tot;
    for (const auto &e : ENC_EXCL) {
      uint8_t w = speciesHasArt(e.dex) ? e.w : 0;  // sin arte (noart.h): peso 0
      if (r < w) return e.dex;
      r -= w;
    }
    return ENC_EXCL[0].dex;
  }
  uint32_t tot = 0;
  for (int16_t d = 1; d <= DEX_COUNT; d++) tot += encLineWeight(d, map);
  uint32_t r = battleRand(rng) % (tot ? tot : 1);
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    uint8_t w = encLineWeight(d, map);
    if (r < w) return d;
    r -= w;
  }
  return 19;  // (inalcanzable) Rattata
}

// el ultimo estadio vencido (el mas alto de la mascara de medallas), o -1
static inline int8_t encTopStage(uint8_t badges) {
  for (int8_t s = STAGE_COUNT - 1; s >= 0; s--)
    if (badges & (1u << s)) return s;
  return -1;
}

// backlog #7: el ultimo gimnasio experto vencido (0-7 dentro de "bdg2"), o -1
static inline int8_t encTopHard(uint8_t badges2) {
  for (int8_t s = HARD_COUNT - 1; s >= 0; s--)
    if (badges2 & (1u << s)) return s;
  return -1;
}

// el nivel alrededor del que salen: el del jefe del ultimo estadio vencido. Con algun gimnasio experto vencido,
// el del jefe del experto mas alto (backlog #7; encRollLevel lo topa en el de la especie). El entrenamiento NO sube
// con los expertos (encRollWild): una captura es un huevo de nivel 1, pelear mas duro no daria nada a cambio
static inline uint8_t encLevelCenter(uint8_t badges, uint8_t badges2 = 0) {
  int8_t h = encTopHard(badges2);
  if (h >= 0) return HARD_STAGES[h].lvMax > ENC_LV_MAX_NORMAL ? ENC_LV_MAX_NORMAL : HARD_STAGES[h].lvMax;
  int8_t s = encTopStage(badges);
  if (s < 0) return ENC_LV_CENTER_NONE;
  return STAGES[s].lvMax > ENC_LV_MAX_NORMAL ? ENC_LV_MAX_NORMAL : STAGES[s].lvMax;
}

// centro +-15: la suma de dos +-7 y un +-1 (casi siempre cerca del centro, alguna vez a 15 de el)
static inline uint8_t encRollLevel(uint8_t center, uint32_t &rng, uint8_t cap = ENC_LV_MAX_NORMAL) {
  int v = center + (int)(battleRand(rng) % (2 * ENC_LV_SPREAD + 1)) - ENC_LV_SPREAD +
          (int)(battleRand(rng) % (2 * ENC_LV_SPREAD + 1)) - ENC_LV_SPREAD + (int)(battleRand(rng) % 3) - 1;
  if (v < ENC_LV_MIN) v = ENC_LV_MIN;
  if (v > cap) v = cap;
  return (uint8_t)v;
}

// el bicho salvaje entero: especie (en la forma que toca a su nivel), nivel y entrenamiento (el de los
// esbirros del ultimo estadio normal vencido, tambien con expertos vencidos: badges2 solo sube el nivel)
static inline EncWild encRollWild(uint8_t map, uint8_t badges, uint32_t &rng, uint8_t badges2 = 0) {
  EncWild w;
  int16_t base = encPickBase(map, rng, w.exclusive);
  w.level = encRollLevel(encLevelCenter(badges, badges2), rng, encLevelCap(base));  // el tope va por la especie base
  w.dex = evolveForLevel(base, w.level, rng);
  int8_t s = encTopStage(badges);
  uint8_t lo = s < 0 ? 0 : STAGES[s].trMin, hi = s < 0 ? ENC_TR_NONE_MAX : STAGES[s].trMax;
  w.tAtk = stageRange(lo, hi, rng);
  w.tDef = stageRange(lo, hi, rng);
  w.tSpe = stageRange(lo, hi, rng);
  return w;
}
