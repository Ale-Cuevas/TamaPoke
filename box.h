#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "dex.h"  // DEX_COUNT: el ultimo numero de especie valido
#include "tuning.h"  // BOX_SLOT_PRICE, BOX_SLOT_REQ, BOX_REQ_NONE

// La caja (docs/NEXT_FEATURES.md, Tarea BOX, v1.37; v4.20: progresion de huecos; v4.42: hasta 30, en 5 paginas de 6).
// Logica pura, sin hardware, probada en el PC (test/test_box.cpp): el registro de un bicho guardado, su CRC,
// las paginas y las reglas de compra de huecos. Los movimientos (guardar, despertar) y su seguridad frente a
// un corte de luz viven en Pet (pet.cpp), que es quien tiene abierta la NVS.
//
// Un bicho guardado hiberna: ni envejece, ni crece, ni le bajan las barras, ni suma descuidos.
// En la caja solo esta lo del individuo (especie, nombre, edad, crecimiento, barras, genes,
// entrenamiento, vinculo, que medallas del jugador ya conto...). Lo del jugador (racha, pasos, mochila, records,
// Pokedex) y el huevo de la incubadora se quedan donde estaban.

#define BOX_SLOTS 30        // huecos maximos de la caja (v4.42: 5 paginas de 6; v4.20: 12). Unas 4 entradas de NVS por hueco
#define BOX_PER_PAGE 6      // huecos por pagina (rejilla de 3x2)
#define BOX_START_SLOTS 4   // huecos iniciales de una partida nueva (v4.20)
#define BOX_EXTRA_SLOTS (BOX_SLOTS - BOX_START_SLOTS)  // 26 huecos comprables en la tienda
static_assert(sizeof(BOX_SLOT_PRICE) / sizeof(BOX_SLOT_PRICE[0]) == BOX_EXTRA_SLOTS,
              "tuning.h: BOX_SLOT_PRICE, un precio por hueco extra");
static_assert(sizeof(BOX_SLOT_REQ) / sizeof(BOX_SLOT_REQ[0]) == BOX_EXTRA_SLOTS,
              "tuning.h: BOX_SLOT_REQ, un requisito por hueco extra");

// v4.42: el orden de los selectores (viaje y equipo): el nivel mas alto primero; a igual nivel, el de hueco menor.
// lv[k] = nivel del bicho del hueco k. Solo cambia lo que se ve: nadie se mueve de hueco
inline void boxSortStrongest(uint8_t *slots, uint8_t n, const uint16_t *lv) {
  for (uint8_t i = 1; i < n; i++) {
    uint8_t k = slots[i], j = i;
    for (; j > 0 && lv[slots[j - 1]] < lv[k]; j--) slots[j] = slots[j - 1];
    slots[j] = k;
  }
}

// paginas de la caja segun los huecos comprados (1 pagina para 4..6, 2 para 7..12, ... 5 para 25..30)
inline uint8_t boxPageCount(uint8_t owned) {
  return owned <= BOX_PER_PAGE ? 1 : (uint8_t)((owned + BOX_PER_PAGE - 1) / BOX_PER_PAGE);
}
inline uint8_t boxSlotPage(uint8_t k) { return (uint8_t)(k / BOX_PER_PAGE); }
inline uint8_t boxPageFirst(uint8_t page) { return (uint8_t)(page * BOX_PER_PAGE); }

// deslizar en la caja (v4.27): la misma regla que la Pokedex (onSwipe, galeria). El dedo a la izquierda pasa a la
// pagina siguiente, a la derecha a la anterior, y a la derecha desde la primera se vuelve a casa (con una sola
// pagina, la derecha sale y la izquierda no hace nada). dir +1 = a la derecha. Devuelve la pagina nueva (la misma si
// no hay mas) o -1 = cerrar la caja. La v4.26 iba al reves (la derecha avanzaba): se veia como una Pokedex invertida
inline int boxSwipePage(uint8_t page, uint8_t pages, int dir) {
  int np = (int)page + (dir > 0 ? -1 : 1);
  if (np < 0) return -1;
  return np < (int)pages ? np : (int)page;
}

