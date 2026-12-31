#pragma once

// Board config for the Waveshare ESP32-S3-Touch-AMOLED-2.16. Every pin,
// I2C address and panel constant for this board lives here; nothing else
// should hardcode them.
//
// Sources (checked 2026-10-28 against waveshareteam/ESP32-S3-Touch-AMOLED-2.16
// at commit 225a62b):
//   [demo]  examples/arduino/libraries/Mylibrary/pin_config.h and the
//           01_HelloWorld / 03_AXP2101 / 05_LVGL_Widgets / 07_ES8311 sketches
//   [sch]   schematic/ESP32-S3-Touch-AMOLED-2.16-Schematic.pdf, page 1
//           (GPIO table, KEYS, RTC, 6/9-Axis and SD-CARD blocks)
//   [lib]   default addresses in SensorLib 0.3.3 / XPowersLib 0.2.6, the
//           driver versions the demo ships
//   [bsp]   waveshareteam/Waveshare-ESP32-components at 23a6012,
//           bsp/esp32_s3_touch_amoled_2_16 (Waveshare's ESP-IDF board package)
//
// Unlike the 1.8" board there is no I/O expander: display reset, touch
// reset and SD CS are plain GPIOs [sch].

#include <stdint.h>

#define BOARD_NAME "AMOLED-2.16"

// --- What the board has (board_amoled_175c.h lacks all three) ---------------
#define BOARD_HAS_SD 1        // microSD slot, SDMMC 1-bit (below)
#define BOARD_HAS_RTC 1       // PCF85063 (below)
#define BOARD_HAS_USER_BTN 1  // the user key, Key3 (below)
#define BOARD_BATTERY_SAVER 1  // the extra battery savings of power.h (PowerCtx.saver), as on the 1.75C (v4.44)

// --- Display: CO5300 over QSPI ---------------------------------------------
#define BOARD_LCD_SDIO0 4  // [demo][sch]
#define BOARD_LCD_SDIO1 5
#define BOARD_LCD_SDIO2 6
#define BOARD_LCD_SDIO3 7
#define BOARD_LCD_SCLK 38
#define BOARD_LCD_CS 12
#define BOARD_LCD_RESET 39

#define BOARD_LCD_WIDTH 480
#define BOARD_LCD_HEIGHT 480
// Column/row offsets passed to Arduino_CO5300. The 1.8" board needs a
// column offset of 16; the 2.16" demo passes all zeros [demo].
#define BOARD_LCD_COL_OFFSET 0
#define BOARD_LCD_ROW_OFFSET 0
#define BOARD_LCD_COL_OFFSET2 BOARD_LCD_COL_OFFSET  // the second pair (rotations 2/3), the same
#define BOARD_LCD_ROW_OFFSET2 BOARD_LCD_ROW_OFFSET
// The demo writes MADCTL (0x36) = 0xA0 right after gfx->begin() [demo].
// The touch swap/mirror settings below are tuned to this orientation, so
// change both together.
#define BOARD_LCD_MADCTL_REG 0x36
#define BOARD_LCD_MADCTL_VALUE 0xA0
// QSPI clock: 40 MHz, what Waveshare's demo runs this panel at (it calls
// gfx->begin() with no speed, i.e. the library's ESP32QSPI_FREQUENCY) [demo].
// On the 1.75" board TamaPoke ran the same CO5300 controller at 80 MHz: the
// frame flush went from ~56 to ~46 ms (most of it is fixed overhead, not the
// transfer) and the frame from ~84 to ~69 ms. Since v3.23 the ping-pong send
// (qspi_fast.h) is limited by reading the PSRAM framebuffer, not the bus: 80 MHz
// measured no faster on the 2.16" (docs/SMOOTH_GAMES.md), so 40 MHz stays.
#define BOARD_LCD_QSPI_HZ 40000000

// --- Shared I2C bus: touch, PMIC, IMU, RTC, audio codecs --------------------
#define BOARD_I2C_SDA 15  // [demo][sch]
#define BOARD_I2C_SCL 14
// Bus clock. Wire's default is 100 kHz, where one second of IMU samples (60
// x 6 bytes out of the FIFO) takes 36 ms to read; every chip on this bus
// (CST9220, AXP2101, QMI8658, PCF85063, ES8311, ES7210) is rated for 400 kHz
// fast mode. Raised for the step counter (v1.20): if touch or sound misbehave
// on a board, drop it back to 100000 (docs/DEVICE_TESTS.md, Steps).
#define BOARD_I2C_HZ 400000

#define BOARD_I2C_ADDR_TOUCH 0x5A   // CST9220, CST92XX_SLAVE_ADDRESS [lib]
#define BOARD_I2C_ADDR_PMIC 0x34    // AXP2101_SLAVE_ADDRESS [lib]
#define BOARD_I2C_ADDR_IMU 0x6B     // QMI8658, QMI8658_L_SLAVE_ADDRESS [demo][lib]
#define BOARD_I2C_ADDR_RTC 0x51     // PCF85063, PCF85063_SLAVE_ADDRESS [lib]
#define BOARD_I2C_ADDR_ES8311 0x18  // ES8311_ADDRESS_0 [demo]
#define BOARD_I2C_ADDR_ES7210 0x40  // ES7210_AD1_AD0_00 [demo]

