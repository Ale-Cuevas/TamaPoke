#pragma once
#include <stdint.h>
#include "dex.h"

// Logica pura del selector de evoluciones ramificadas (probada en el PC).
// Carrusel sin vuelta (como el selector de huevos y el de fondos) que se abre
// en la primera rama aun no registrada en la Pokedex.

inline uint8_t evoPickStep(uint8_t page, int dir, uint8_t count) {
  if (!count) return 0;
  if (dir < 0) return page ? (uint8_t)(page - 1) : page;
  return (uint8_t)(page + 1) < count ? (uint8_t)(page + 1) : page;
}

inline uint8_t evoPickInitial(const bool *registered, uint8_t count) {
  for (uint8_t i = 0; i < count; i++) {
    if (!registered[i]) return i;
  }
  return 0;
}