// progresion de compra de huecos de la caja (v4.20): extraIdx = 0..BOX_EXTRA_SLOTS-1 (huecos 5..30)
inline bool boxSlotUnlocked(uint8_t extraIdx, uint8_t badges, uint8_t badges2) {
  if (extraIdx >= BOX_EXTRA_SLOTS) return false;
  uint8_t req = BOX_SLOT_REQ[extraIdx];
  if (req == BOX_REQ_NONE) return true;
  if (req < 8) return (badges & (1u << req)) != 0;
  if (req < 16) return (badges2 & (1u << (req - 8))) != 0;
  return false;
}
inline uint16_t boxNextPrice(uint8_t owned) {
  if (owned < BOX_START_SLOTS || owned >= BOX_SLOTS) return 0;
  return BOX_SLOT_PRICE[owned - BOX_START_SLOTS];
}
inline uint8_t boxNextReq(uint8_t owned) {
  if (owned < BOX_START_SLOTS || owned >= BOX_SLOTS) return BOX_REQ_NONE;
  return BOX_SLOT_REQ[owned - BOX_START_SLOTS];
}
enum BoxSlotBuy : uint8_t { BSB_OK = 0, BSB_MAX, BSB_LOCKED, BSB_BROKE };
inline BoxSlotBuy boxSlotCheck(uint8_t owned, uint8_t badges, uint8_t badges2, uint16_t coins) {
  if (owned >= BOX_SLOTS) return BSB_MAX;
  uint8_t idx = owned > BOX_START_SLOTS ? (uint8_t)(owned - BOX_START_SLOTS) : 0;
  if (!boxSlotUnlocked(idx, badges, badges2)) return BSB_LOCKED;
  if (coins < BOX_SLOT_PRICE[idx]) return BSB_BROKE;
  return BSB_OK;
}
#define PET_RECORD_VER 1    // version del formato del registro (otra = hueco danado)
// v4.16 (docs/EGGS_V2.md §5): un huevo en la caja usa el mismo registro de 55 bytes con la version 2 y REC_EGG.
// Los bichos siguen en la 1: un firmware de antes ve el hueco del huevo como "?" (danado) y nunca lo pisa
#define PET_RECORD_VER_EGG 2
#define BOX_FX_MS 600UL     // efecto de guardar / despertar (la luz que vuela al hueco o sale de el)

// estado de un hueco
enum : uint8_t { BOX_EMPTY = 0, BOX_OK, BOX_DAMAGED };

// bits de PetRecord::flags
// REC_CARED (v3.0, sin cambiar la version): el primer cuidado de su dia (bondDay) ya le dio su vinculo
// REC_BERRY (el gusto por especie % 3, hasta v3.1) ya no se escribe ni se lee; REC_FAV6 (v3.2, sin cambiar la
// version): descubrio su baya favorita de las 6 (por la forma base de la linea). Todos empiezan sin descubrirla.
// REC_V3 (v3.4, sin cambiar la version): `medals` ya no son las medallas del bicho (MED_* de antes) sino sus bits
// "ya contado" para las medallas del jugador (PMB_*, medals.h). Sin el, `medals` se ignora (ver pmLegacyBits)
// REC_NIGHT (v3.19, sin cambiar la version): con REC_SLEEP, dormia de noche (se despierta solo a las WAKE_HOUR);
// sin el es una siesta (un registro de antes tambien: una siesta que llega a la noche ya pasa a dormir de noche)
// REC_EGG (v4.16, solo con PET_RECORD_VER_EGG): el hueco guarda un huevo, no un bicho (ver eggRecordOf)
enum : uint8_t { REC_SHINY = 1 << 0, REC_BERRY = 1 << 1, REC_SLEEP = 1 << 2, REC_CARED = 1 << 3, REC_FAV6 = 1 << 4,
                 REC_V3 = 1 << 5, REC_NIGHT = 1 << 6, REC_EGG = 1 << 7 };

// origen de un huevo conocido (v4.14; 0 = un huevo misterioso; v4.19: EGO_TRAVEL = huevo de viaje con tipo del destino;
// EGO_SHEDINJA = huevo especial de Shedinja Lv 20 al evolucionar Nincada; v4.31: EGO_FRIEND = Huevo de amistad de una cita).
// En la mochila (lista "cegg4") y en el registro de un huevo de la caja (v4.16, en geneAtk)
enum : uint8_t { EGO_CAP = 1, EGO_HEIR = 2, EGO_TRAVEL = 3, EGO_SHEDINJA = 4, EGO_FRIEND = 5 };
inline bool eggOriginValid(uint8_t o) { return o >= EGO_CAP && o <= EGO_FRIEND; }
inline bool eggOriginShort(uint8_t o) { return o == EGO_CAP || o == EGO_SHEDINJA; }
inline uint8_t homeEggOrigin(int16_t target, bool cap, bool heir) {
  if (cap) return target == DEX_SHEDINJA ? EGO_SHEDINJA : EGO_CAP;
  return heir ? EGO_HEIR : 0;
}

// Un bicho en un hueco de la caja: un putBytes de 55 bytes por hueco (unas 4 entradas de la
// NVS). Empaquetado y en el orden de la memoria (la placa y el PC son little-endian).
struct __attribute__((packed)) PetRecord {
  uint8_t ver;          // PET_RECORD_VER
  uint8_t flags;        // REC_*
  uint32_t uid;         // identidad del individuo (se sortea al nacer; nunca 0)
  int16_t speciesId;    // 1..DEX_COUNT
  char nick[12];        // apodo (vacio = nombre de la especie), como Pet::nick
  uint32_t ageMinutes;
  uint32_t growMin;     // crecimiento (v1.35): de el sale el nivel
  uint8_t fullness, joy, energy, hygiene, poops, weight;
  uint8_t geneAtk, geneDef, geneSpe;
  uint8_t trAtk, trDef, trSpe;
  uint8_t careMistakes, bond, bondToday;
  uint32_t bondDay;     // dia de bondToday: el tope diario de vinculo va con cada bicho
  uint16_t medals;      // v3.4 con REC_V3: bits PMB_* (contado para las medallas del jugador); sin el, nada
  uint32_t storedEpoch; // cuando entro en la caja (hora del RTC)
  uint16_t crc;         // CRC-16 de todo lo anterior
};
static_assert(sizeof(PetRecord) <= 64, "un registro de la caja cabe en 64 bytes");

