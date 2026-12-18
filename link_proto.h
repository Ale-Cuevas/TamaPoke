#pragma once
// ============================================================================================
//  link_proto.h: protocolo de enlace entre dos placas TamaPoke (docs/LINK.md)
// ============================================================================================
// Logica pura, sin hardware, probada en el PC (test/test_link.cpp).
//
// Reglas:
// - Toda trama mide como mucho 250 bytes (limite de ESP-NOW v1).
// - Cabecera de 11 bytes: magic 'T','P', ver, type, sid (u16), seq (u16), ack (u16), len (u8).
// - Todo lo recibido se trata como entrada no fiable (magia, version, longitudes, especies,
//   nombres saneados y terminados en NUL).
// - Anfitrion = la placa con menor direccion MAC (6 bytes, lexicografico).
// - Semilla compartida = hash determinista de (nonce anfitrion, nonce invitado).
// - Mensajes con acuse se reenvian cada LINK_RESEND_MS hasta LINK_RESEND_TRIES veces.
// - LINK_SILENCE_MS sin ninguna trama del par cierra la sesion ("sin conexion").
// - Incluye LinkBot: una segunda LinkSession real en memoria para probar el flujo completo
//   en una sola placa (comando serie LINKBOT) y en los tests del PC.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "dex.h"
#include "tuning.h"

#define LINK_PROTO_VER 1
#define LINK_MAGIC0 'T'
#define LINK_MAGIC1 'P'
#define LINK_HDR_LEN 11
#define LINK_FRAME_MAX 250
#define LINK_PAYLOAD_MAX (LINK_FRAME_MAX - LINK_HDR_LEN)
#define LINK_NAME_MAX 12      // 11 caracteres + NUL (como Pet::trainerName)
#define LINK_PEERS_MAX 4      // placas cercanas mostradas en el radar
#define LINK_TXQ_MAX 4        // mensajes con acuse en vuelo
#define LINK_EVQ_MAX 8        // eventos hacia la UI
#define LINK_APP_MAX 160      // payload maximo de mensajes de aplicacion (Ramas 2 y 3)

static_assert(LINK_HDR_LEN + LINK_APP_MAX <= LINK_FRAME_MAX, "trama cabe en ESP-NOW v1 (250 B)");

static const uint8_t LINK_BCAST_MAC[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static const uint8_t LINK_BOT_MAC[6]   = { 0x02, 'T', 'P', 'B', 'O', 'T' };

// modos de enlace
enum LinkMode : uint8_t { LMODE_NONE = 0, LMODE_BATTLE = 1, LMODE_PLAYDATE = 2 };

// banderas en HELLO / INVITE
enum : uint8_t {
  LINK_F_BUSY    = 1 << 0,  // ocupado en invitacion o sesion
  LINK_F_FAIR    = 1 << 1,  // combate: 1 = Nivel 50 igualado, 0 = Libre
  LINK_F_ALL_ART = 1 << 2,  // la placa lleva todas las especies (informativo)
  LINK_F_GIRL    = 1 << 3,  // avatar del entrenador: 0 = chico, 1 = chica
};

// tipos de trama
enum LinkMsgType : uint8_t {
  LMSG_HELLO   = 1,   // broadcast 2 Hz en busqueda
  LMSG_INVITE  = 2,   // unicast con acuse
  LMSG_ACCEPT  = 3,   // unicast con acuse
  LMSG_DECLINE = 4,   // unicast con acuse
  LMSG_ACK     = 5,   // acuse ligero sin payload
  LMSG_PING    = 6,   // latido 1 Hz en sesion
  LMSG_BYE     = 7,   // cierre limpio con acuse
  LMSG_REMATCH = 8,   // revancha / jugar otra vez con acuse
  // reservados para Rama 2 (Playdate) y Rama 3 (4v4 Battle)
  LMSG_PD_READY   = 20,
  LMSG_PD_START   = 21,
  LMSG_PD_EMOTE   = 22,
  LMSG_BT_TEAM    = 30,
  LMSG_BT_START   = 31,
  LMSG_BT_TURN    = 32,
  LMSG_BT_SPECIAL = 33,
  LMSG_BT_PICK    = 34,
};

// motivos de rechazo (LMSG_DECLINE)
enum LinkDecline : uint8_t {
  LDEC_USER   = 1,
  LDEC_BUSY   = 2,
  LDEC_MODE   = 3,
  LDEC_VER    = 4,
  LDEC_LOWBAT = 5,
  LDEC_NOPET  = 6,
};

// estados de la sesion
enum LinkState : uint8_t {
  LST_OFF = 0,
  LST_SEARCH,
  LST_INVITING,
  LST_INVITED,
  LST_CONNECTED,
  LST_REMATCH_WAIT,
  LST_ENDED,
};

// motivos de fin (LST_ENDED / LEV_ENDED)
enum LinkEndReason : uint8_t {
  LEND_NONE = 0,
  LEND_DECLINED,
  LEND_BUSY,
  LEND_MODE,
  LEND_VER,
  LEND_TIMEOUT,
  LEND_LOST,
  LEND_BYE,
  LEND_IDLE,
};

// eventos hacia la interfaz / logica de juego
enum LinkEvKind : uint8_t {
  LEV_NONE = 0,
  LEV_INVITED,       // nos invitaron (LST_INVITED)
  LEV_CONNECTED,     // sesion aceptada y lista (LST_CONNECTED)
  LEV_REMATCH_PEER,  // el otro pide revancha / otra vez
  LEV_REMATCH_GO,    // ambos aceptaron revancha (nueva semilla y ronda++)
  LEV_ENDED,         // la sesion termino (ver endReason)
  LEV_APP_MSG,       // mensaje de aplicacion (Ramas 2 y 3)
};

// ---------- utilidades puras ----------

static inline bool linkMacEq(const uint8_t a[6], const uint8_t b[6]) { return memcmp(a, b, 6) == 0; }
static inline bool linkMacZero(const uint8_t a[6]) {
  return (a[0] | a[1] | a[2] | a[3] | a[4] | a[5]) == 0;
}
static inline bool linkIsHost(const uint8_t myMac[6], const uint8_t peerMac[6]) {
  return memcmp(myMac, peerMac, 6) < 0;
}

// hash determinista de dos nonces (host, guest) -> semilla != 0
static inline uint32_t linkSharedSeed(uint32_t hostNonce, uint32_t guestNonce) {
  uint32_t x = hostNonce ^ 0x9E3779B9u;
  x ^= guestNonce + 0x7F4A7C15u + (x << 6) + (x >> 2);
  x ^= x >> 16;
  x *= 0x85EBCA6Bu;
  x ^= x >> 13;
  x *= 0xC2B2AE35u;
  x ^= x >> 16;
  return x ? x : 0xA5A55A5Au;
}

static inline uint32_t linkNextRng(uint32_t &s) {
  if (!s) s = 0x6D2B79F5u;
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

static inline uint16_t linkReadU16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static inline uint32_t linkReadU32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline void linkWriteU16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)(v >> 8);
}
static inline void linkWriteU32(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
  p[2] = (uint8_t)((v >> 16) & 0xFF);
  p[3] = (uint8_t)((v >> 24) & 0xFF);
}

