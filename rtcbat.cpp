#include "batcurve.h"
#include "rtcbat.h"
#include "board.h"  // define XPOWERS_CHIP_AXP2101: antes de XPowersLib.h
#include <Wire.h>
#include <time.h>
#if BOARD_HAS_RTC
#include <SensorPCF85063.hpp>
#include <Preferences.h>
#else
#include <sys/time.h>
#endif
#include <XPowersLib.h>

static XPowersPMU pmu;
static bool pmuOk = false;

#if BOARD_HAS_RTC
static SensorPCF85063 rtc;
static bool rtcOk = false;

// registros del PCF85063 que SensorLib no toca
#define RTC_REG_CTRL1 0x00
#define RTC_REG_OFFSET 0x02

static bool rtcReg(uint8_t reg, uint8_t &v) {
  Wire.beginTransmission(BOARD_I2C_ADDR_RTC);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)BOARD_I2C_ADDR_RTC, (uint8_t)1) != 1) return false;
  v = Wire.read();
  return true;
}

static bool rtcOffsetWrite(int8_t steps) {
  Wire.beginTransmission(BOARD_I2C_ADDR_RTC);
  Wire.write(RTC_REG_OFFSET);
  Wire.write((uint8_t)steps & 0x7F);  // bit 7 = 0: correccion cada 2 horas
  return Wire.endTransmission() == 0;
}

bool rtcCalRead(uint8_t &ctrl1, int8_t &steps) {
  uint8_t off = 0;
  if (!rtcOk || !rtcReg(RTC_REG_CTRL1, ctrl1) || !rtcReg(RTC_REG_OFFSET, off)) return false;
  steps = (int8_t)(uint8_t)(off << 1) >> 1;  // 7 bits con signo
  return true;
}

bool rtcCalWrite(int8_t steps) {
  if (!rtcOk || steps < -64 || steps > 63 || !rtcOffsetWrite(steps)) return false;
  Preferences p;
  p.begin("tamapoke", false);
  p.putChar("rtccal", steps);
  p.end();
  return true;
}

bool rtcBegin() {
  rtcOk = rtc.begin(Wire, BOARD_I2C_SDA, BOARD_I2C_SCL);
  if (!rtcOk) {
    Serial.println("PCF85063 no detectado");
    return false;
  }
  Preferences p;
  p.begin("tamapoke", true);
  if (p.isKey("rtccal")) rtcOffsetWrite(p.getChar("rtccal", 0));  // el chip la pierde si se queda sin pila
  p.end();
  return true;
}

uint32_t rtcEpoch() {
  if (!rtcOk) return 0;
  RTC_DateTime t = rtc.getDateTime();
  if (t.getYear() < 2025 || t.getYear() > 2120) return 0;  // sin hora valida
  struct tm tmv = {};
  tmv.tm_year = t.getYear() - 1900;
  tmv.tm_mon = t.getMonth() - 1;
  tmv.tm_mday = t.getDay();
  tmv.tm_hour = t.getHour();
  tmv.tm_min = t.getMinute();
  tmv.tm_sec = t.getSecond();
  time_t e = mktime(&tmv);  // TZ por defecto = UTC, consistente con gmtime_r
  return e > 0 ? (uint32_t)e : 0;
}

void rtcSetEpoch(uint32_t e) {
  if (!rtcOk) return;
  time_t tt = e;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  rtc.setDateTime(RTC_DateTime(tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                               tmv.tm_hour, tmv.tm_min, tmv.tm_sec));
}
#else
// AMOLED-1.75C: sin chip de reloj. La hora la lleva el reloj de sistema del ESP32 (el temporizador RTC
// interno), que sigue contando en light sleep, en deep sleep (el apagado con PWR 4 s, v4.28: softPowerOff)
// y tras un reinicio por software, pero no sin alimentacion (bateria agotada, PWR 10 s, desenchufada):
// tras un corte total arranca en 0 y setup() la siembra con la ultima hora guardada (pet.savedEpoch()),
// asi que el tiempo apagado no cuenta, como con un PCF85063 sin pila. Se pone en hora con el ajuste de
// la pantalla (deslizar abajo) o el comando serie TIME.
bool rtcBegin() { return true; }
bool rtcCalRead(uint8_t &, int8_t &) { return false; }
bool rtcCalWrite(int8_t) { return false; }

uint32_t rtcEpoch() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  // sin hora valida (la de arranque, 1970): 0, como un PCF85063 sin hora (antes de 2025)
  return tv.tv_sec >= 1735689600 ? (uint32_t)tv.tv_sec : 0;
}

