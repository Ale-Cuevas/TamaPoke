#pragma once
#include "qspi_fast.h"  // Arduino_GFX_Library.h + TpQspi (writeShiftedRows: the 1.75C's shifted send)
#include "board.h"
#include "roundmask.h"
#include "ui_frame.h"

// Shows TamaPoke's 466x466 round UI on the 480x480 AMOLED-2.16 panel: the
// canvas is blitted at UI_ORIGIN and masked to the round frame. The geometry
// and why it is what it is: ui_frame.h. Since v2.5 the yard fills the whole
// panel around that round frame (showUnder, TP_FULL_YARD). On the AMOLED-1.75C
// the panel is the 466 canvas itself (UI_ORIGIN 0, no border).

// Frame timing (PERF serial command): microseconds spent in flush() before the
// panel transfer (burn-in move, overlay, round mask, border) and in the transfer
// itself, summed since the sketch loop last read and zeroed them.
inline uint32_t gFlushPrepUs = 0, gFlushSendUs = 0;

// Arduino_Canvas that applies the round frame right before each frame goes to
// the panel. Drawing code is unchanged: it still calls gfx->flush().
class RoundCanvas : public Arduino_Canvas {
 public:
  explicit RoundCanvas(Arduino_GFX *panel)
      : Arduino_Canvas(UI_SIZE, UI_SIZE, panel, UI_ORIGIN, UI_ORIGIN), panel_(panel) {}

  // Burn-in orbit (burnin.h): from the next flush the canvas goes to the panel
  // at UI_ORIGIN + (dx, dy). Both must be even (the CO5300 only takes windows
  // that start on an even pixel). On the 2.16 the canvas stays on the panel;
  // on the 1.75C (no margin) a shifted canvas hangs a few pixels off one edge.
  // A vertical shift sends only the rows on the panel. A horizontal one sends
  // the full-width window with each row moved inside it and the uncovered
  // strip black (sendShifted, same speed as no shift); without the fast bus
  // the library's clipped draw16bitRGBBitmap does it row by row. The window
  // stays even either way (the shift and the canvas side are even), and the
  // strip a move uncovers is painted black once (forBands).
  void setShift(int8_t dx, int8_t dy) {
    wantX_ = UI_ORIGIN + dx;
    wantY_ = UI_ORIGIN + dy;
  }
  // where the canvas is on the panel right now (touch maps through this)
  int16_t originX() const { return _output_x; }
  int16_t originY() const { return _output_y; }

  // Call once after begin(): builds the mask (about 8 KB of RAM) and, with
  // TP_FULL_YARD, the scratch rows the border is painted from (11.5 KB).
  bool beginFrame() {
#if TP_FULL_YARD
    scratch_ = (uint16_t *)malloc(sizeof(uint16_t) * SCRATCH_PX);
#endif
#if TP_ROUND_FRAME
    return mask_.build(UI_SIZE, UI_FRAME_CENTER, UI_FRAME_CENTER, UI_FRAME_RADIUS);
#else
    return true;
#endif
  }

  // v2.5 (TP_FULL_YARD): the next flush shows `full` around the round UI
  // instead of black: the canvas corners and the panel border. `full` is a
  // side x side image with the canvas at (crop, crop) inside it (the 480x480
  // yard map, crop 7). `key` names its content: the border, which the panel
  // keeps in its own RAM, is only sent again when the key or the canvas
  // position changes. Only that one flush: a screen that doesn't call it
  // again gets the black frame back.
  void showUnder(const uint16_t *full, int16_t side, int16_t crop, uint32_t key) {
#if TP_FULL_YARD
    under_ = full;
    underSide_ = side;
    underCrop_ = crop;
    underKey_ = key;
#else
    (void)full; (void)side; (void)crop; (void)key;
#endif
  }

  // Drawn on top of every frame right before it goes out (the brightness
  // toast): every screen ends in its own flush(), so this is the one place
  // they all pass through.
  void (*overlay)() = nullptr;