// sanea un nombre recibido (A-Z, 0-9, '.', '-', espacio; recorta espacios finales; siempre NUL)
static inline void linkSanitizeName(char *dst, size_t dstCap, const char *src, size_t srcMax) {
  if (!dst || dstCap == 0) return;
  size_t o = 0;
  if (src) {
    for (size_t i = 0; i < srcMax && src[i] && o + 1 < dstCap; i++) {
      char c = src[i];
      if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
      if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ' ')
        dst[o++] = c;
    }
  }
  while (o > 0 && dst[o - 1] == ' ') o--;
  dst[o] = 0;
}

static inline int16_t linkClampDex(int16_t dex) { return (dex >= 1 && dex <= DEX_COUNT) ? dex : 0; }
static inline uint8_t linkClampLv(uint8_t lv) { return lv < 1 ? 1 : (lv > 100 ? 100 : lv); }
static inline bool linkSeqNewer(uint16_t seq, uint16_t ref) { return (int16_t)(seq - ref) > 0; }
static inline bool linkSeqAcked(uint16_t seq, uint16_t ack) { return (int16_t)(ack - seq) >= 0; }

// ---------- cabecera y empaquetado ----------

struct LinkHeader {
  uint8_t ver = LINK_PROTO_VER;
  uint8_t type = 0;
  uint16_t sid = 0;
  uint16_t seq = 0;
  uint16_t ack = 0;
  uint8_t len = 0;
};

static inline size_t linkPackFrame(uint8_t *out, size_t outCap, const LinkHeader &h, const uint8_t *payload) {
  if (!out || h.len > LINK_PAYLOAD_MAX || outCap < (size_t)(LINK_HDR_LEN + h.len)) return 0;
  if (h.len > 0 && !payload) return 0;
  out[0] = LINK_MAGIC0;
  out[1] = LINK_MAGIC1;
  out[2] = h.ver;
  out[3] = h.type;
  linkWriteU16(out + 4, h.sid);
  linkWriteU16(out + 6, h.seq);
  linkWriteU16(out + 8, h.ack);
  out[10] = h.len;
  if (h.len > 0) memcpy(out + LINK_HDR_LEN, payload, h.len);
  return (size_t)(LINK_HDR_LEN + h.len);
}

static inline bool linkUnpackFrame(const uint8_t *in, size_t inLen, LinkHeader &h, const uint8_t *&payload) {
  if (!in || inLen < LINK_HDR_LEN || inLen > LINK_FRAME_MAX) return false;
  if (in[0] != LINK_MAGIC0 || in[1] != LINK_MAGIC1) return false;
  h.ver = in[2];
  h.type = in[3];
  h.sid = linkReadU16(in + 4);
  h.seq = linkReadU16(in + 6);
  h.ack = linkReadU16(in + 8);
  h.len = in[10];
  if (h.len > LINK_PAYLOAD_MAX || inLen < (size_t)(LINK_HDR_LEN + h.len)) return false;
  payload = in + LINK_HDR_LEN;
  return true;
}

// payloads fijos (little-endian)
// HELLO (18 B): mode(1) flags(1) leadDex(2) leadShiny(1) leadLv(1) name(12)
#define LINK_HELLO_LEN 18
// INVITE (22 B): mode(1) flags(1) nonce(4) leadDex(2) leadShiny(1) leadLv(1) name(12)
#define LINK_INVITE_LEN 22
// ACCEPT (20 B): nonce(4) leadDex(2) leadShiny(1) leadLv(1) name(12)
#define LINK_ACCEPT_LEN 20
// DECLINE (1 B): reason(1)
#define LINK_DECLINE_LEN 1
// BYE (1 B): reason(1)
#define LINK_BYE_LEN 1
// REMATCH (5 B): want(1) nonce(4)
#define LINK_REMATCH_LEN 5

// ---------- tipos de sesion ----------

struct LinkIdentity {
  uint8_t mac[6] = { 0 };
  char name[LINK_NAME_MAX] = "";
  int16_t leadDex = 1;
  uint8_t leadShiny = 0;
  uint8_t leadLv = 1;
  uint8_t flags = 0;  // LINK_F_ALL_ART, LINK_F_FAIR
};

struct LinkPeer {
  uint8_t mac[6] = { 0 };
  uint8_t protoVer = 0;
  uint8_t mode = LMODE_NONE;
  uint8_t flags = 0;
  char name[LINK_NAME_MAX] = "";
  int16_t leadDex = 0;
  uint8_t leadShiny = 0;
  uint8_t leadLv = 1;
  uint32_t lastSeen = 0;
  bool active = false;

  bool verMismatch() const { return protoVer != LINK_PROTO_VER; }
  bool modeMismatch(uint8_t myMode) const { return mode != myMode; }
  bool busy() const { return (flags & LINK_F_BUSY) != 0; }
  bool isGirl() const { return (flags & LINK_F_GIRL) != 0; }
  bool canInvite(uint8_t myMode) const { return active && !verMismatch() && !modeMismatch(myMode) && !busy(); }
};

struct LinkEvent {
  uint8_t kind = LEV_NONE;
  uint8_t endReason = LEND_NONE;
  uint8_t msgType = 0;
  uint8_t len = 0;
  uint8_t data[LINK_APP_MAX] = { 0 };
};

// interfaz abstracta de transporte (ESP-NOW en link.cpp, memoria en LinkBot / tests)
struct LinkTransport {
  virtual ~LinkTransport() {}
  virtual bool send(const uint8_t mac[6], const uint8_t *data, size_t len) = 0;
  virtual bool ensurePeer(const uint8_t mac[6]) {
    (void)mac;
    return true;
  }
  virtual void clearPeer(const uint8_t mac[6]) { (void)mac; }
};