void rtcSetEpoch(uint32_t e) {
  struct timeval tv = { (time_t)e, 0 };
  settimeofday(&tv, nullptr);
}
#endif

bool batBegin() {
  pmuOk = pmu.begin(Wire, BOARD_I2C_ADDR_PMIC, BOARD_I2C_SDA, BOARD_I2C_SCL);
  if (!pmuOk) { Serial.println("AXP2101 no detectado"); return false; }
  // Lo unico que la demo de Waveshare de la 2.16 cambia en el PMU: carga hasta
  // 4.2 V. Los rails se quedan como arrancan (de ellos cuelga el panel).
  pmu.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V2);
  pmu.enableBattDetection();
  pmu.enableBattVoltageMeasure();
  pmu.setSysPowerDownVoltage(BAT_HW_CUTOFF_MV);  // respaldo: el PMU corta solo si el firmware no llega a tiempo
  return true;
}

// el estado de energia (I2C) se cachea ~2 s: leerlo en cada frame del loop
// metia trafico I2C inutil y podia oscilar (parpadeo de brillo)
static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false, cachedUsb = true;

static BatMonitor mon;
static bool monDischarging = false;
static uint32_t pollMs = 2000;
void batSetPollMs(uint32_t ms) { pollMs = ms; }

static void refreshPower() {
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < pollMs) return;
  powerCacheT = now ? now : 1;
  if (!pmuOk) { cachedPct = -1; cachedCharging = false; cachedUsb = true; return; }
  bool conn = pmu.isBatteryConnect();
  cachedCharging = pmu.isCharging();
  cachedUsb = pmu.isVbusIn();
  // En descarga el porcentaje sale de la curva de una celda LiPo (batcurve.h); con USB o cargando
  // la tension sube por la carga y no vale, y se usa la del PMU.
  bool discharging = conn && !cachedUsb && !cachedCharging;
  if (discharging != monDischarging) {
    mon.reset();
    mon.seed(cachedPct);  // al desenchufar el porcentaje no sube (la tension sigue inflada por la carga)
    monDischarging = discharging;
  }
  if (discharging) cachedPct = mon.sample((int)pmu.getBattVoltage(), now);
  else cachedPct = conn ? pmu.getBatteryPercent() : -1;
  if (cachedPct < 0 && conn) cachedPct = pmu.getBatteryPercent();  // sin lectura de tension
}

int batPercent() { refreshPower(); return cachedPct; }
bool batCharging() { refreshPower(); return cachedCharging; }
bool batShouldShutdown() { refreshPower(); return monDischarging && mon.shutdownNeeded(millis()); }
void batPowerOff() {
  if (pmuOk) pmu.shutdown();
  mon.reset();  // si sigue vivo (p. ej. se enchufo USB justo ahora) tiene que volver a cumplirse todo el tiempo
}
int batMillivolts() { return pmuOk ? (int)pmu.getBattVoltage() : 0; }
bool usbPresent() { refreshPower(); return cachedUsb; }
bool usbPresentNow() { return pmuOk ? pmu.isVbusIn() : true; }

void pwrSetup() {
  if (!pmuOk) return;
  pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
#if BOARD_HAS_RTC
  pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
  pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ);
#else
  // 1.75C: el apagado de 4 s lo hace el firmware (pwrhold.h): el PMU corta solo a los 10 s (un firmware
  // colgado), y avisa de la pulsacion larga y de los flancos para medir cuanto se mantiene
  pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_10S);
  pmu.setIrqLevelTime(XPOWERS_AXP2101_IRQ_TIME_1S5);  // = PWR_LONG_IRQ_MS (tuning.h)
  pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ | XPOWERS_AXP2101_PKEY_LONG_IRQ |
                XPOWERS_AXP2101_PKEY_NEGATIVE_IRQ | XPOWERS_AXP2101_PKEY_POSITIVE_IRQ);
#endif
  pmu.clearIrqStatus();
}

PwrKeyIrq pwrReadIrq() {
  PwrKeyIrq k;
  if (!pmuOk) return k;
  pmu.getIrqStatus();
  k.shortPress = pmu.isPekeyShortPressIrq();
#if !BOARD_HAS_RTC
  // PWRON baja al pulsar: flanco negativo = pulsar, positivo = soltar (pwrhold.h no depende de ello)
  k.press = pmu.isPekeyNegativeIrq();
  k.release = pmu.isPekeyPositiveIrq();
  k.longPress = pmu.isPekeyLongPressIrq();
#endif
  if (k.shortPress || k.press || k.release || k.longPress) pmu.clearIrqStatus();
  return k;
}
