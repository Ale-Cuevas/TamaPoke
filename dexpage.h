#pragma once
// Las paginas de la galeria de la Pokedex (v4.0). Logica pura: la dibuja y la toca TamaPoke.ino
// (renderGallery / galleryTap), el test del host la comprueba.
//
// 16 especies por pagina (la rejilla de 4x4 de siempre) y cada region empieza en su propia pagina: Kanto
// (1-151) son 10 paginas, Johto (152-251) 7 y Hoenn (252-386) 9, 26 en total. La ultima de cada region puede
// tener menos celdas. Las flechas y el deslizar pasan de una pagina a otra (tambien de region a region); tocar
// el rotulo de abajo ("JOHTO 2/7") salta al principio de la region siguiente (de Hoenn, a Kanto).
#include <stdint.h>
#include "dex.h"  // DEX_COUNT
#include "noart.h"  // speciesHasArt(): los iniciales de esta placa (la 1.75C solo lleva Kanto)
#include "artset.h"  // boardThemeSpecies(): un inicial de recambio con un conjunto de la flash sin ninguno

#define GAL_PER_PAGE 16
#define GAL_GENS 3
// la primera especie de cada region; la ultima marca el final de la Pokedex
static const int16_t GAL_GEN_FIRST[GAL_GENS + 1] = { 1, 152, 252, DEX_COUNT + 1 };
static const char *const GAL_GEN_NAME[GAL_GENS] = { "KANTO", "JOHTO", "HOENN" };  // nombres propios: sin traducir
static_assert(DEX_COUNT >= 252, "GAL_GEN_FIRST: Hoenn empieza en 252");

// iniciales de cada generacion (Planta, Fuego, Agua): Kanto, Johto y Hoenn
#define STARTER_PER_GEN 3
static const int16_t STARTER_DEX[GAL_GENS][STARTER_PER_GEN] = {
  {   1,   4,   7 },  // Kanto: Bulbasaur, Charmander, Squirtle
  { 152, 155, 158 },  // Johto: Chikorita, Cyndaquil, Totodile
  { 252, 255, 258 },  // Hoenn: Treecko, Torchic, Mudkip
};

// las generaciones con al menos un inicial con sprite en esta placa, en orden (2.16: las tres; 1.75C con
// Kanto: solo Kanto; 1.75C con iniciales de varias gens: todas las que tengan >= 1, pintando los que falten
// como silueta). Si no hay ningun inicial real en la placa, solo Kanto con los de recambio de starterDex
inline uint8_t starterGensOnBoard(uint8_t out[GAL_GENS], SpeciesPred has = speciesHasArt) {
  uint8_t n = 0;
  for (uint8_t g = 0; g < GAL_GENS; g++) {
    bool any = false;
    for (int i = 0; i < STARTER_PER_GEN; i++)
      if (has(STARTER_DEX[g][i])) any = true;
    if (any) out[n++] = g;
  }
  if (n == 0) out[n++] = 0;
  return n;
}

// true si la placa tiene al menos un inicial real (de cualquier generacion)
inline bool starterAnyRealOnBoard(SpeciesPred has = speciesHasArt) {
  for (uint8_t g = 0; g < GAL_GENS; g++)
    for (int i = 0; i < STARTER_PER_GEN; i++)
      if (has(STARTER_DEX[g][i])) return true;
  return false;
}

// true si la casilla (g, i) de la pantalla de iniciales se puede elegir en esta placa.
// Cuando la placa tiene algun inicial real, solo se pueden elegir los iniciales presentes (los que falten
// de esa generacion se muestran como silueta bloqueada). Si no hay ningun inicial real en toda la placa,
// las 3 casillas de Kanto son elegibles con los de recambio de starterDex.
inline bool starterSlotAvailable(uint8_t g, int i, SpeciesPred has = speciesHasArt) {
  if (g >= GAL_GENS || i < 0 || i >= STARTER_PER_GEN) return false;
  if (has(STARTER_DEX[g][i])) return true;
  return !starterAnyRealOnBoard(has) && g == 0;
}