// --- Touch: CST9220 ---------------------------------------------------------
#define BOARD_TP_INT 11  // [demo][sch]
#define BOARD_TP_RST 40
// Mapping the demo applies so touch lines up with the MADCTL above [demo].
#define BOARD_TP_SWAP_XY true
#define BOARD_TP_MIRROR_X true
#define BOARD_TP_MIRROR_Y false

// --- IMU: QMI8658 -----------------------------------------------------------
// A QMI8658A (WHO_AM_I 0x05, REVISION_ID 0x7C), measured 2026-11-04.
#define BOARD_IMU_INT1 17  // [sch]; rests low, pulses on activity events (unused)
#define BOARD_IMU_INT2 21  // floats unless enabled: don't use it as is
// Accelerometer axes with the USB-C at the bottom, measured on the board:
// +X = screen right, +Y = screen top (the buttons' edge), +Z = out of the
// screen. Lowering the right side reads X negative. These are the screen axes
// the detectors (motion.h) and the captures in test/data/imu/ use: imu.cpp maps
// the chip's axes to them with BOARD_IMU_SCREEN_X/Y (here they are the same).
#define BOARD_IMU_SCREEN_X(cx, cy) (cx)
#define BOARD_IMU_SCREEN_Y(cx, cy) (cy)
#define BOARD_IMU_X_RIGHT_DOWN_SIGN -1

// --- RTC: PCF85063ATL -------------------------------------------------------
#define BOARD_RTC_INT 13  // [sch]

// --- Buttons ----------------------------------------------------------------
// BOOT (Key2) and the user key (Key3) pull to GND with 10K pull-ups to 3V3,
// so they read LOW when pressed [sch].
#define BOARD_BTN_BOOT 0
#define BOARD_BTN_USER 18
#define BOARD_BTN_PRESSED_LEVEL 0
// PWR (Key1) goes to the AXP2101 PWRON pin. A BSS138 driven from PWRON
// pulls SYS_OUT (GPIO16, 10K pull-up) low while the key is up, so GPIO16
// reads HIGH while PWR is held [sch]; confirmed on the board (2026-11-04).
#define BOARD_BTN_PWR_SENSE 16
#define BOARD_BTN_PWR_PRESSED_LEVEL 1

// --- PMIC: AXP2101 ----------------------------------------------------------
// The demo leaves every power rail at its power-on default and only sets a
// 4.2 V charge target (setChargeTargetVoltage(3) == XPOWERS_AXP2101_CHG_VOL_4V2)
// [demo]. We do the same.
// Selects the AXP2101 driver in XPowersLib; include this header before
// <XPowersLib.h> [demo].
#define XPOWERS_CHIP_AXP2101

// --- Audio: ES8311 (speaker) + ES7210 (mics) over I2S -----------------------
#define BOARD_I2S_MCLK 42  // [demo][sch]; the 1.8" board uses 16
#define BOARD_I2S_BCLK 9
#define BOARD_I2S_LRCK 45
#define BOARD_I2S_DOUT 8   // ESP -> ES8311 DSDIN
#define BOARD_I2S_DIN 10   // ES7210 ASDOUT -> ESP
#define BOARD_AUDIO_PA 46  // speaker amp enable

// --- SD card -----------------------------------------------------------------
// The schematic labels these lines for SPI (MOSI 1 / SCK 2 / MISO 3 / CS 41)
// [sch], but Waveshare's own ESP-IDF board support package mounts the card
// over SDMMC in 1-bit mode on the same wires: CLK 2, CMD 1, D0 3 [bsp]
// (waveshareteam/Waveshare-ESP32-components, bsp/esp32_s3_touch_amoled_2_16,
// checked at 23a6012). TamaPoke uses SDMMC 1-bit, as it did on the 1.75".
// Neither mode has run on a board yet: the bring-up firmware tries SDMMC
// first, then SPI on HSPI, and logs which one mounted.
#define BOARD_SD_CLK 2   // SPI SCK  [sch][bsp]
#define BOARD_SD_CMD 1   // SPI MOSI [sch][bsp]
#define BOARD_SD_D0 3    // SPI MISO [sch][bsp]
#define BOARD_SD_D3 41   // SPI CS; unused in 1-bit SDMMC mode [sch]
// The same four wires named for SPI mode (the bring-up's fallback):
#define BOARD_SD_SCK BOARD_SD_CLK
#define BOARD_SD_MOSI BOARD_SD_CMD
#define BOARD_SD_MISO BOARD_SD_D0
#define BOARD_SD_CS BOARD_SD_D3

// --- UART0 (header) ---------------------------------------------------------
#define BOARD_UART_TX 43  // [sch]
#define BOARD_UART_RX 44