// ---------- maquina de estados de enlace ----------

struct LinkSession {
  LinkTransport *tx = nullptr;
  LinkIdentity self;
  uint8_t mode = LMODE_NONE;
  uint8_t state = LST_OFF;
  uint8_t endReason = LEND_NONE;

  // par activo durante invitacion / sesion
  uint8_t peerMac[6] = { 0 };
  char peerName[LINK_NAME_MAX] = "";
  int16_t peerDex = 0;
  uint8_t peerShiny = 0;
  uint8_t peerLv = 1;
  uint8_t peerAvatar = 0;    // 0 = chico, 1 = chica (LINK_F_GIRL)
  uint8_t sessionFlags = 0;  // p. ej. LINK_F_FAIR del INVITE
  uint16_t sid = 0;
  bool isHost = false;
  uint32_t myNonce = 0;
  uint32_t peerNonce = 0;
  uint32_t sharedSeed = 0;
  uint16_t roundNum = 0;

  // revancha / otra vez
  bool myRematch = false;
  bool peerRematch = false;
  uint32_t myRematchNonce = 0;
  uint32_t peerRematchNonce = 0;

  // radar de cercanos
  LinkPeer peers[LINK_PEERS_MAX];
  uint8_t peerCount = 0;

  // temporizadores
  uint32_t searchStartedAt = 0;
  uint32_t lastHelloAt = 0;
  uint32_t stateAt = 0;
  uint32_t lastRxAt = 0;
  uint32_t lastPingAt = 0;
  uint32_t rng = 0x12345678u;

  // fiabilidad (secuencias y cola de reenvio)
  uint16_t txSeq = 0;
  uint16_t rxSeq = 0;
  struct TxSlot {
    bool used = false;
    uint8_t type = 0;
    uint16_t seq = 0;
    uint8_t len = 0;
    uint8_t payload[LINK_APP_MAX] = { 0 };
    uint32_t sentAt = 0;
    uint8_t tries = 0;
  };
  TxSlot txq[LINK_TXQ_MAX];

  // cola de eventos hacia la app
  LinkEvent evq[LINK_EVQ_MAX];
  uint8_t evHead = 0, evTail = 0;

  bool active() const { return state != LST_OFF; }
  bool inSession() const { return state == LST_CONNECTED || state == LST_REMATCH_WAIT; }
  bool battleFair() const { return (sessionFlags & LINK_F_FAIR) != 0; }

  void start(LinkTransport *transport, const LinkIdentity &id, uint8_t linkMode, uint32_t now, uint32_t entropy) {
    stop(now, false);
    tx = transport;
    self = id;
    linkSanitizeName(self.name, sizeof(self.name), id.name, sizeof(id.name));
    if (!self.name[0]) strcpy(self.name, "PLAYER");
    self.leadDex = linkClampDex(id.leadDex);
    self.leadLv = linkClampLv(id.leadLv);
    mode = (linkMode == LMODE_BATTLE || linkMode == LMODE_PLAYDATE) ? linkMode : (uint8_t)LMODE_NONE;
    if (mode == LMODE_NONE || !tx) {
      state = LST_OFF;
      return;
    }
    rng = entropy ^ ((uint32_t)self.mac[2] << 24) ^ ((uint32_t)self.mac[3] << 16) ^
          ((uint32_t)self.mac[4] << 8) ^ self.mac[5] ^ (now * 2654435761u);
    if (!rng) rng = 0x51A7F00Du;
    state = LST_SEARCH;
    endReason = LEND_NONE;
    searchStartedAt = now;
    stateAt = now;
    lastHelloAt = now - LINK_HELLO_MS;  // manda la primera baliza en el primer tick
    clearPeers();
    clearTxq();
    clearEvq();
  }

  // cambia el toggle Fair Lv 50 antes de invitar (solo en busqueda de combate)
  void setFairRule(bool fair) {
    if (fair) self.flags |= LINK_F_FAIR;
    else self.flags &= (uint8_t)~LINK_F_FAIR;
  }

  void stop(uint32_t now, bool sendBye = true) {
    if (sendBye && tx && (state == LST_INVITING || state == LST_CONNECTED || state == LST_REMATCH_WAIT)) {
      uint8_t p[LINK_BYE_LEN] = { 1 };
      sendRaw(peerMac, LMSG_BYE, sid, ++txSeq, rxSeq, p, LINK_BYE_LEN);
    }
    if (tx && !linkMacZero(peerMac)) tx->clearPeer(peerMac);
    state = LST_OFF;
    mode = LMODE_NONE;
    endReason = LEND_NONE;
    memset(peerMac, 0, sizeof(peerMac));
    peerName[0] = 0;
    sid = 0;
    myRematch = peerRematch = false;
    roundNum = 0;
    clearPeers();
    clearTxq();
    clearEvq();
    (void)now;
  }

  // volver al radar tras un fin o rechazo (mantiene el modo y la radio)
  void backToSearch(uint32_t now) {
    if (state == LST_OFF) return;
    if (tx && !linkMacZero(peerMac)) tx->clearPeer(peerMac);
    memset(peerMac, 0, sizeof(peerMac));
    peerName[0] = 0;
    sid = 0;
    txSeq = rxSeq = 0;
    myRematch = peerRematch = false;
    roundNum = 0;
    clearTxq();
    state = LST_SEARCH;
    endReason = LEND_NONE;
    searchStartedAt = now;
    stateAt = now;
    lastHelloAt = now - LINK_HELLO_MS;
  }

  // invitar a una placa del radar (indice 0..peerCount-1)
  bool invitePeer(uint8_t idx, uint32_t now) {
    if (state != LST_SEARCH || idx >= peerCount) return false;
    const LinkPeer &p = peers[idx];
    if (!p.canInvite(mode)) return false;
    peerAvatar = p.isGirl() ? 1 : 0;
    return inviteMac(p.mac, p.name, p.leadDex, p.leadShiny, p.leadLv, now);
  }