  void flush(bool force_flush = false) override {
    const uint32_t t0 = micros();
    if (wantX_ != _output_x || wantY_ != _output_y) moveTo(wantX_, wantY_);
    if (overlay) overlay();
#if TP_FULL_YARD
    const uint16_t *u = under_;
    under_ = nullptr;  // one frame only
#else
    const uint16_t *u = nullptr;
#endif
#if TP_ROUND_FRAME
    // about 93 KB of corners zeroed (or copied from the map) + 1.4 K edge pixels
    if (u) mask_.apply(getFramebuffer(), u + (uint32_t)underCrop_ * underSide_ + underCrop_, underSide_);
    else mask_.apply(getFramebuffer());
#endif
    uint32_t want = u ? underKey_ : BORDER_BLACK;
    if (want != borderKey_) {
      if (u && scratch_) paintBorderFrom(u);
      else {
        paintBorderBlack();
        want = BORDER_BLACK;
      }
      borderKey_ = want;
    }
    const uint32_t t1 = micros();
#if TP_SHIFTED_SEND
    if (fastBus_ && (_output_x < 0 || _output_x + UI_SIZE > BOARD_LCD_WIDTH)) sendShifted();
    else
#endif
    Arduino_Canvas::flush(force_flush);
    gFlushPrepUs += t1 - t0;
    gFlushSendUs += micros() - t1;
  }

#if TP_SHIFTED_SEND
  // roundDisplayBegin: the bus and the panel the shifted send writes to
  void setFastPath(TpQspi *bus, Arduino_TFT *tft) {
    fastBus_ = bus;
    tft_ = tft;
  }
#endif

 private:
#if TP_SHIFTED_SEND
  // The canvas hangs off the left or right edge (1.75C burn-in orbit): one window the width of the panel,
  // the rows of the canvas on the panel, each moved _output_x pixels inside it (TpQspi::writeShiftedRows)
  void sendShifted() {
    const int16_t H = BOARD_LCD_HEIGHT;
    const int16_t y0 = _output_y > 0 ? _output_y : 0;
    const int16_t y1 = _output_y + UI_SIZE < H ? _output_y + UI_SIZE : H;
    if (y1 <= y0) return;
    tft_->startWrite();
    tft_->writeAddrWindow(0, y0, BOARD_LCD_WIDTH, y1 - y0);
    fastBus_->writeShiftedRows(getFramebuffer() + (uint32_t)(y0 - _output_y) * UI_SIZE, UI_SIZE, y1 - y0, _output_x);
    tft_->endWrite();
  }
  TpQspi *fastBus_ = nullptr;
  Arduino_TFT *tft_ = nullptr;
#endif

  // The panel keeps whatever it was last sent, so the strip the canvas no longer
  // covers after a move would show the old edge: the border is marked stale and
  // the same flush paints everything around the new position again (black, or
  // the yard map), then sends the frame there.
  void moveTo(int16_t x, int16_t y) {
    _output_x = x;
    _output_y = y;
    borderKey_ = BORDER_STALE;
  }

  // The border as four bands, all starting and spanning an even number of
  // pixels (the CO5300 rule; the canvas position and size are even): above,
  // below, then left and right of the canvas. The canvas is first cut to the
  // panel (it only hangs off it on the 1.75C, with the burn-in orbit); on the
  // 2.16 that cut changes nothing.
  template <class Paint>
  void forBands(Paint paint) const {
    const int16_t W = BOARD_LCD_WIDTH, H = BOARD_LCD_HEIGHT;
    const int16_t x0 = _output_x > 0 ? _output_x : 0, y0 = _output_y > 0 ? _output_y : 0;
    const int16_t x1 = _output_x + UI_SIZE < W ? _output_x + UI_SIZE : W;
    const int16_t y1 = _output_y + UI_SIZE < H ? _output_y + UI_SIZE : H;
    if (y0 > 0) paint(0, 0, W, y0);
    if (y1 < H) paint(0, y1, W, H - y1);
    if (x0 > 0) paint(0, y0, x0, y1 - y0);
    if (x1 < W) paint(x1, y0, W - x1, y1 - y0);
  }