// el inicial i de la generacion g para mostrar/elegir:
// si la casilla esta disponible y tiene el inicial real, ese; si la placa tiene iniciales reales pero este
// falta, devuelve igualmente STARTER_DEX[g][i] (para dibujar su silueta de thumbs.bin); solo usa recambio
// cuando la placa no tiene ningun inicial real en absoluto.
inline int16_t starterDex(uint8_t g, int i, SpeciesPred has = speciesHasArt) {
  if (g >= GAL_GENS) g = 0;
  if (i < 0 || i >= STARTER_PER_GEN) i = 0;
  const int16_t want = STARTER_DEX[g][i];
  if (has(want) || starterAnyRealOnBoard(has)) return want;
  for (int16_t d = 1; d <= DEX_COUNT; d++)
    if (has(d) && DEX_TBL[d].rarity == R_COMUN && DEX_TBL[d].type1 == DEX_TBL[want].type1) return d;
  int16_t last = 0;
  int k = 0;
  for (int16_t d = 1; d <= DEX_COUNT; d++)
    if (has(d) && DEX_TBL[d].rarity == R_COMUN) {
      last = d;
      if (k++ == i) return d;
    }
  if (last) return last;
  int16_t any[1];
  return boardThemeSpecies(TY_NONE, TY_NONE, any, 1, has) ? any[0] : want;
}

// la generacion de iniciales tras deslizar (next = la siguiente, con vuelta) entre las de la placa; si cur no
// es de ellas, la primera
inline uint8_t starterGenStep(uint8_t cur, bool next) {
  uint8_t gens[GAL_GENS];
  uint8_t n = starterGensOnBoard(gens), k = 0;
  while (k < n && gens[k] != cur) k++;
  if (k >= n) return gens[0];
  return gens[(k + (next ? 1 : n - 1)) % n];
}

inline int galGenPages(uint8_t g) {
  return g < GAL_GENS ? (GAL_GEN_FIRST[g + 1] - GAL_GEN_FIRST[g] + GAL_PER_PAGE - 1) / GAL_PER_PAGE : 0;
}

// la primera pagina (global, desde 0) de la region g; con g = GAL_GENS, el numero total de paginas
inline int galGenFirstPage(uint8_t g) {
  int p = 0;
  for (uint8_t i = 0; i < g && i < GAL_GENS; i++) p += galGenPages(i);
  return p;
}

inline int galPageCount() { return galGenFirstPage(GAL_GENS); }

// la region de la pagina p (fuera de rango: la ultima o la primera)
inline uint8_t galPageGen(int p) {
  for (uint8_t g = 0; g < GAL_GENS; g++)
    if (p < galGenFirstPage(g + 1)) return g;
  return GAL_GENS - 1;
}

// la especie de la celda (0..15) de la pagina p, o 0 si esa celda esta vacia (el final de la region)
inline int16_t galCellDex(int p, int cell) {
  if (p < 0 || p >= galPageCount() || cell < 0 || cell >= GAL_PER_PAGE) return 0;
  uint8_t g = galPageGen(p);
  int d = GAL_GEN_FIRST[g] + (p - galGenFirstPage(g)) * GAL_PER_PAGE + cell;
  return d < GAL_GEN_FIRST[g + 1] ? (int16_t)d : 0;
}

// la pagina de una especie (para volver a ella)
inline int galPageOfDex(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return 0;
  for (uint8_t g = 0; g < GAL_GENS; g++)
    if (dex < GAL_GEN_FIRST[g + 1]) return galGenFirstPage(g) + (dex - GAL_GEN_FIRST[g]) / GAL_PER_PAGE;
  return 0;
}

// tocar el rotulo: la primera pagina de la region siguiente (de la ultima, la primera)
inline int galNextGenPage(int p) {
  uint8_t g = galPageGen(p);
  return galGenFirstPage((uint8_t)((g + 1) % GAL_GENS));
}