  bool inviteMac(const uint8_t mac[6], const char *name, int16_t dex, uint8_t shiny, uint8_t lv, uint32_t now) {
    if (state != LST_SEARCH || !tx || linkMacZero(mac) || linkMacEq(mac, self.mac)) return false;
    if (!tx->ensurePeer(mac)) return false;
    memcpy(peerMac, mac, 6);
    linkSanitizeName(peerName, sizeof(peerName), name, LINK_NAME_MAX);
    if (!peerName[0]) strcpy(peerName, "PLAYER");
    peerDex = linkClampDex(dex);
    peerShiny = shiny ? 1 : 0;
    peerLv = linkClampLv(lv);
    sessionFlags = (mode == LMODE_BATTLE) ? (uint8_t)(self.flags & LINK_F_FAIR) : 0;
    myNonce = linkNextRng(rng);
    if (!myNonce) myNonce = 1;
    sid = (uint16_t)((myNonce & 0xFFFFu) | 1u);
    txSeq = 0;
    rxSeq = 0;
    clearTxq();
    state = LST_INVITING;
    stateAt = now;
    lastRxAt = now;
    uint8_t pl[LINK_INVITE_LEN];
    packInvite(pl);
    sendReliable(LMSG_INVITE, pl, LINK_INVITE_LEN, now);
    return true;
  }

  // cancelar una invitacion saliente
  void cancelInvite(uint32_t now) {
    if (state != LST_INVITING) return;
    uint8_t p[LINK_BYE_LEN] = { 2 };
    sendRaw(peerMac, LMSG_BYE, sid, ++txSeq, rxSeq, p, LINK_BYE_LEN);
    backToSearch(now);
  }

  // aceptar una invitacion entrante (LST_INVITED)
  bool acceptInvite(uint32_t now) {
    if (state != LST_INVITED || !tx) return false;
    myNonce = linkNextRng(rng);
    if (!myNonce) myNonce = 1;
    uint8_t pl[LINK_ACCEPT_LEN];
    packAccept(pl);
    sendReliable(LMSG_ACCEPT, pl, LINK_ACCEPT_LEN, now);
    enterConnected(now);
    return true;
  }

  // rechazar una invitacion entrante (LST_INVITED)
  void declineInvite(uint32_t now, uint8_t reason = LDEC_USER) {
    if (state != LST_INVITED) return;
    uint8_t p[LINK_DECLINE_LEN] = { reason };
    sendRaw(peerMac, LMSG_DECLINE, sid, ++txSeq, rxSeq, p, LINK_DECLINE_LEN);
    backToSearch(now);
  }

  // pedir revancha / jugar otra vez desde LST_CONNECTED
  bool requestRematch(uint32_t now) {
    if (state != LST_CONNECTED && state != LST_REMATCH_WAIT) return false;
    if (!myRematch) {
      myRematch = true;
      myRematchNonce = linkNextRng(rng);
      if (!myRematchNonce) myRematchNonce = 1;
      uint8_t pl[LINK_REMATCH_LEN];
      pl[0] = 1;
      linkWriteU32(pl + 1, myRematchNonce);
      sendReliable(LMSG_REMATCH, pl, LINK_REMATCH_LEN, now);
    }
    state = LST_REMATCH_WAIT;
    stateAt = now;
    checkRematchReady(now);
    return true;
  }

  // enviar un mensaje de aplicacion (Ramas 2 y 3) dentro de una sesion conectada
  bool sendApp(uint8_t msgType, const uint8_t *payload, uint8_t len, bool reliable, uint32_t now) {
    if (!inSession() || !tx || len > LINK_APP_MAX) return false;
    if (reliable) return sendReliable(msgType, payload, len, now);
    return sendRaw(peerMac, msgType, sid, 0, rxSeq, payload, len);
  }

  // cerrar limpiamente la sesion conectada ("Listo")
  void finishSession(uint32_t now) {
    if (inSession() && tx) {
      uint8_t p[LINK_BYE_LEN] = { 1 };
      sendRaw(peerMac, LMSG_BYE, sid, ++txSeq, rxSeq, p, LINK_BYE_LEN);
    }
    endSession(LEND_BYE, now);
  }

  // recoger el siguiente evento para la UI
  bool popEvent(LinkEvent &out) {
    if (evHead == evTail) return false;
    out = evq[evHead];
    evHead = (uint8_t)((evHead + 1) % LINK_EVQ_MAX);
    return true;
  }

  // avanzar temporizadores (llamar desde loop)
  void tick(uint32_t now) {
    if (state == LST_OFF || state == LST_ENDED) return;

    // caducar placas del radar que dejaron de emitir
    if (state == LST_SEARCH) {
      expirePeers(now);
      if ((uint32_t)(now - lastHelloAt) >= LINK_HELLO_MS) {
        sendHello(false);
        lastHelloAt = now;
      }
      if ((uint32_t)(now - searchStartedAt) >= LINK_IDLE_MS) {
        endSession(LEND_IDLE, now);
        return;
      }
      return;
    }

    // reenvio de mensajes fiables
    for (uint8_t i = 0; i < LINK_TXQ_MAX; i++) {
      TxSlot &q = txq[i];
      if (!q.used) continue;
      if ((uint32_t)(now - q.sentAt) >= LINK_RESEND_MS) {
        if (q.tries >= LINK_RESEND_TRIES) {
          endSession(state == LST_INVITING ? LEND_TIMEOUT : LEND_LOST, now);
          return;
        }
        sendRaw(peerMac, q.type, sid, q.seq, rxSeq, q.payload, q.len);
        q.sentAt = now;
        q.tries++;
      }
    }

    // tiempos limite segun estado
    if (state == LST_INVITING || state == LST_INVITED) {
      if ((uint32_t)(now - lastHelloAt) >= LINK_HELLO_MS) {
        sendHello(true);  // avisamos ocupado a otras placas
        lastHelloAt = now;
      }
      if ((uint32_t)(now - stateAt) >= LINK_INVITE_MS) {
        if (state == LST_INVITED) declineInvite(now, LDEC_USER);
        else endSession(LEND_TIMEOUT, now);
        return;
      }
    } else if (inSession()) {
      if ((uint32_t)(now - lastPingAt) >= LINK_PING_MS) {
        sendRaw(peerMac, LMSG_PING, sid, 0, rxSeq, nullptr, 0);
        lastPingAt = now;
      }
      if ((uint32_t)(now - lastRxAt) >= LINK_SILENCE_MS) {
        endSession(LEND_LOST, now);
        return;
      }
    }
  }

