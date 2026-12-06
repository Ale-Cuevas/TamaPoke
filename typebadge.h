// Type badges (backlog #23): the colours of the pill labels shown on the Pokedex detail view and the pet card.
// Display-only data, so it lives here and not in tuning.h. The drawing is drawTypeBadge() in TamaPoke.ino.
#pragma once
#include <stdint.h>
#include "dex.h"

// RGB565 fill per type, in the TY_* order of dex.h
static const uint16_t TYPE_BADGE_FILL[TY_COUNT] = {
  0xAD54, 0xEA05, 0x2B7B, 0xF543, 0x4D86, 0x769E,   // NORMAL FUEGO AGUA ELECTRICO PLANTA HIELO
  0x8983, 0x89D4, 0xCD4B, 0x7C9D, 0xE9CF, 0x8D04,   // LUCHA VENENO TIERRA VOLADOR PSIQUICO BICHO
  0xAC89, 0x4A54, 0x51DA, 0x49C6, 0xB598, 0xEC9C,   // ROCA FANTASMA DRAGON SINIESTRO ACERO HADA
};
static_assert(sizeof(TYPE_BADGE_FILL) / sizeof(TYPE_BADGE_FILL[0]) == TY_COUNT, "one badge colour per type");

// the lighter top half of the glossy pill: the fill moved 40 % toward white
static inline uint16_t typeBadgeGloss(uint8_t type) {
  uint16_t c = TYPE_BADGE_FILL[type < TY_COUNT ? type : 0];
  uint16_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  r += (31 - r) * 2 / 5;
  g += (63 - g) * 2 / 5;
  b += (31 - b) * 2 / 5;
  return (uint16_t)((r << 11) | (g << 5) | b);
}
