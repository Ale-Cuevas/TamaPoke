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
