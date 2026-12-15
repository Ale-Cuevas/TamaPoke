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
#include "artset.h"  // dexBoardRarity(): en la 1.75C, Pikachu sale como comun (su base, Pichu, no esta)
#include "tuning.h"  // las probabilidades, la hora, lo que dura y el nivel (ENC_*): se afinan alli

// lo que se mueve en el patio, segun el mapa
enum : uint8_t { ENC_OBJ_BUSH = 0, ENC_OBJ_ROCK, ENC_OBJ_SAND };

// las tiradas del dia (la mascara que guarda Pet)
// (el umbral i de pasear usa el bit ENC_ROLL_WALK0 << i; ENC_ROLL_SPAWNED: ya salio el de la base o un viaje)
enum : uint8_t { ENC_ROLL_BASE = 0x01, ENC_ROLL_WALK0 = 0x02, ENC_ROLL_SPAWNED = 0x80 };
static_assert((ENC_ROLL_WALK0 << (ENC_WALK_TIERS - 1)) < ENC_ROLL_SPAWNED, "los umbrales de pasear caben bajo 0x80");

// v4.19: mascara de desbloqueos de grupos especiales ("unlk" en la NVS)
enum : uint8_t {
  UNLK_FOSSIL = 1 << 0,  // 5 Fragmentos Fosil -> fosiles (5)
  UNLK_PSEUDO = 1 << 1,  // Gimnasio Dragon (fase 8) -> pseudo-legendarios (4)
  UNLK_LEG1   = 1 << 2,  // 15 recuerdos + 4 medallas -> legendarios gen 1 (5)
  UNLK_LEG2   = 1 << 3,  // 25 recuerdos + 8 medallas -> legendarios gen 2 (6)
  UNLK_LEG3   = 1 << 4,  // 35 recuerdos + 4 expertas -> legendarios gen 3 (10)
  UNLK_LEG_ANY = UNLK_LEG1 | UNLK_LEG2 | UNLK_LEG3,
  UNLK_ALL     = UNLK_FOSSIL | UNLK_PSEUDO | UNLK_LEG_ANY,
};

// grupo especial al que pertenece una especie (v4.19)
enum : uint8_t { ENC_SP_NONE = 0, ENC_SP_FOSSIL, ENC_SP_PSEUDO, ENC_SP_LEGEND };

// las especies exclusivas de encuentro (dex.h: R_ENCUENTRO), separadas por grupo (v4.19)
static const int16_t ENC_FOSSILS[]    = { 138, 140, 142, 345, 347 };  // Omanyte, Kabuto, Aerodactyl, Lileep, Anorith
static const int16_t ENC_PSEUDOS[]    = { 147, 246, 371, 374 };       // Dratini, Larvitar, Bagon, Beldum
static const int16_t ENC_LEGENDS_T1[] = { 144, 145, 146, 150, 151 };  // Articuno, Zapdos, Moltres, Mewtwo, Mew
static const int16_t ENC_LEGENDS_T2[] = { 243, 244, 245, 249, 250, 251 };  // Raikou, Entei, Suicune, Lugia, Ho-Oh, Celebi
static const int16_t ENC_LEGENDS_T3[] = { 377, 378, 379, 380, 381, 382, 383, 384, 385, 386 };  // Regis, Latis, trio, Jirachi, Deoxys
#define ENC_FOSSILS_N    ((uint8_t)(sizeof(ENC_FOSSILS) / sizeof(ENC_FOSSILS[0])))
#define ENC_PSEUDOS_N    ((uint8_t)(sizeof(ENC_PSEUDOS) / sizeof(ENC_PSEUDOS[0])))
#define ENC_LEGENDS_T1_N ((uint8_t)(sizeof(ENC_LEGENDS_T1) / sizeof(ENC_LEGENDS_T1[0])))
#define ENC_LEGENDS_T2_N ((uint8_t)(sizeof(ENC_LEGENDS_T2) / sizeof(ENC_LEGENDS_T2[0])))
#define ENC_LEGENDS_T3_N ((uint8_t)(sizeof(ENC_LEGENDS_T3) / sizeof(ENC_LEGENDS_T3[0])))
#define ENC_SPECIAL_MAX  (ENC_LEGENDS_T1_N + ENC_LEGENDS_T2_N + ENC_LEGENDS_T3_N)

