// Enlace ESP-NOW sin router (docs/LINK.md). Solo se enciende la radio mientras la pantalla
// de Enlace o una sesion esta abierta; al salir se apaga con esp_now_deinit + WIFI_OFF.
#include "link.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

struct RxFrame {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[LINK_FRAME_MAX];
};

static constexpr int LINK_RXQ_LEN = 16;
static QueueHandle_t gRxQ = nullptr;
static bool gRadioOn = false;
static bool gMacValid = false;
static uint8_t gMyMac[6] = { 0 };
static LinkBot *gAttachedBot = nullptr;

static void onEspNowRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (!gRxQ || !info || !info->src_addr || !data || len <= 0 || len > LINK_FRAME_MAX) return;
  RxFrame f;
  memcpy(f.mac, info->src_addr, 6);
  f.len = (uint8_t)len;
  memcpy(f.data, data, (size_t)len);
  xQueueSend(gRxQ, &f, 0);
}

static bool addPeerRaw(const uint8_t mac[6]) {
  if (!gRadioOn || linkMacEq(mac, LINK_BOT_MAC)) return true;
  if (esp_now_is_peer_exist(mac)) return true;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = LINK_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  esp_err_t err = esp_now_add_peer(&peer);
  if (err != ESP_OK && err != ESP_ERR_ESPNOW_EXIST) {
    Serial.printf("LINK add_peer err=%d\n", (int)err);
    return false;
  }
  return true;
}

class EspNowTransport : public LinkTransport {
public:
  bool send(const uint8_t mac[6], const uint8_t *data, size_t len) override {
    if (!data || len == 0 || len > LINK_FRAME_MAX) return false;
    bool ok = false;
    // si hay bot local, le entregamos broadcasts y tramas dirigidas a el
    if (gAttachedBot && gAttachedBot->enabled) {
      if (linkMacEq(mac, LINK_BCAST_MAC) || linkMacEq(mac, LINK_BOT_MAC)) {
        gAttachedBot->toBot.send(mac, data, len);
        ok = true;
      }
      if (linkMacEq(mac, LINK_BOT_MAC)) return ok;
    }
    if (!gRadioOn) return ok;
    if (!linkMacEq(mac, LINK_BCAST_MAC)) addPeerRaw(mac);
    esp_err_t err = esp_now_send(mac, data, len);
    return err == ESP_OK || ok;
  }
  bool ensurePeer(const uint8_t mac[6]) override { return addPeerRaw(mac); }
  void clearPeer(const uint8_t mac[6]) override {
    if (!gRadioOn || linkMacEq(mac, LINK_BCAST_MAC) || linkMacEq(mac, LINK_BOT_MAC)) return;
    if (esp_now_is_peer_exist(mac)) esp_now_del_peer(mac);
  }
};

static EspNowTransport gEspTx;

void linkAttachBot(LinkBot *bot) { gAttachedBot = bot; }
LinkTransport *linkTransport() { return &gEspTx; }
bool linkRadioActive() { return gRadioOn; }

void linkGetMac(uint8_t outMac[6]) {
  if (!gMacValid) {
    esp_read_mac(gMyMac, ESP_MAC_WIFI_STA);
    gMacValid = true;
  }
  memcpy(outMac, gMyMac, 6);
}

bool linkRadioStart(uint8_t outMac[6]) {
  if (!gRxQ) gRxQ = xQueueCreate(LINK_RXQ_LEN, sizeof(RxFrame));
  if (!gRxQ) return false;
  if (gRadioOn) {
    linkGetMac(outMac);
    return true;
  }
  xQueueReset(gRxQ);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  esp_wifi_set_channel(LINK_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_wifi_get_mac(WIFI_IF_STA, gMyMac);
  gMacValid = true;
  esp_err_t err = esp_now_init();
  if (err != ESP_OK) {
    Serial.printf("LINK esp_now_init err=%d\n", (int)err);
    WiFi.mode(WIFI_OFF);
    return false;
  }
  err = esp_now_register_recv_cb(onEspNowRecv);
  if (err != ESP_OK) {
    Serial.printf("LINK recv_cb err=%d\n", (int)err);
    esp_now_deinit();
    WiFi.mode(WIFI_OFF);
    return false;
  }
  gRadioOn = true;
  if (!addPeerRaw(LINK_BCAST_MAC)) {
    linkRadioStop();
    return false;
  }
  memcpy(outMac, gMyMac, 6);
  Serial.printf("LINK radio on ch=%d mac=%02X:%02X:%02X:%02X:%02X:%02X\n", LINK_CHANNEL,
                gMyMac[0], gMyMac[1], gMyMac[2], gMyMac[3], gMyMac[4], gMyMac[5]);
  return true;
}

void linkRadioStop() {
  if (!gRadioOn) return;
  gRadioOn = false;
  esp_now_unregister_recv_cb();
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);
  if (gRxQ) xQueueReset(gRxQ);
  Serial.println("LINK radio off");
}

void linkRadioDrain(LinkSession &sess, uint32_t now) {
  if (!gRxQ) return;
  RxFrame f;
  while (xQueueReceive(gRxQ, &f, 0) == pdTRUE) {
    sess.onFrame(f.mac, f.data, f.len, now);
  }
}