  void paintBorderBlack() {
    forBands([this](int16_t x, int16_t y, int16_t w, int16_t h) { panel_->fillRect(x, y, w, h, RGB565_BLACK); });
  }

  // Panel pixel (X, Y) shows map pixel (X - ox + crop, Y - oy + crop), so the
  // map runs on from the canvas without a seam. The burn-in orbit can ask for a
  // few pixels past the map's edge: those repeat the edge pixel.
  void paintBorderFrom(const uint16_t *full) {
    const int16_t side = underSide_, offX = underCrop_ - _output_x, offY = underCrop_ - _output_y;
    forBands([&](int16_t x, int16_t y, int16_t w, int16_t h) {
      int16_t rows = (int16_t)((SCRATCH_PX / w) & ~1);  // even chunks
      if (rows < 2) return;
      for (int16_t y0 = y; y0 < y + h; y0 += rows) {
        int16_t n = (y + h - y0) < rows ? (y + h - y0) : rows;
        for (int16_t j = 0; j < n; j++) {
          int my = clampTo(y0 + j + offY, side);
          const uint16_t *src = full + (uint32_t)my * side;
          uint16_t *dst = scratch_ + (uint32_t)j * w;
          for (int16_t i = 0; i < w; i++) dst[i] = src[clampTo(x + i + offX, side)];
        }
        panel_->draw16bitRGBBitmap(x, y0, scratch_, w, n);
      }
    });
  }
  static int clampTo(int v, int side) { return v < 0 ? 0 : (v >= side ? side - 1 : v); }

  // what the border on the panel holds: a map key, black, or stale (to be repainted)
  static constexpr uint32_t BORDER_BLACK = 0xFFFFFFFEu, BORDER_STALE = 0xFFFFFFFFu;
  // the widest band chunk: the full panel width by 12 rows (the bottom band at
  // the orbit's top position); narrower or taller bands go in chunks
  static constexpr uint32_t SCRATCH_PX = (uint32_t)BOARD_LCD_WIDTH * 12;

  RoundMask mask_;
  Arduino_GFX *panel_;
  int16_t wantX_ = UI_ORIGIN, wantY_ = UI_ORIGIN;
  uint32_t borderKey_ = BORDER_BLACK;  // roundDisplayBegin clears the panel
  uint16_t *scratch_ = nullptr;
#if TP_FULL_YARD
  const uint16_t *under_ = nullptr;
  int16_t underSide_ = 0, underCrop_ = 0;
  uint32_t underKey_ = 0;
#else
  static constexpr int16_t underSide_ = 0, underCrop_ = 0;
  static constexpr uint32_t underKey_ = 0;
#endif
};

// Panel set-up that has to follow gfx->begin(): orientation as in Waveshare's
// demo (the 2.16 writes MADCTL; the 1.75C keeps the library's rotation 0),
// then the whole panel cleared to black once. The border around the canvas is
// never drawn again, and the panel keeps it in its own RAM.
inline void roundDisplayBegin(Arduino_DataBus *bus, Arduino_GFX *panel, RoundCanvas *canvas) {
#ifdef BOARD_LCD_MADCTL_VALUE
  bus->writeC8D8(BOARD_LCD_MADCTL_REG, BOARD_LCD_MADCTL_VALUE);
#else
  (void)bus;
#endif
  panel->fillScreen(RGB565_BLACK);
#if TP_SHIFTED_SEND
  // the sketch's bus is a TpQspi and its panel a CO5300 (an Arduino_TFT): the 1.75C's shifted send uses both
  canvas->setFastPath(static_cast<TpQspi *>(bus), static_cast<Arduino_TFT *>(panel));
#endif
  if (!canvas->beginFrame()) Serial.println("round frame: out of memory, showing the square canvas");
}