// grupo especial de cualquier forma (mira su forma base)
static inline uint8_t encSpecialKind(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return ENC_SP_NONE;
  int16_t b = DEX_TBL[dex].base;
  for (uint8_t i = 0; i < ENC_FOSSILS_N; i++)    if (ENC_FOSSILS[i] == b) return ENC_SP_FOSSIL;
  for (uint8_t i = 0; i < ENC_PSEUDOS_N; i++)    if (ENC_PSEUDOS[i] == b) return ENC_SP_PSEUDO;
  for (uint8_t i = 0; i < ENC_LEGENDS_T1_N; i++) if (ENC_LEGENDS_T1[i] == b) return ENC_SP_LEGEND;
  for (uint8_t i = 0; i < ENC_LEGENDS_T2_N; i++) if (ENC_LEGENDS_T2[i] == b) return ENC_SP_LEGEND;
  for (uint8_t i = 0; i < ENC_LEGENDS_T3_N; i++) if (ENC_LEGENDS_T3[i] == b) return ENC_SP_LEGEND;
  return ENC_SP_NONE;
}
static inline bool encIsLegendWild(int16_t dex) { return encSpecialKind(dex) == ENC_SP_LEGEND; }
static inline uint8_t encLevelCap(int16_t dex) { return encIsLegendWild(dex) ? ENC_LV_MAX_LEGEND : ENC_LV_MAX_NORMAL; }
// v4.19: los legendarios dejan elegir hasta 2 bichos en combate; el resto, 1
static inline uint8_t encMaxFighters(int16_t dex) { return encIsLegendWild(dex) ? 2 : 1; }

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

// es una forma base normal (comun o rara) con arte? (la rareza de esta placa: artset.h)
static inline bool encIsNormalBase(int16_t base) {
  if (base < 1 || base > DEX_COUNT || !speciesHasArt(base)) return false;
  uint8_t r = dexBoardRarity(base);
  return r == R_COMUN || r == R_RARO;
}

// coincide con el tipo del mapa?
static inline bool encBaseMatchesMap(int16_t base, uint8_t map) {
  if (!encIsNormalBase(base)) return false;
  uint8_t t1, t2;
  encMapTypes(map, t1, t2);
  const DexEntry &d = DEX_TBL[base];
  return (t1 != TY_NONE && (d.type1 == t1 || d.type2 == t1)) || (t2 != TY_NONE && (d.type1 == t2 || d.type2 == t2));
}

// peso de una forma base (compatibilidad; v4.19 usa encPickNormal con porcentaje garantizado)
static inline uint8_t encLineWeight(int16_t base, uint8_t map) {
  if (!encIsNormalBase(base)) return 0;
  return encBaseMatchesMap(base, map) ? ENC_MAP_WEIGHT : 1;
}

// llena `out` con las especies base desbloqueadas de un grupo especial (con arte)
static inline uint8_t encListSpecial(uint8_t spKind, uint8_t unlockMask, int16_t *out, uint8_t maxN) {
  uint8_t n = 0;
  auto addArr = [&](const int16_t *arr, uint8_t len) {
    for (uint8_t i = 0; i < len && n < maxN; i++)
      if (speciesHasArt(arr[i])) out[n++] = arr[i];
  };
  if (spKind == ENC_SP_FOSSIL && (unlockMask & UNLK_FOSSIL)) addArr(ENC_FOSSILS, ENC_FOSSILS_N);
  else if (spKind == ENC_SP_PSEUDO && (unlockMask & UNLK_PSEUDO)) addArr(ENC_PSEUDOS, ENC_PSEUDOS_N);
  else if (spKind == ENC_SP_LEGEND) {
    if (unlockMask & UNLK_LEG1) addArr(ENC_LEGENDS_T1, ENC_LEGENDS_T1_N);
    if (unlockMask & UNLK_LEG2) addArr(ENC_LEGENDS_T2, ENC_LEGENDS_T2_N);
    if (unlockMask & UNLK_LEG3) addArr(ENC_LEGENDS_T3, ENC_LEGENDS_T3_N);
  }
  return n;
}

// elige una especie base de un grupo especial; si `unreg` != nullptr (cebos especiales), prioriza las no registradas
static inline int16_t encPickSpecial(uint8_t spKind, uint8_t unlockMask, const bool *unreg, uint32_t &rng) {
  int16_t list[ENC_SPECIAL_MAX];
  uint8_t n = encListSpecial(spKind, unlockMask, list, ENC_SPECIAL_MAX);
  if (!n) return 0;
  if (unreg) {
    int16_t pref[ENC_SPECIAL_MAX];
    uint8_t pn = 0;
    for (uint8_t i = 0; i < n; i++)
      if (unreg[i]) pref[pn++] = list[i];
    if (pn > 0) return pref[battleRand(rng) % pn];
  }
  return list[battleRand(rng) % n];
}

