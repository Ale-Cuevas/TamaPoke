// v4.16 (decision del usuario, 2026-12-06): guardar a un bicho en la caja ya no saca un huevo de la mochila (el hueco se
// queda vacio y su boton "Abrir un huevo" deja elegir cual). Las pruebas escritas cuando si lo sacaba lo hacen a mano
// con storePull: guardar y, si el hueco queda vacio con huevos en la mochila, abrir el primero (EGG_PICK_FIRST), lo
// mismo que hacia freeHome hasta la v4.15. Las que prueban el movimiento en si (los cortes de luz) llaman a store().
#pragma once
#include "../pet.h"

inline bool storePull(Pet &p, uint8_t k, int s = -1) {
  uint8_t hs = s < 0 ? p.focusSlot : (uint8_t)s;
  if (!p.store(k, hs)) return false;
  if (p.home(hs).isVacant() && p.items[IT_EGG]) p.onSlot(hs, [&] { p.hatchFromBag(); });
  return true;
}
