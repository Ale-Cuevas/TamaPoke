#pragma once
#include <stdint.h>
#include "dex.h"
#include "noart.h"

// Que especies existen en ESTA placa (logica pura, probada en el PC: test/test_flashset.cpp).
//
// En la AMOLED-2.16 la SD lleva los sprites de las 386: todo esto devuelve lo mismo que dex.h, sin
// cambiar nada. En la AMOLED-1.75C (sin SD) solo caben en la flash las especies de tools/flash_set.txt
// (flashset.h; por defecto Kanto, 1-151): las demas no tienen fichero, asi que no se evoluciona a ellas
// y una linea cuya primera forma esta fuera (Pichu -> Pikachu, Tyrogue -> Hitmonlee...) empieza en su
// primera forma de la placa. Las ramas sin arte (noart.h) siguen como antes: se prefieren las que
// tienen sprite, y una evolucion a una especie sin arte que si esta en la placa sigue ocurriendo.
//
// Que queda fuera en la 1.75C con el conjunto de Kanto (docs/GAME_LOGIC.md §15):
//   - evoluciones a Gen 2: Golbat (Crobat), Onix (Steelix), Chansey (Blissey), Seadra (Kingdra),
//     Scyther (Scizor) y Porygon (Porygon2) no evolucionan, cuentan como forma final (despedida,
//     medallas); Gloom solo a Vileplume, Poliwhirl a Poliwrath, Slowpoke a Slowbro, Eevee a
//     Vaporeon / Jolteon / Flareon
//   - bebes de Gen 2: Pikachu, Clefairy y Jigglypuff salen de huevo como comunes (la rareza de Pichu,
//     Cleffa, Igglybuff); Hitmonlee, Hitmonchan, Jynx, Electabuzz y Magmar como raros
#ifdef BOARD_AMOLED_175C
#include "flashset.h"
static_assert(FLASH_SET_DEX_COUNT == DEX_COUNT, "flashset.h is stale: uv run tools/flash_image.py --emit");
#endif

// tiene fichero de sprite en esta placa (2.16: todas)
static inline bool speciesOnBoard(int16_t d) {
#ifdef BOARD_AMOLED_175C
  return flashSetHas(d);
#else
  (void)d;
  return true;
#endif
}

// las evoluciones posibles de una especie en esta placa (dexEvoOptions sin las que no estan); 0 = no evoluciona
static inline uint8_t dexBoardEvoOptions(int16_t species, int16_t out[EVO_BRANCH_MAX]) {
  int16_t all[EVO_BRANCH_MAX];
  uint8_t total = dexEvoOptions(species, all), n = 0;
  for (uint8_t i = 0; i < total; i++)
    if (speciesOnBoard(all[i])) out[n++] = all[i];
  return n;
}
// forma final en esta placa: no le queda ninguna evolucion (2.16: DEX_TBL[s].evolvesTo == 0)
static inline bool dexBoardFinal(int16_t species) {
  int16_t tmp[EVO_BRANCH_MAX];
  return dexBoardEvoOptions(species, tmp) == 0;
}
// mas de una rama en esta placa: el selector de ramas (Eevee) en vez del dialogo
static inline bool dexBoardHasBranches(int16_t species) {
  int16_t tmp[EVO_BRANCH_MAX];
  return dexBoardEvoOptions(species, tmp) > 1;
}
static inline bool dexBoardCanEvolveTo(int16_t species, int16_t target) {
  return speciesOnBoard(target) && dexCanEvolveTo(species, target);
}

// la forma de la que evoluciona `dex` (0 si es primera forma). Recorre la Pokedex: solo hace falta en la
// 1.75C, cuando la primera forma de la linea no esta en la placa
static inline int16_t dexPrevo(int16_t dex) {
  for (int16_t s = 1; s <= DEX_COUNT; s++)
    if (dexCanEvolveTo(s, dex)) return s;
  return 0;
}

// la primera forma de la linea de `dex` que esta en esta placa: la que nace de su huevo (captura, el huevo
// de una muerte). 2.16: DEX_TBL[dex].base. 1.75C: de `dex` hacia atras mientras la anterior este en la
// placa (Raichu -> Pikachu, no Pichu)
static inline int16_t dexBoardBase(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return dex;
  int16_t b = DEX_TBL[dex].base;
  if (b >= 1 && speciesOnBoard(b)) return b;
  int16_t cur = dex;
  for (int guard = 0; guard < 4; guard++) {
    int16_t p = dexPrevo(cur);
    if (p < 1 || !speciesOnBoard(p)) break;
    cur = p;
  }
  return cur;
}

// la rareza con que sale de huevo / en salvaje (R_EVO = solo por evolucion). 2.16: DEX_TBL[d].rarity. 1.75C:
// la primera forma de la placa de una linea cuya base no esta hereda la rareza de esa base (Pikachu, comun
// como Pichu)
static inline uint8_t dexBoardRarity(int16_t d) {
  if (d < 1 || d > DEX_COUNT) return R_EVO;
  uint8_t r = DEX_TBL[d].rarity;
  if (r != R_EVO) return r;
  int16_t b = DEX_TBL[d].base;
  if (b < 1 || b == d || speciesOnBoard(b)) return r;
  return dexBoardBase(d) == d ? DEX_TBL[b].rarity : r;
}

// Especies de la placa para rellenar lo que una tabla fija (fases, iniciales) no puede dar con un conjunto de
// la flash mas pequeno que Kanto. `has` dice que especies hay (por defecto, las de esta placa; los tests pasan
// otra). Sin legendarios ni exclusivas de encuentro.
typedef bool (*SpeciesPred)(int16_t);
static inline bool speciesOnBoardP(int16_t d) { return speciesOnBoard(d); }
static inline bool boardFillOk(int16_t d, SpeciesPred has) {
  const uint8_t r = DEX_TBL[d].rarity;
  return has(d) && r != R_LEGENDARIO && r != R_ENCUENTRO;
}
// hasta `max` especies de la placa de tipo t1 o t2 (primer o segundo tipo), en orden de la Pokedex; si no hay
// ninguna de esos tipos, las primeras de la placa. Devuelve cuantas
static inline uint8_t boardThemeSpecies(uint8_t t1, uint8_t t2, int16_t *out, uint8_t max,
                                        SpeciesPred has = speciesOnBoardP) {
  uint8_t n = 0;
  for (int16_t d = 1; d <= DEX_COUNT && n < max; d++) {
    if (!boardFillOk(d, has)) continue;
    const DexEntry &e = DEX_TBL[d];
    const bool hit = (t1 != TY_NONE && (e.type1 == t1 || e.type2 == t1)) ||
                     (t2 != TY_NONE && (e.type1 == t2 || e.type2 == t2));
    if (hit) out[n++] = d;
  }
  if (n == 0)
    for (int16_t d = 1; d <= DEX_COUNT && n < max; d++)
      if (boardFillOk(d, has)) out[n++] = d;
  return n;
}

// cuantas especies hay en esta placa (el total del contador de la Pokedex): 2.16 DEX_COUNT, 1.75C las de la flash
static inline unsigned boardSpeciesCount() {
#ifdef BOARD_AMOLED_175C
  return FLASH_SET_COUNT;
#else
  return DEX_COUNT;
#endif
}
