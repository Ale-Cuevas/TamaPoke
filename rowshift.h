#pragma once
#include <stdint.h>

// One framebuffer row moved dx pixels sideways inside its own width, byte-swapped for the panel (RGB565 big
// endian on the wire), written to `out` as w pixels: dx > 0 gives dx black pixels then the row's first w - dx;
// dx < 0 the row from pixel -dx, then -dx black. |dx| >= w: all black. w and dx even, src and out 4-byte
// aligned. Pure: TpQspi::writeShiftedRows (qspi_fast.h) fills its DMA buffers with it, the host tests check it.
inline void rowShiftSwap(uint32_t *out, const uint16_t *src, uint32_t w, int32_t dx) {
  uint32_t pad = (uint32_t)(dx < 0 ? -dx : dx);
  if (pad > w) pad = w;
  const uint32_t keep = w - pad;
  const uint32_t *in = (const uint32_t *)(src + (dx < 0 ? pad : 0));
  uint32_t *body = out + (dx > 0 ? (pad >> 1) : 0);
  uint32_t *black = out + (dx > 0 ? 0 : (keep >> 1));
  for (uint32_t i = 0; i < (pad >> 1); i++) black[i] = 0;
  for (uint32_t i = 0; i < (keep >> 1); i++) {
    const uint32_t a = in[i];
    body[i] = ((a & 0x00FF00FFu) << 8) | ((a >> 8) & 0x00FF00FFu);
  }
}
