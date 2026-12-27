#pragma once

// Board config for the Waveshare ESP32-S3-Touch-AMOLED-1.75C. Same macro names
// as board_amoled_216.h; board.h picks one of the two (-D BOARD_AMOLED_175C).
//
// Sources (checked 2026-12-15 against waveshareteam/ESP32-S3-Touch-AMOLED-1.75C,
// default branch):
//   [demo]  examples/arduino/libraries/board_config/pin_config.h and the
//           01_HelloWorld / 03_LVGL_AXP2101_ADC_Data / 05_LVGL_Widgets /
//           07_ES8311 sketches
//   [sch]   hardware/schematic/ESP32-S3-Touch-AMOLED-1.75C-schematic.pdf,
//           page 1 (GPIO table, KEYS, 6/9-Axis, Codec, LCD connector)
//   [readme] README.md ("32 MB Flash, 8 MB PSRAM")
//   [lib]   default addresses in SensorLib 0.3.3 / XPowersLib 0.2.6
//   [175]   TamaPoke's own config for the non-C AMOLED-1.75 (same 466 round
//           CO5300 panel and CST9217 touch), git show ad75b9d^:TamaPoke.ino
//   [assumed] not confirmed for this board: verify on the board
//           (docs/PENDING_TESTS.md, the 1.75C rows)
//
// Differences from the 2.16 that the firmware cares about:
//   - round 466x466 panel: the game's 466 canvas IS the panel (ui_frame.h)
//   - no microSD slot: sprites live in a FAT partition of the internal flash
//     (BOARD_HAS_SD 0, sdmon.cpp uses FFat), and only a subset of species
//     fits (flashset.h, tools/flash_set.txt)
//   - no RTC chip: the ESP32's own system clock keeps time while powered
//     (BOARD_HAS_RTC 0, rtcbat.cpp)
//   - no USER key: BOOT (back) and PWR only (BOARD_HAS_USER_BTN 0)
//   - the panel's 3.3 V comes straight from VCC3V3 (DCDC1) [sch], not from an
//     AXP2101 LDO: no rail is touched, as on the 2.16

#include <stdint.h>

#define BOARD_NAME "AMOLED-1.75C"

// --- What the board has -----------------------------------------------------
#define BOARD_HAS_SD 0        // no TF slot [sch]
#define BOARD_HAS_RTC 0       // no PCF85063: only the AXP2101's RTCLDO / VCC-RTC [sch]
#define BOARD_HAS_USER_BTN 0  // KEYS block: BOOT (GPIO0) and PWR only [sch]
#define BOARD_BATTERY_SAVER 1  // the extra battery savings of power.h (PowerCtx.saver): this board drains fast

// --- Display: CO5300 over QSPI ---------------------------------------------
#define BOARD_LCD_SDIO0 4  // [demo][sch]
#define BOARD_LCD_SDIO1 5
#define BOARD_LCD_SDIO2 6
#define BOARD_LCD_SDIO3 7
#define BOARD_LCD_SCLK 38
#define BOARD_LCD_CS 12
#define BOARD_LCD_RESET 1  // [demo][sch] (the non-C 1.75 used 39)
#define BOARD_LCD_TE 13    // [sch]; unused

#define BOARD_LCD_WIDTH 466   // [demo]
#define BOARD_LCD_HEIGHT 466
// Arduino_CO5300(bus, rst, rotation, w, h, col_offset1, row_offset1,
// col_offset2, row_offset2): the demo passes 6, 0, 0, 0 [demo], as TamaPoke
// did on the non-C 1.75 [175]. GFX 1.6.9 adds col_offset1 to every column
// address in rotation 0.
#define BOARD_LCD_COL_OFFSET 6
#define BOARD_LCD_ROW_OFFSET 0
#define BOARD_LCD_COL_OFFSET2 0
#define BOARD_LCD_ROW_OFFSET2 0
// No MADCTL write after begin(): the demo and TamaPoke on the 1.75 [175] keep
// the library's rotation 0. (The 2.16 defines BOARD_LCD_MADCTL_VALUE.)
// QSPI clock: 40 MHz as on the 2.16. The 1.75 ran 80 MHz [175], but since
// v3.23 the frame send is limited by reading the PSRAM framebuffer, not the
// bus (docs/SMOOTH_GAMES.md), so there is nothing to gain.
#define BOARD_LCD_QSPI_HZ 40000000