// sorteo normal (comunes y raros) con porcentaje garantizado del tipo del mapa (v4.19: 80 % natural, 100 % cebo)
static inline int16_t encPickNormal(uint8_t map, uint8_t matchPct, uint32_t &rng) {
  uint8_t t1, t2;
  encMapTypes(map, t1, t2);
  bool wantMap = (t1 != TY_NONE || t2 != TY_NONE) && (matchPct >= 100 || (battleRand(rng) % 100) < matchPct);
  if (wantMap) {
    uint32_t cnt = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++)
      if (encBaseMatchesMap(d, map)) cnt++;
    if (cnt > 0) {
      uint32_t r = battleRand(rng) % cnt;
      for (int16_t d = 1; d <= DEX_COUNT; d++) {
        if (!encBaseMatchesMap(d, map)) continue;
        if (r-- == 0) return d;
      }
    }
  }
  uint32_t cnt = 0;
  for (int16_t d = 1; d <= DEX_COUNT; d++)
    if (encIsNormalBase(d)) cnt++;
  uint32_t r = battleRand(rng) % (cnt ? cnt : 1);
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    if (!encIsNormalBase(d)) continue;
    if (r-- == 0) return d;
  }
  return 19;  // (inalcanzable) Rattata
}

// la forma base del encuentro: primero tira por grupos especiales desbloqueados, si no sorteo normal por tipo de mapa
static inline int16_t encPickBase(uint8_t map, uint32_t &rng, bool &exclusive, uint8_t unlockMask = UNLK_ALL,
                                  uint8_t mapMatchPct = ENC_MAP_MATCH_PCT) {
  exclusive = false;
  uint8_t legP = (unlockMask & UNLK_LEG_ANY) ? ENC_LEGEND_PCT : 0;
  uint8_t psP  = (unlockMask & UNLK_PSEUDO)  ? ENC_PSEUDO_PCT : 0;
  uint8_t fosP = (unlockMask & UNLK_FOSSIL)  ? ENC_FOSSIL_PCT : 0;
  uint8_t totSp = (uint8_t)(legP + psP + fosP);
  if (totSp > 0) {
    uint8_t r = (uint8_t)(battleRand(rng) % 100);
    uint8_t sp = ENC_SP_NONE;
    if (r < legP) sp = ENC_SP_LEGEND;
    else if (r < legP + psP) sp = ENC_SP_PSEUDO;
    else if (r < totSp) sp = ENC_SP_FOSSIL;
    if (sp != ENC_SP_NONE) {
      int16_t d = encPickSpecial(sp, unlockMask, nullptr, rng);
      if (d > 0) {
        exclusive = true;
        return d;
      }
    }
  }
  return encPickNormal(map, mapMatchPct, rng);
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
static inline EncWild encRollWild(uint8_t map, uint8_t badges, uint32_t &rng, uint8_t badges2 = 0,
                                  uint8_t unlockMask = UNLK_ALL, uint8_t mapMatchPct = ENC_MAP_MATCH_PCT,
                                  uint8_t forceSpecial = ENC_SP_NONE, const bool *unregSpecial = nullptr) {
  EncWild w;
  int16_t base = 0;
  if (forceSpecial != ENC_SP_NONE) {
    base = encPickSpecial(forceSpecial, unlockMask, unregSpecial, rng);
    w.exclusive = base > 0;
  }
  if (base <= 0) base = encPickBase(map, rng, w.exclusive, unlockMask, mapMatchPct);
  w.level = encRollLevel(encLevelCenter(badges, badges2), rng, encLevelCap(base));  // el tope va por la especie base
  w.dex = evolveForLevel(base, w.level, rng);
  int8_t s = encTopStage(badges);
  uint8_t lo = s < 0 ? 0 : STAGES[s].trMin, hi = s < 0 ? ENC_TR_NONE_MAX : STAGES[s].trMax;
  w.tAtk = stageRange(lo, hi, rng);
  w.tDef = stageRange(lo, hi, rng);
  w.tSpe = stageRange(lo, hi, rng);
  return w;
}
