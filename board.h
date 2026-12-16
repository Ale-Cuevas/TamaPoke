#pragma once

// Which board the firmware is built for. Every pin, address and panel constant
// lives in the board's own header; everything else includes this one.
//
//   (default)               Waveshare ESP32-S3-Touch-AMOLED-2.16  board_amoled_216.h
//   -D BOARD_AMOLED_175C    Waveshare ESP32-S3-Touch-AMOLED-1.75C board_amoled_175c.h
//                           (pio run -e tamapoke175c)
//
// Both headers define the same macros, plus what the board has:
// BOARD_HAS_SD (microSD slot; without it sprites come from a FAT partition in
// flash), BOARD_HAS_RTC (a battery-backed clock chip; without it the ESP32's
// system clock) and BOARD_HAS_USER_BTN (the brightness key).

#if defined(BOARD_AMOLED_175C)
#include "board_amoled_175c.h"
#else
#include "board_amoled_216.h"
#endif