  // procesar una trama recibida por radio (entrada no fiable)
  void onFrame(const uint8_t srcMac[6], const uint8_t *data, size_t len, uint32_t now) {
    if (state == LST_OFF || !srcMac || linkMacEq(srcMac, self.mac)) return;
    LinkHeader h;
    const uint8_t *pl = nullptr;
    if (!linkUnpackFrame(data, len, h, pl)) return;

    // HELLO se acepta incluso con otra version de protocolo (para avisar "Actualiza")
    if (h.type == LMSG_HELLO) {
      if (state == LST_SEARCH) handleHello(srcMac, h.ver, pl, h.len, now);
      return;
    }

    // el resto exige la misma version
    if (h.ver != LINK_PROTO_VER) {
      if (h.type == LMSG_INVITE && tx) {
        tx->ensurePeer(srcMac);
        uint8_t d[LINK_DECLINE_LEN] = { LDEC_VER };
        sendRaw(srcMac, LMSG_DECLINE, h.sid, 0, h.seq, d, LINK_DECLINE_LEN);
      }
      return;
    }

    // INVITE entrante
    if (h.type == LMSG_INVITE) {
      handleInvite(srcMac, h, pl, now);
      return;
    }

    // el resto solo vale si viene del par activo y con el sid de esta sesion
    if (state == LST_SEARCH || state == LST_ENDED) return;
    if (!linkMacEq(srcMac, peerMac) || h.sid != sid) return;

    lastRxAt = now;
    processAck(h.ack);

    // deduplicacion de mensajes fiables (seq != 0)
    bool isDup = false;
    if (h.seq != 0) {
      if (rxSeq != 0 && !linkSeqNewer(h.seq, rxSeq)) {
        isDup = true;
      } else {
        rxSeq = h.seq;
      }
    }

    bool replied = false;
    if (!isDup) {
      switch (h.type) {
        case LMSG_ACCEPT:
          replied = handleAccept(pl, h.len, now);
          break;
        case LMSG_DECLINE:
          handleDecline(pl, h.len, now);
          replied = true;
          break;
        case LMSG_BYE:
          endSession(LEND_BYE, now);
          replied = true;
          break;
        case LMSG_REMATCH:
          handleRematch(pl, h.len, now);
          break;
        case LMSG_PING:
        case LMSG_ACK:
          replied = true;
          break;
        default:
          if (inSession() && h.len <= LINK_APP_MAX) {
            LinkEvent ev;
            ev.kind = LEV_APP_MSG;
            ev.msgType = h.type;
            ev.len = h.len;
            if (h.len) memcpy(ev.data, pl, h.len);
            pushEvent(ev);
          }
          break;
      }
    }

    // acuse inmediato para cualquier trama fiable (incluso duplicada, por si se perdio el ACK anterior)
    if (h.seq != 0 && !replied && state != LST_OFF && state != LST_ENDED && state != LST_SEARCH) {
      sendRaw(peerMac, LMSG_ACK, sid, 0, rxSeq, nullptr, 0);
    }
  }

  // ms restantes de invitacion (para la barra de cuenta atras)
  uint32_t inviteLeftMs(uint32_t now) const {
    if (state != LST_INVITING && state != LST_INVITED) return 0;
    uint32_t el = (uint32_t)(now - stateAt);
    return el >= LINK_INVITE_MS ? 0 : LINK_INVITE_MS - el;
  }

private:
  void clearPeers() {
    for (uint8_t i = 0; i < LINK_PEERS_MAX; i++) peers[i] = LinkPeer{};
    peerCount = 0;
  }
  void clearTxq() {
    for (uint8_t i = 0; i < LINK_TXQ_MAX; i++) txq[i] = TxSlot{};
  }
  void clearEvq() { evHead = evTail = 0; }

  void pushEvent(const LinkEvent &ev) {
    uint8_t next = (uint8_t)((evTail + 1) % LINK_EVQ_MAX);
    if (next == evHead) evHead = (uint8_t)((evHead + 1) % LINK_EVQ_MAX);  // descarta el mas viejo
    evq[evTail] = ev;
    evTail = next;
  }

  void packHello(uint8_t out[LINK_HELLO_LEN], bool busy) const {
    uint8_t f = self.flags;
    if (busy) f |= LINK_F_BUSY;
    else f &= (uint8_t)~LINK_F_BUSY;
    out[0] = mode;
    out[1] = f;
    linkWriteU16(out + 2, (uint16_t)self.leadDex);
    out[4] = self.leadShiny ? 1 : 0;
    out[5] = self.leadLv;
    memset(out + 6, 0, LINK_NAME_MAX);
    strncpy((char *)(out + 6), self.name, LINK_NAME_MAX - 1);
  }

  void packInvite(uint8_t out[LINK_INVITE_LEN]) const {
    out[0] = mode;
    out[1] = (uint8_t)((sessionFlags & LINK_F_FAIR) | (self.flags & LINK_F_GIRL));
    linkWriteU32(out + 2, myNonce);
    linkWriteU16(out + 6, (uint16_t)self.leadDex);
    out[8] = self.leadShiny ? 1 : 0;
    out[9] = self.leadLv;
    memset(out + 10, 0, LINK_NAME_MAX);
    strncpy((char *)(out + 10), self.name, LINK_NAME_MAX - 1);
  }

  void packAccept(uint8_t out[LINK_ACCEPT_LEN]) const {
    linkWriteU32(out, myNonce);
    linkWriteU16(out + 4, (uint16_t)self.leadDex);
    out[6] = self.leadShiny ? 1 : 0;
    out[7] = self.leadLv;
    memset(out + 8, 0, LINK_NAME_MAX);
    strncpy((char *)(out + 8), self.name, LINK_NAME_MAX - 1);
  }

  void sendHello(bool busy) {
    if (!tx) return;
    uint8_t pl[LINK_HELLO_LEN];
    packHello(pl, busy);
    sendRaw(LINK_BCAST_MAC, LMSG_HELLO, 0, 0, 0, pl, LINK_HELLO_LEN);
  }

  bool sendRaw(const uint8_t mac[6], uint8_t type, uint16_t s, uint16_t seq, uint16_t ack,
               const uint8_t *payload, uint8_t len) {
    if (!tx) return false;
    uint8_t buf[LINK_FRAME_MAX];
    LinkHeader h;
    h.ver = LINK_PROTO_VER;
    h.type = type;
    h.sid = s;
    h.seq = seq;
    h.ack = ack;
    h.len = len;
    size_t n = linkPackFrame(buf, sizeof(buf), h, payload);
    if (!n) return false;
    return tx->send(mac, buf, n);
  }