// CRC-16/CCITT-FALSE (polinomio 0x1021, inicio 0xFFFF): "123456789" -> 0x29B1
inline uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= (uint16_t)(*p++) << 8;
    for (int i = 0; i < 8; i++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}

inline uint16_t recordCrc(const PetRecord &r) { return crc16((const uint8_t *)&r, offsetof(PetRecord, crc)); }

// pone la version y el CRC: lo ultimo antes de escribirlo (v4.16: un huevo, REC_EGG, lleva la version 2)
inline void recordSeal(PetRecord &r) {
  r.ver = (r.flags & REC_EGG) ? PET_RECORD_VER_EGG : PET_RECORD_VER;
  r.crc = recordCrc(r);
}

// un registro que se puede cargar: version conocida, CRC bueno y un bicho de verdad (v4.16: o un huevo, version 2
// con REC_EGG, especie 0..DEX_COUNT; 0 = misterioso, aun sin sortear). Uno que no lo es nunca se carga ni se
// sobrescribe (se ve como "?"); solo WIPE o BOXCLR lo borran.
inline bool recordValid(const PetRecord &r) {
  if (r.crc != recordCrc(r) || r.uid == 0) return false;
  if (r.ver == PET_RECORD_VER) return r.speciesId >= 1 && r.speciesId <= DEX_COUNT;
  return r.ver == PET_RECORD_VER_EGG && (r.flags & REC_EGG) && r.speciesId >= 0 && r.speciesId <= DEX_COUNT;
}

// --- huevos en la caja (v4.16, docs/EGGS_V2.md §5.1). Un huevo congelado: su tiempo no corre en la caja.
// Lo que usa del registro (lo demas, 0): speciesId = su especie (0 = misterioso: se sortea al despertarlo, como uno
// de la mochila); REC_SHINY = su tirada (solo con especie); geneAtk = el origen (0, EGO_CAP, EGO_HEIR); ageMinutes =
// los minutos que le faltan (0 = el temporizador entero, aun sin poner en el patio); trAtk = sus toques (eggTaps);
// trDef = los minutos que ya le quitaron las sacudidas (asi el tope de eggShakeCapFor sigue valiendo al despertarlo);
// storedEpoch como un bicho; uid propio (newUid), solo para la caja y "boxE"
inline bool recordIsEgg(const PetRecord &r) { return r.ver == PET_RECORD_VER_EGG && (r.flags & REC_EGG); }
inline uint8_t eggRecordOrigin(const PetRecord &r) { return eggOriginValid(r.geneAtk) ? r.geneAtk : 0; }
inline uint32_t eggRecordMinutesLeft(const PetRecord &r) { return r.ageMinutes; }
// con nombre en la caja: captura, herederos, Shedinja y amistad (los de viaje y los misteriosos ocultan la especie
// hasta nacer, aunque se vean pintados de su color)
inline bool eggRecordNamed(const PetRecord &r) {
  uint8_t o = eggRecordOrigin(r);
  return r.speciesId > 0 && (o == EGO_CAP || o == EGO_HEIR || o == EGO_SHEDINJA || o == EGO_FRIEND);
}

// "boxE" (v4.16): un movimiento de huevo en marcha, [origen, hueco k, uid u32 LE, huevos de la mochila antes,
// conocidos antes, pick]. origen = el hueco de casa (0/1) o BOXE_BAG (de la mochila). Formato guardado: fijo
#define BOXE_LEN 9
#define BOXE_BAG 0xFE
// bit en "boxTs" (v4.18): el despertar es un intercambio con un hueco de casa ocupado (bicho o huevo), no a un hueco vacio
#define BOX_TS_SWAP 0x80

inline PetRecord eggRecordOf(uint32_t uid, int16_t dex, bool shiny, uint8_t origin, uint32_t minutesLeft, uint8_t taps,
                             uint8_t shakeSaved, uint32_t epoch) {
  PetRecord r;
  memset(&r, 0, sizeof(r));
  r.flags = REC_EGG | (shiny && dex > 0 ? REC_SHINY : 0);
  r.uid = uid;
  r.speciesId = dex > 0 && dex <= DEX_COUNT ? dex : 0;
  r.geneAtk = eggOriginValid(origin) ? origin : 0;
  r.ageMinutes = minutesLeft;
  r.trAtk = taps;
  r.trDef = shakeSaved;
  r.storedEpoch = epoch;
  recordSeal(r);
  return r;
}
