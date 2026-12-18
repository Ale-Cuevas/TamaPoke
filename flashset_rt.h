// Runtime flash-set override for the AMOLED-1.75C (included by flashset.h).
//
// By default, flashSetHas() / flashSetCount() serve the compiled-in FLASH_SET_BITS / FLASH_SET_COUNT
// generated from tools/flash_set.txt. At boot (sdBegin() -> sdLoadFlashSet()), the 1.75C tries to read
// /mons/flashset.bin from its FFat partition; when valid, it replaces the active bitset in RAM so swapping
// the pet roster only requires flashing the FFat image, without rebuilding the firmware.
//
// Binary format of /mons/flashset.bin (little-endian, 8 + ceil(DEX_COUNT / 8) = 57 bytes):
//   char[4]  "TPFS"
//   uint16   dexCount       (must match FLASH_SET_DEX_COUNT)
//   uint16   speciesCount   (must be > 0 and match popcount of bits)
//   uint8    bits[(dexCount + 7) / 8]  (same bit layout as FLASH_SET_BITS)
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define FLASH_SET_BIN_HDR  8u
#define FLASH_SET_BIN_BYTES ((FLASH_SET_DEX_COUNT + 7) / 8)
#define FLASH_SET_BIN_SIZE (FLASH_SET_BIN_HDR + FLASH_SET_BIN_BYTES)

struct FlashSetRuntime {
  uint8_t bits[FLASH_SET_BIN_BYTES];
  uint16_t count;
  bool fromFile;
};

inline FlashSetRuntime &flashSetState() {
  static FlashSetRuntime st = []() {
    FlashSetRuntime init{};
    memcpy(init.bits, FLASH_SET_BITS, sizeof(init.bits));
    init.count = FLASH_SET_COUNT;
    init.fromFile = false;
    return init;
  }();
  return st;
}

inline void flashSetReset() {
  FlashSetRuntime &st = flashSetState();
  memcpy(st.bits, FLASH_SET_BITS, sizeof(st.bits));
  st.count = FLASH_SET_COUNT;
  st.fromFile = false;
}

inline bool flashSetLoadBytes(const uint8_t *buf, size_t len) {
  if (!buf || len != FLASH_SET_BIN_SIZE) return false;
  if (memcmp(buf, "TPFS", 4) != 0) return false;
  uint16_t dexCount = (uint16_t)buf[4] | ((uint16_t)buf[5] << 8);
  uint16_t claimed  = (uint16_t)buf[6] | ((uint16_t)buf[7] << 8);
  if (dexCount != FLASH_SET_DEX_COUNT) return false;

  uint8_t tmp[FLASH_SET_BIN_BYTES];
  memcpy(tmp, buf + FLASH_SET_BIN_HDR, sizeof(tmp));
  // mask off any unused bits past FLASH_SET_DEX_COUNT
  constexpr unsigned rem = FLASH_SET_DEX_COUNT & 7;
  if (rem != 0) tmp[FLASH_SET_BIN_BYTES - 1] &= (uint8_t)((1u << rem) - 1u);

  uint16_t pop = 0;
  for (size_t i = 0; i < sizeof(tmp); i++) {
    uint8_t b = tmp[i];
    while (b) {
      b &= (uint8_t)(b - 1);
      pop++;
    }
  }
  if (pop == 0 || pop != claimed) return false;

  FlashSetRuntime &st = flashSetState();
  memcpy(st.bits, tmp, sizeof(st.bits));
  st.count = pop;
  st.fromFile = true;
  return true;
}

static inline bool flashSetHas(int16_t d) {
  if (d < 1 || d > FLASH_SET_DEX_COUNT) return false;
  const FlashSetRuntime &st = flashSetState();
  return ((st.bits[(d - 1) >> 3] >> ((d - 1) & 7)) & 1) != 0;
}

static inline uint16_t flashSetCount() {
  return flashSetState().count;
}

static inline bool flashSetIsRuntime() {
  return flashSetState().fromFile;
}
