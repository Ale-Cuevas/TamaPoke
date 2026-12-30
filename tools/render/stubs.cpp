// Host stand-ins for the hardware modules the renderer leaves out:
// rtcbat.cpp (PCF85063 RTC + AXP2101 PMU), audio.cpp (ES8311 + I2S) and
// imu.cpp (QMI8658). A battery-powered board at 80 % whose RTC holds the time
// the scene set, with an IMU that is present and whose tilt the scene sets.
#include "../../audio.h"
#include "../../imu.h"
#include "../../link.h"
#include "../../rtcbat.h"

static uint32_t gEpoch = 0;
bool rtcBegin() { return true; }
uint32_t rtcEpoch() { return gEpoch; }
void rtcSetEpoch(uint32_t e) { gEpoch = e; }

bool batBegin() { return true; }
void batSetPollMs(uint32_t) {}
int batPercent() { return 80; }
bool batCharging() { return false; }
int batMillivolts() { return 3950; }
bool batShouldShutdown() { return false; }
void batPowerOff() {}
bool usbPresent() { return false; }
bool usbPresentNow() { return false; }
void pwrSetup() {}
bool pwrShortPressed() { return false; }
PwrKeyIrq pwrReadIrq() { return {}; }

uint8_t gStubVol = 2;  // VOL_DEFAULT; render.cpp's scenes set it
void audioBegin() {}
void sfxPlay(uint8_t) {}
void audioSetLevel(uint8_t l) { gStubVol = l; }
uint8_t audioLevel() { return gStubVol; }
bool audioEnabled() { return gStubVol > 0; }
bool audioBusy() { return false; }
bool audioCodecOn() { return false; }
void audioPowerDown() {}
void audioSetIdle(bool) {}

bool gStubImuPresent = true;  // render.cpp's scenes set these
int8_t gStubTiltSide = 0;
bool gStubTiltSlide = false;
bool imuBegin() { return gStubImuPresent; }
bool imuPresent() { return gStubImuPresent; }
void imuPoll(uint32_t, bool) {}
uint32_t imuTakeSteps() { return 0; }
uint32_t imuStepsPending() { return 0; }
uint8_t imuTakeShakes() { return 0; }
int8_t imuTakeFaceDown() { return 0; }
bool imuFaceDown() { return false; }
int8_t imuTiltSide() { return gStubTiltSide; }
bool imuTiltSlide() { return gStubTiltSlide; }
float imuTiltDeg() { return gStubTiltSide * (gStubTiltSlide ? 50.0f : 30.0f); }
float imuRollFast() { return 0; }
void imuSetFast(bool) {}
void imuLog(uint32_t) {}
bool imuLogging() { return false; }
bool imuRecStart(uint32_t) { return false; }
void imuRecDump() {}
void imuReport() {}

static bool gStubLinkOn = false;
static LinkBot *gStubBot = nullptr;
static const uint8_t gStubMac[6] = { 0x02, 0xAA, 0xBB, 0xCC, 0xDD, 0x01 };
struct StubLinkTx : LinkTransport {
  bool send(const uint8_t mac[6], const uint8_t *data, size_t len) override {
    if (gStubBot && gStubBot->enabled && (linkMacEq(mac, LINK_BCAST_MAC) || linkMacEq(mac, LINK_BOT_MAC)))
      return gStubBot->toBot.send(mac, data, len);
    return gStubLinkOn;
  }
};
static StubLinkTx gStubLinkTx;
bool linkRadioStart(uint8_t outMac[6]) {
  gStubLinkOn = true;
  memcpy(outMac, gStubMac, 6);
  return true;
}
void linkRadioStop() { gStubLinkOn = false; }
bool linkRadioActive() { return gStubLinkOn; }
void linkGetMac(uint8_t outMac[6]) { memcpy(outMac, gStubMac, 6); }
LinkTransport *linkTransport() { return &gStubLinkTx; }
void linkRadioDrain(LinkSession &, uint32_t) {}
void linkAttachBot(LinkBot *bot) { gStubBot = bot; }