  bool sendReliable(uint8_t type, const uint8_t *payload, uint8_t len, uint32_t now) {
    if (!tx || len > LINK_APP_MAX) return false;
    int slot = -1;
    for (uint8_t i = 0; i < LINK_TXQ_MAX; i++)
      if (!txq[i].used) { slot = i; break; }
    if (slot < 0) slot = 0;  // cola llena: reemplaza la ranura mas vieja
    txSeq++;
    if (!txSeq) txSeq = 1;  // 0 significa no fiable
    TxSlot &q = txq[slot];
    q.used = true;
    q.type = type;
    q.seq = txSeq;
    q.len = len;
    if (len && payload) memcpy(q.payload, payload, len);
    q.sentAt = now;
    q.tries = 1;
    return sendRaw(peerMac, type, sid, q.seq, rxSeq, payload, len);
  }

  void processAck(uint16_t ack) {
    if (!ack) return;
    for (uint8_t i = 0; i < LINK_TXQ_MAX; i++)
      if (txq[i].used && linkSeqAcked(txq[i].seq, ack)) txq[i].used = false;
  }

  void handleHello(const uint8_t srcMac[6], uint8_t ver, const uint8_t *pl, uint8_t len, uint32_t now) {
    if (len < LINK_HELLO_LEN) return;
    uint8_t m = pl[0];
    if (m != LMODE_BATTLE && m != LMODE_PLAYDATE) return;
    int idx = -1;
    for (uint8_t i = 0; i < peerCount; i++)
      if (linkMacEq(peers[i].mac, srcMac)) { idx = i; break; }
    if (idx < 0) {
      if (peerCount < LINK_PEERS_MAX) {
        idx = peerCount++;
      } else {
        // sustituye el mas antiguo
        idx = 0;
        for (uint8_t i = 1; i < LINK_PEERS_MAX; i++)
          if ((int32_t)(peers[i].lastSeen - peers[idx].lastSeen) < 0) idx = i;
      }
    }
    LinkPeer &p = peers[idx];
    memcpy(p.mac, srcMac, 6);
    p.protoVer = ver;
    p.mode = m;
    p.flags = pl[1];
    p.leadDex = linkClampDex((int16_t)linkReadU16(pl + 2));
    p.leadShiny = pl[4] ? 1 : 0;
    p.leadLv = linkClampLv(pl[5]);
    linkSanitizeName(p.name, sizeof(p.name), (const char *)(pl + 6), LINK_NAME_MAX);
    if (!p.name[0]) strcpy(p.name, "PLAYER");
    p.lastSeen = now;
    p.active = true;
  }

  void expirePeers(uint32_t now) {
    uint8_t w = 0;
    for (uint8_t i = 0; i < peerCount; i++) {
      if (peers[i].active && (uint32_t)(now - peers[i].lastSeen) <= LINK_PEER_TTL_MS) {
        if (w != i) peers[w] = peers[i];
        w++;
      }
    }
    for (uint8_t i = w; i < peerCount; i++) peers[i] = LinkPeer{};
    peerCount = w;
  }

  void handleInvite(const uint8_t srcMac[6], const LinkHeader &h, const uint8_t *pl, uint32_t now) {
    if (h.len < LINK_INVITE_LEN || h.sid == 0) return;
    uint8_t m = pl[0];
    if (m != LMODE_BATTLE && m != LMODE_PLAYDATE) return;

    // invitacion mutua simultanea con la misma placa: auto-aceptar sin bloqueo!
    if (state == LST_INVITING && linkMacEq(srcMac, peerMac)) {
      if (m != mode) {
        uint8_t d[LINK_DECLINE_LEN] = { LDEC_MODE };
        sendRaw(srcMac, LMSG_DECLINE, h.sid, 0, h.seq, d, LINK_DECLINE_LEN);
        return;
      }
      // el anfitrion (MAC menor) impone su sid y sessionFlags
      bool iHost = linkIsHost(self.mac, srcMac);
      if (!iHost) {
        sid = h.sid;
        sessionFlags = (uint8_t)(pl[1] & LINK_F_FAIR);
      }
      peerAvatar = (pl[1] & LINK_F_GIRL) ? 1 : 0;
      peerNonce = linkReadU32(pl + 2);
      peerDex = linkClampDex((int16_t)linkReadU16(pl + 6));
      peerShiny = pl[8] ? 1 : 0;
      peerLv = linkClampLv(pl[9]);
      linkSanitizeName(peerName, sizeof(peerName), (const char *)(pl + 10), LINK_NAME_MAX);
      if (!peerName[0]) strcpy(peerName, "PLAYER");
      rxSeq = h.seq;
      lastRxAt = now;
      uint8_t acc[LINK_ACCEPT_LEN];
      packAccept(acc);
      sendReliable(LMSG_ACCEPT, acc, LINK_ACCEPT_LEN, now);
      enterConnected(now);
      return;
    }

    // duplicado del mismo INVITE mientras ya estamos en LST_INVITED
    if (state == LST_INVITED && linkMacEq(srcMac, peerMac) && h.sid == sid) {
      lastRxAt = now;
      sendRaw(peerMac, LMSG_ACK, sid, 0, rxSeq, nullptr, 0);
      return;
    }

    // cualquier otro estado o modo distinto: rechazar
    if (state != LST_SEARCH || m != mode) {
      if (tx) {
        tx->ensurePeer(srcMac);
        uint8_t d[LINK_DECLINE_LEN] = { (uint8_t)(state != LST_SEARCH ? LDEC_BUSY : LDEC_MODE) };
        sendRaw(srcMac, LMSG_DECLINE, h.sid, 0, h.seq, d, LINK_DECLINE_LEN);
      }
      return;
    }

    if (!tx || !tx->ensurePeer(srcMac)) return;
    memcpy(peerMac, srcMac, 6);
    sid = h.sid;
    sessionFlags = (uint8_t)(pl[1] & LINK_F_FAIR);
    peerAvatar = (pl[1] & LINK_F_GIRL) ? 1 : 0;
    peerNonce = linkReadU32(pl + 2);
    peerDex = linkClampDex((int16_t)linkReadU16(pl + 6));
    peerShiny = pl[8] ? 1 : 0;
    peerLv = linkClampLv(pl[9]);
    linkSanitizeName(peerName, sizeof(peerName), (const char *)(pl + 10), LINK_NAME_MAX);
    if (!peerName[0]) strcpy(peerName, "PLAYER");
    txSeq = 0;
    rxSeq = h.seq;
    clearTxq();
    state = LST_INVITED;
    stateAt = now;
    lastRxAt = now;
    sendRaw(peerMac, LMSG_ACK, sid, 0, rxSeq, nullptr, 0);
    LinkEvent ev;
    ev.kind = LEV_INVITED;
    pushEvent(ev);
  }