// --- Shared I2C bus: touch, PMIC, IMU, audio codecs -------------------------
#define BOARD_I2C_SDA 15  // [demo][sch]
#define BOARD_I2C_SCL 14
// 400 kHz as on the 2.16 (see board_amoled_216.h); drop to 100000 if touch or
// sound misbehave.
#define BOARD_I2C_HZ 400000

#define BOARD_I2C_ADDR_TOUCH 0x5A   // CST9217 [demo]
#define BOARD_I2C_ADDR_PMIC 0x34    // AXP2101_SLAVE_ADDRESS [lib][assumed]
#define BOARD_I2C_ADDR_IMU 0x6B     // QMI8658 "0X6B" [sch][demo]
#define BOARD_I2C_ADDR_ES8311 0x18  // CE pulled low through R25 [sch][assumed]
#define BOARD_I2C_ADDR_ES7210 0x40  // [assumed]; unused

// --- Touch: CST9217 ---------------------------------------------------------
#define BOARD_TP_INT 11  // [demo][sch]
#define BOARD_TP_RST 2   // [demo][sch] (the non-C 1.75 used 40)
// The demo and TamaPoke on the 1.75 mirror both axes and swap nothing
// ("the panel is mounted turned 180 degrees") [demo][175].
#define BOARD_TP_SWAP_XY false
#define BOARD_TP_MIRROR_X true
#define BOARD_TP_MIRROR_Y true

// --- IMU: QMI8658 -----------------------------------------------------------
#define BOARD_IMU_INT1 21  // QMI_INT1 -> GPIO21 [sch]; unused
// The chip sits turned 90 degrees from the 2.16's. Measured on the board
// (2026-12-15, IMU over serial, game upright): right side of the screen down
// reads chip +Y (+0.77 g at ~45 deg), top edge down reads chip -X (-0.76 g).
// So screen right = chip -Y and screen top = chip +X; Z is the same (out of
// the screen). imu.cpp turns the chip's axes into the 2.16's screen axes
// (board_amoled_216.h), so the detectors, their thresholds and IMULOG/IMUREC
// captures read the same on both boards.
#define BOARD_IMU_SCREEN_X(cx, cy) (-(cy))
#define BOARD_IMU_SCREEN_Y(cx, cy) (cx)
#define BOARD_IMU_X_RIGHT_DOWN_SIGN -1  // after the mapping, as on the 2.16

// --- Buttons ----------------------------------------------------------------
// BOOT pulls GPIO0 to GND (10K pull-up R7), LOW when pressed [sch].
#define BOARD_BTN_BOOT 0
#define BOARD_BTN_PRESSED_LEVEL 0
// PWR goes to the AXP2101 PWRON pin; a BSS138 driven from PWRON pulls SYS_OUT
// (GPIO3, 10K pull-up R9) low while the key is up, so GPIO3 reads HIGH while
// PWR is held [sch], the same circuit as the 2.16. The firmware reads PWR
// through the AXP2101's PKEY IRQ, not this pin.
#define BOARD_BTN_PWR_SENSE 3
#define BOARD_BTN_PWR_PRESSED_LEVEL 1

// --- PMIC: AXP2101 ----------------------------------------------------------
// Selects the AXP2101 driver in XPowersLib; include this header before
// <XPowersLib.h> [demo].
#define XPOWERS_CHIP_AXP2101

// --- Audio: ES8311 (speaker) + ES7210 (mics) over I2S -----------------------
#define BOARD_I2S_MCLK 16  // [demo][sch]
#define BOARD_I2S_BCLK 9
#define BOARD_I2S_LRCK 45
#define BOARD_I2S_DOUT 8   // ESP -> ES8311 DSDIN
#define BOARD_I2S_DIN 10   // ES7210 ASDOUT -> ESP
#define BOARD_AUDIO_PA 46  // NS4150B CTRL, HIGH = amp on [demo][sch]

// --- Flash storage for sprites (no SD) --------------------------------------
// The FAT partition the sprites live in (partitions_175c_32MB.csv); FFat
// mounts it by this label at this path.
#define BOARD_FFAT_LABEL "ffat"
#define BOARD_FFAT_PATH "/ffat"

// --- UART0 (header) ---------------------------------------------------------
#define BOARD_UART_TX 43  // [sch]
#define BOARD_UART_RX 44
