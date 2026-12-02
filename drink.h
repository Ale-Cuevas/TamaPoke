#pragma once
// La Bebida energetica (v3.33): un objeto de la mochila que se usa en un bicho de casa. Le pone la ENE al maximo
// (DRINK_ENE) y luego, en tiempo real (RTC, como la tarta o la sesion de gimnasio):
//   - DRINK_FULL_MIN minutos sin que la ENE baje nada (DRK_FULL);
//   - DRINK_SLOW_MIN minutos mas en los que cada bajada de ENE es DRINK_SLOW_DIV veces mas lenta (DRK_SLOW). El
//     resto de la division se guarda (acc, solo RAM) para que una bajada pequena (-1 cada 2 min) acabe siendo de
//     verdad 1/DRINK_SLOW_DIV y no 0 ni 1.
// Logica pura (test/test_drink.cpp); los numeros en tuning.h (DRINK_*, ENERGY_DRINK_*).
// "edrk" en la NVS: el bicho (uid) y la hora de inicio de cada hueco de casa, con version y CRC. Sin la clave, de
// otra version o danada: ninguna bebida activa (nada que migrar: no toca "bpack", "hm1" ni PetRecord).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "box.h"  // crc16
#include "tuning.h"

enum : uint8_t { DRK_NONE = 0, DRK_FULL, DRK_SLOW };  // la fase de la bebida a una hora

#define DRINK_VER 1
#define DRINK_SLOTS 2  // = HOME_SLOTS (pet.h lo comprueba)
struct __attribute__((packed)) DrinkSlot {
  uint32_t uid;    // el bicho que la tomo (0 = ninguna)
  uint32_t start;  // cuando la tomo (RTC)
};
struct __attribute__((packed)) DrinkSave {
  uint8_t ver;  // DRINK_VER
  DrinkSlot s[DRINK_SLOTS];
  uint16_t crc;  // CRC-16 de todo lo anterior
};
static_assert(sizeof(DrinkSlot) == 8 && sizeof(DrinkSave) == 19, "\"edrk\": 19 bytes");

inline uint16_t drinkCrc(const DrinkSave &d) { return crc16((const uint8_t *)&d, offsetof(DrinkSave, crc)); }
inline void drinkSeal(DrinkSave &d) {
  d.ver = DRINK_VER;
  d.crc = drinkCrc(d);
}
inline bool drinkValid(const DrinkSave &d) { return d.ver == DRINK_VER && d.crc == drinkCrc(d); }

#define DRINK_FULL_SEC ((uint32_t)DRINK_FULL_MIN * 60u)
#define DRINK_TOTAL_SEC ((uint32_t)(DRINK_FULL_MIN + DRINK_SLOW_MIN) * 60u)

// la fase a la hora now de una bebida tomada a las start (0 = ninguna). Un now anterior a start (el reloj fue hacia
// atras sin pasar por drinkRebase, p. ej. RTCSET sin reiniciar) cuenta como recien tomada hasta llegar a start
inline uint8_t drinkPhase(uint32_t start, uint32_t now) {
  if (!start || !now) return DRK_NONE;
  uint32_t el = now > start ? now - start : 0;
  if (el < DRINK_FULL_SEC) return DRK_FULL;
  if (el < DRINK_TOTAL_SEC) return DRK_SLOW;
  return DRK_NONE;
}

// lo que de verdad baja la ENE en la fase ph por una bajada de d: 0 en DRK_FULL; en DRK_SLOW, (acc + d) /
// DRINK_SLOW_DIV y el resto queda en acc; sin bebida, d (y acc vuelve a 0). drinkPeek: lo mismo sin tocar acc
inline uint8_t drinkPeek(uint8_t ph, uint8_t acc, uint8_t d) {
  if (ph == DRK_FULL) return 0;
  if (ph == DRK_SLOW) return (uint8_t)(((uint16_t)acc + d) / DRINK_SLOW_DIV);
  return d;
}
inline uint8_t drinkCut(uint8_t ph, uint8_t &acc, uint8_t d) {
  if (ph == DRK_FULL) return 0;
  if (ph == DRK_SLOW) {
    uint16_t t = (uint16_t)acc + d;
    acc = (uint8_t)(t % DRINK_SLOW_DIV);
    return (uint8_t)(t / DRINK_SLOW_DIV);
  }
  acc = 0;
  return d;
}

// la bebida de un bicho para quien cobra la ENE fuera de Pet (la sesion de gimnasio, furn_use.h): su inicio
// (0 = ninguna) y su resto
struct DrinkRef {
  uint32_t start;
  uint8_t *acc;
};

// minutos que le quedan a la bebida entera / a la fase en curso (redondeando hacia arriba), 0 si no hay
inline uint16_t drinkMinLeft(uint32_t start, uint32_t now) {
  if (drinkPhase(start, now) == DRK_NONE) return 0;
  uint32_t el = now > start ? now - start : 0;
  return (uint16_t)((DRINK_TOTAL_SEC - el + 59) / 60);
}
inline uint16_t drinkPhaseMinLeft(uint32_t start, uint32_t now) {
  uint8_t ph = drinkPhase(start, now);
  if (ph == DRK_NONE) return 0;
  uint32_t el = now > start ? now - start : 0;
  uint32_t end = ph == DRK_FULL ? DRINK_FULL_SEC : DRINK_TOTAL_SEC;
  return (uint16_t)((end - el + 59) / 60);
}

// el reloj fue hacia atras (de oldNow a now, o now ya es anterior a start): la bebida sigue desde now con el
// tiempo que ya llevaba (sin esto, una hora atras alargaria el efecto esa hora; un dia atras, un dia)
// (devuelve el inicio nuevo; el mismo si no hay que tocarlo)
inline uint32_t drinkRebase(uint32_t start, uint32_t oldNow, uint32_t now) {
  if (!start || !now) return start;
  bool back = (oldNow && now < oldNow) || now < start;
  if (!back) return start;
  uint32_t ref = oldNow > start ? oldNow : start;
  uint32_t el = ref - start;
  return now > el ? now - el : 1;
}