  bool handleAccept(const uint8_t *pl, uint8_t len, uint32_t now) {
    if (state != LST_INVITING || len < LINK_ACCEPT_LEN) return false;
    peerNonce = linkReadU32(pl);
    peerDex = linkClampDex((int16_t)linkReadU16(pl + 4));
    peerShiny = pl[6] ? 1 : 0;
    peerLv = linkClampLv(pl[7]);
    linkSanitizeName(peerName, sizeof(peerName), (const char *)(pl + 8), LINK_NAME_MAX);
    if (!peerName[0]) strcpy(peerName, "PLAYER");
    enterConnected(now);
    return false;  // deja mandar el ACK del ACCEPT
  }

  void handleDecline(const uint8_t *pl, uint8_t len, uint32_t now) {
    if (state != LST_INVITING) return;
    uint8_t r = (len >= 1) ? pl[0] : (uint8_t)LDEC_USER;
    uint8_t er = r == LDEC_BUSY ? LEND_BUSY : r == LDEC_MODE ? LEND_MODE : r == LDEC_VER ? LEND_VER : LEND_DECLINED;
    endSession(er, now);
  }

  void handleRematch(const uint8_t *pl, uint8_t len, uint32_t now) {
    if (!inSession() || len < LINK_REMATCH_LEN) return;
    if (!pl[0]) {
      endSession(LEND_BYE, now);
      return;
    }
    peerRematch = true;
    peerRematchNonce = linkReadU32(pl + 1);
    if (!myRematch) {
      LinkEvent ev;
      ev.kind = LEV_REMATCH_PEER;
      pushEvent(ev);
    }
    checkRematchReady(now);
  }

  void checkRematchReady(uint32_t now) {
    if (!myRematch || !peerRematch) return;
    myNonce = myRematchNonce;
    peerNonce = peerRematchNonce;
    sharedSeed = isHost ? linkSharedSeed(myNonce, peerNonce) : linkSharedSeed(peerNonce, myNonce);
    myRematch = peerRematch = false;
    roundNum++;
    state = LST_CONNECTED;
    stateAt = now;
    LinkEvent ev;
    ev.kind = LEV_REMATCH_GO;
    pushEvent(ev);
  }

  void enterConnected(uint32_t now) {
    isHost = linkIsHost(self.mac, peerMac);
    sharedSeed = isHost ? linkSharedSeed(myNonce, peerNonce) : linkSharedSeed(peerNonce, myNonce);
    myRematch = peerRematch = false;
    roundNum = 1;
    state = LST_CONNECTED;
    stateAt = now;
    lastRxAt = now;
    lastPingAt = now;
    LinkEvent ev;
    ev.kind = LEV_CONNECTED;
    pushEvent(ev);
  }

  void endSession(uint8_t reason, uint32_t now) {
    if (state == LST_OFF || state == LST_ENDED) return;
    clearTxq();
    state = LST_ENDED;
    endReason = reason;
    stateAt = now;
    LinkEvent ev;
    ev.kind = LEV_ENDED;
    ev.endReason = reason;
    pushEvent(ev);
  }
};

// ---------- LinkBot: segunda LinkSession real en memoria (pruebas con una sola placa) ----------

enum LinkBotBehavior : uint8_t {
  BOT_ACCEPT = 0,   // acepta invitaciones tras 700 ms y acepta revanchas
  BOT_DECLINE = 1,  // rechaza invitaciones tras 700 ms
  BOT_INVITE = 2,   // invita al jugador en cuanto lo ve en el radar
  BOT_DROP = 3,     // acepta y corta el envio tras 1,5 s (prueba perdida de conexion)
};

// gancho opcional para logica de aplicacion del bot (Rama 3: PvpBot en pvp.h)
struct LinkBotApp {
  virtual ~LinkBotApp() {}
  virtual void reset() {}
  virtual void onEvent(LinkSession &sess, const LinkEvent &ev, uint32_t now) = 0;
  virtual void onTick(LinkSession &sess, uint32_t now) = 0;
};

struct LinkBot {
  struct PipeTx : LinkTransport {
    struct Frame {
      uint8_t src[6];
      uint8_t dst[6];
      uint8_t len;
      uint8_t data[LINK_FRAME_MAX];
    };
    static constexpr uint8_t QCAP = 12;
    Frame q[QCAP];
    uint8_t head = 0, tail = 0;
    uint8_t srcMac[6] = { 0 };
    bool muted = false;

    bool send(const uint8_t mac[6], const uint8_t *data, size_t len) override {
      if (muted || !data || len == 0 || len > LINK_FRAME_MAX) return false;
      uint8_t next = (uint8_t)((tail + 1) % QCAP);
      if (next == head) return false;
      Frame &f = q[tail];
      memcpy(f.src, srcMac, 6);
      memcpy(f.dst, mac, 6);
      f.len = (uint8_t)len;
      memcpy(f.data, data, len);
      tail = next;
      return true;
    }
    bool pop(Frame &out) {
      if (head == tail) return false;
      out = q[head];
      head = (uint8_t)((head + 1) % QCAP);
      return true;
    }
    void clear() { head = tail = 0; }
  };

  bool enabled = false;
  uint8_t behavior = BOT_ACCEPT;
  LinkSession sess;
  PipeTx toBot;    // tramas que el jugador manda al bot
  PipeTx toPlayer; // tramas que el bot manda al jugador
  uint32_t actAt = 0;
  bool actPending = false;
  uint32_t dropAt = 0;
  // estado del bot en citas de juego (Rama 2)
  uint8_t botBond = 60;
  uint8_t botFavBerry = 0;
  bool pdReadyPending = false;
  uint32_t pdReadyAt = 0;
  bool pdBotReady = false;
  bool pdPeerReady = false;
  bool pdRunning = false;
  uint32_t pdNextEmoteAt = 0;
  uint8_t pdEmoteSeq = 0;
  LinkBotApp *app = nullptr;  // logica opcional para combates (pvp.h: PvpBot)

  void start(uint8_t linkMode, uint8_t beh, uint32_t now, const char *botName = "PIKABOT", int16_t dex = 25,
             uint8_t lv = 30, uint8_t bond = 60) {
    enabled = true;
    behavior = beh;
    actPending = false;
    dropAt = 0;
    botBond = bond > 100 ? 100 : bond;
    botFavBerry = 0;
    pdReadyPending = pdBotReady = pdPeerReady = pdRunning = false;
    pdReadyAt = pdNextEmoteAt = 0;
    pdEmoteSeq = 0;
    if (app) app->reset();
    toBot.clear();
    toPlayer.clear();
    toBot.muted = false;
    toPlayer.muted = false;
    memcpy(toPlayer.srcMac, LINK_BOT_MAC, 6);

    LinkIdentity id;
    memcpy(id.mac, LINK_BOT_MAC, 6);
    linkSanitizeName(id.name, sizeof(id.name), botName, LINK_NAME_MAX);
    id.leadDex = dex;
    id.leadShiny = 0;
    id.leadLv = lv;
    id.flags = LINK_F_ALL_ART;
    sess.start(&toPlayer, id, linkMode, now, now ^ 0xB07BEEFu);
  }

  void stop(uint32_t now) {
    if (enabled) sess.stop(now, false);
    enabled = false;
    actPending = false;
    pdReadyPending = pdBotReady = pdPeerReady = pdRunning = false;
    if (app) app->reset();
    toBot.clear();
    toPlayer.clear();
  }

  // entrega tramas entre player y bot y ejecuta la logica del bot
  void step(LinkSession &player, uint32_t now) {
    if (!enabled) return;
    memcpy(toBot.srcMac, player.self.mac, 6);

    // 1. vacia tramas jugador -> bot
    PipeTx::Frame f;
    while (toBot.pop(f)) {
      if (linkMacEq(f.dst, LINK_BCAST_MAC) || linkMacEq(f.dst, LINK_BOT_MAC))
        sess.onFrame(f.src, f.data, f.len, now);
    }

    // 2. avanza el bot
    sess.tick(now);

    // 3. reacciones del bot a eventos
    LinkEvent ev;
    while (sess.popEvent(ev)) {
      if (ev.kind == LEV_INVITED) {
        actPending = true;
        actAt = now + 700;
      } else if (ev.kind == LEV_CONNECTED || ev.kind == LEV_REMATCH_GO) {
        if (ev.kind == LEV_CONNECTED && behavior == BOT_DROP) dropAt = now + 1500;
        pdBotReady = pdPeerReady = pdRunning = false;
        pdNextEmoteAt = 0;
        if (sess.mode == LMODE_PLAYDATE) {
          pdReadyPending = true;
          pdReadyAt = now + 800;
        }
      } else if (ev.kind == LEV_REMATCH_PEER) {
        actPending = true;
        actAt = now + 500;
      } else if (ev.kind == LEV_APP_MSG && sess.mode == LMODE_PLAYDATE) {
        if (ev.msgType == LMSG_PD_READY && ev.len >= 19) {
          pdPeerReady = true;
        } else if (ev.msgType == LMSG_PD_START && ev.len >= 4) {
          pdRunning = true;
          pdNextEmoteAt = now + 6000;
        }
      } else if (ev.kind == LEV_ENDED) {
        pdReadyPending = pdBotReady = pdPeerReady = pdRunning = false;
        // vuelve al radar por si el jugador prueba de nuevo
        if (sess.state == LST_ENDED) sess.backToSearch(now);
      }
      if (app) app->onEvent(sess, ev, now);
    }

    // cita de juego: el bot manda su PD_READY y, si es anfitrion, arranca la escena con PD_START
    if (sess.inSession() && sess.mode == LMODE_PLAYDATE) {
      if (pdReadyPending && (int32_t)(now - pdReadyAt) >= 0) {
        pdReadyPending = false;
        pdBotReady = true;
        uint8_t pl[19];
        memset(pl, 0, sizeof(pl));
        linkWriteU16(pl, (uint16_t)sess.self.leadDex);
        pl[2] = sess.self.leadShiny ? 1 : 0;
        pl[3] = sess.self.leadLv;
        pl[4] = botBond;
        pl[5] = botFavBerry;
        pl[6] = 1;  // PD_F_REWARD_OK
        strncpy((char *)(pl + 7), sess.self.name, LINK_NAME_MAX - 1);
        sess.sendApp(LMSG_PD_READY, pl, sizeof(pl), true, now);
      }
      if (pdBotReady && pdPeerReady && !pdRunning && sess.isHost) {
        uint8_t st[4];
        linkWriteU32(st, sess.sharedSeed);
        sess.sendApp(LMSG_PD_START, st, sizeof(st), true, now);
        pdRunning = true;
        pdNextEmoteAt = now + 6000;
      }
      if (pdRunning && pdNextEmoteAt && (int32_t)(now - pdNextEmoteAt) >= 0) {
        uint8_t em[2] = { (uint8_t)(pdEmoteSeq % 3), pdEmoteSeq };
        pdEmoteSeq++;
        sess.sendApp(LMSG_PD_EMOTE, em, sizeof(em), false, now);
        pdNextEmoteAt = now + 7000;
      }
    }

    if (app && sess.inSession()) app->onTick(sess, now);

    // accion retardada (aceptar / rechazar / revancha)
    if (actPending && (int32_t)(now - actAt) >= 0) {
      actPending = false;
      if (sess.state == LST_INVITED) {
        if (behavior == BOT_DECLINE) sess.declineInvite(now);
        else sess.acceptInvite(now);
      } else if (sess.inSession() && sess.peerRematch) {
        sess.requestRematch(now);
      }
    }

    // modo BOT_INVITE: invita al jugador en cuanto lo ve
    if (behavior == BOT_INVITE && sess.state == LST_SEARCH && sess.peerCount > 0 && sess.peers[0].canInvite(sess.mode)) {
      sess.invitePeer(0, now);
    }

    // modo BOT_DROP: silencia al bot tras 1,5 s conectado
    if (behavior == BOT_DROP && dropAt && (int32_t)(now - dropAt) >= 0) {
      toPlayer.muted = true;
    }

    // 4. vacia tramas bot -> jugador
    while (toPlayer.pop(f)) {
      if (linkMacEq(f.dst, LINK_BCAST_MAC) || linkMacEq(f.dst, player.self.mac))
        player.onFrame(f.src, f.data, f.len, now);
    }
  }
};
