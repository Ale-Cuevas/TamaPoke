// Protocolo de enlace multijugador (link_proto.h, docs/LINK.md) y nombre de entrenador ("tname").
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../link_proto.h"
#include "../pet.h"
#include <vector>

namespace {

// red falsa en memoria entre dos LinkSession, con perdida y duplicados opcionales
struct FakeNet {
  struct Pkt {
    uint8_t src[6];
    uint8_t dst[6];
    std::vector<uint8_t> data;
  };
  struct Endpoint : LinkTransport {
    FakeNet *net = nullptr;
    uint8_t mac[6] = { 0 };
    bool send(const uint8_t dst[6], const uint8_t *data, size_t len) override {
      if (!net || !data || !len) return false;
      net->enqueue(mac, dst, data, len);
      return true;
    }
  };

  Endpoint epA, epB;
  std::vector<Pkt> q;
  uint8_t dropPct = 0;
  uint8_t dupPct = 0;
  bool severed = false;
  uint32_t rng = 0xCAFEBABEu;

  FakeNet() {
    uint8_t ma[6] = { 0x10, 0x00, 0x00, 0x00, 0x00, 0x01 };
    uint8_t mb[6] = { 0x20, 0x00, 0x00, 0x00, 0x00, 0x02 };
    epA.net = this;
    epB.net = this;
    memcpy(epA.mac, ma, 6);
    memcpy(epB.mac, mb, 6);
  }

  void enqueue(const uint8_t src[6], const uint8_t dst[6], const uint8_t *data, size_t len) {
    if (severed) return;
    if (dropPct && (linkNextRng(rng) % 100) < dropPct) return;
    Pkt p;
    memcpy(p.src, src, 6);
    memcpy(p.dst, dst, 6);
    p.data.assign(data, data + len);
    q.push_back(p);
    if (dupPct && (linkNextRng(rng) % 100) < dupPct) q.push_back(p);
  }

  void deliver(LinkSession &a, LinkSession &b, uint32_t now) {
    // entrega en rondas para que las respuestas (ACK/ACCEPT) tambien avancen
    for (int pass = 0; pass < 4 && !q.empty(); pass++) {
      std::vector<Pkt> cur;
      cur.swap(q);
      for (const Pkt &p : cur) {
        if ((linkMacEq(p.dst, LINK_BCAST_MAC) || linkMacEq(p.dst, epA.mac)) && !linkMacEq(p.src, epA.mac))
          a.onFrame(p.src, p.data.data(), p.data.size(), now);
        if ((linkMacEq(p.dst, LINK_BCAST_MAC) || linkMacEq(p.dst, epB.mac)) && !linkMacEq(p.src, epB.mac))
          b.onFrame(p.src, p.data.data(), p.data.size(), now);
      }
    }
  }
};

static LinkIdentity makeId(const uint8_t mac[6], const char *name, int16_t dex, uint8_t lv) {
  LinkIdentity id;
  memcpy(id.mac, mac, 6);
  strncpy(id.name, name, sizeof(id.name) - 1);
  id.leadDex = dex;
  id.leadLv = lv;
  id.flags = LINK_F_ALL_ART;
  return id;
}

}  // namespace

TEST(link, trama_empaqueta_desempaqueta_y_rechaza_basura) {
  uint8_t buf[LINK_FRAME_MAX];
  uint8_t payload[5] = { 1, 2, 3, 4, 5 };
  LinkHeader h;
  h.ver = LINK_PROTO_VER;
  h.type = LMSG_PING;
  h.sid = 0x1234;
  h.seq = 7;
  h.ack = 5;
  h.len = 5;
  size_t n = linkPackFrame(buf, sizeof(buf), h, payload);
  CHECK_EQ(n, (size_t)(LINK_HDR_LEN + 5));
  CHECK(n <= LINK_FRAME_MAX);

  LinkHeader out;
  const uint8_t *pl = nullptr;
  CHECK(linkUnpackFrame(buf, n, out, pl));
  CHECK_EQ(out.ver, h.ver);
  CHECK_EQ(out.type, h.type);
  CHECK_EQ(out.sid, h.sid);
  CHECK_EQ(out.seq, h.seq);
  CHECK_EQ(out.ack, h.ack);
  CHECK_EQ(out.len, h.len);
  CHECK_EQ(memcmp(pl, payload, 5), 0);

  // magia mala
  buf[0] = 'X';
  CHECK(!linkUnpackFrame(buf, n, out, pl));
  buf[0] = LINK_MAGIC0;
  // truncada
  CHECK(!linkUnpackFrame(buf, n - 1, out, pl));
  CHECK(!linkUnpackFrame(buf, LINK_HDR_LEN - 1, out, pl));
  // longitud declarada mayor que el maximo ESP-NOW v1
  buf[10] = LINK_PAYLOAD_MAX + 1;
  CHECK(!linkUnpackFrame(buf, sizeof(buf), out, pl));
}

TEST(link, saneado_de_entradas_no_fiables) {
  char out[LINK_NAME_MAX];
  linkSanitizeName(out, sizeof(out), "al\x01\xFF""e-1.  ", 20);
  CHECK_EQ(std::string(out), std::string("ALE-1."));
  // sin NUL en origen: acotado a srcMax
  char raw[12];
  memset(raw, 'a', sizeof(raw));
  linkSanitizeName(out, sizeof(out), raw, sizeof(raw));
  CHECK_EQ(strlen(out), (size_t)(LINK_NAME_MAX - 1));
  CHECK_EQ(std::string(out), std::string("AAAAAAAAAAA"));

  CHECK_EQ(linkClampDex(0), (int16_t)0);
  CHECK_EQ(linkClampDex(-5), (int16_t)0);
  CHECK_EQ(linkClampDex(DEX_COUNT + 1), (int16_t)0);
  CHECK_EQ(linkClampDex(25), (int16_t)25);
  CHECK_EQ(linkClampLv(0), (uint8_t)1);
  CHECK_EQ(linkClampLv(200), (uint8_t)100);
}

TEST(link, anfitrion_por_mac_y_semilla_compartida) {
  uint8_t a[6] = { 0x10, 0, 0, 0, 0, 1 };
  uint8_t b[6] = { 0x10, 0, 0, 0, 0, 2 };
  CHECK(linkIsHost(a, b));
  CHECK(!linkIsHost(b, a));
  uint32_t s1 = linkSharedSeed(0x11223344u, 0x55667788u);
  uint32_t s2 = linkSharedSeed(0x11223344u, 0x55667788u);
  uint32_t s3 = linkSharedSeed(0x55667788u, 0x11223344u);
  CHECK(s1 != 0);
  CHECK_EQ(s1, s2);
  CHECK(s1 != s3);
}

TEST(link, descubrimiento_caducidad_y_filtros_de_modo_y_version) {
  FakeNet net;
  LinkSession a, b;
  uint32_t t = 1000;
  a.start(&net.epA, makeId(net.epA.mac, "ALE", 25, 40), LMODE_BATTLE, t, 111);
  b.start(&net.epB, makeId(net.epB.mac, "LUCIA", 6, 55), LMODE_BATTLE, t, 222);

  a.tick(t);
  b.tick(t);
  net.deliver(a, b, t);

  CHECK_EQ(a.peerCount, (uint8_t)1);
  CHECK_EQ(b.peerCount, (uint8_t)1);
  CHECK_EQ(std::string(a.peers[0].name), std::string("LUCIA"));
  CHECK_EQ(a.peers[0].leadDex, (int16_t)6);
  CHECK(a.peers[0].canInvite(LMODE_BATTLE));

  // si B deja de emitir, caduca tras LINK_PEER_TTL_MS
  t += LINK_PEER_TTL_MS + 100;
  a.tick(t);
  CHECK_EQ(a.peerCount, (uint8_t)0);

  // otro modo: se ve en el radar pero no se puede invitar
  b.start(&net.epB, makeId(net.epB.mac, "LUCIA", 6, 55), LMODE_PLAYDATE, t, 333);
  b.tick(t);
  net.deliver(a, b, t);
  CHECK_EQ(a.peerCount, (uint8_t)1);
  CHECK(a.peers[0].modeMismatch(LMODE_BATTLE));
  CHECK(!a.peers[0].canInvite(LMODE_BATTLE));
  CHECK(!a.invitePeer(0, t));

  // otra version de protocolo: sale con verMismatch y no se puede invitar
  uint8_t badHello[LINK_FRAME_MAX];
  LinkHeader h;
  h.ver = LINK_PROTO_VER + 1;
  h.type = LMSG_HELLO;
  h.len = LINK_HELLO_LEN;
  uint8_t pl[LINK_HELLO_LEN] = {};
  pl[0] = LMODE_BATTLE;
  linkWriteU16(pl + 2, 1);
  pl[5] = 10;
  strcpy((char *)(pl + 6), "OLD");
  size_t fn = linkPackFrame(badHello, sizeof(badHello), h, pl);
  uint8_t macC[6] = { 0x30, 0, 0, 0, 0, 3 };
  a.onFrame(macC, badHello, fn, t);
  CHECK_EQ(a.peerCount, (uint8_t)2);
  CHECK(a.peers[1].verMismatch());
  CHECK(!a.peers[1].canInvite(LMODE_BATTLE));
}

TEST(link, invitacion_aceptar_con_perdida_del_20_por_ciento_y_duplicados) {
  FakeNet net;
  net.dropPct = 20;
  net.dupPct = 25;
  LinkSession a, b;
  uint32_t t = 1000;
  a.start(&net.epA, makeId(net.epA.mac, "ALE", 25, 40), LMODE_BATTLE, t, 1001);
  a.setFairRule(true);
  b.start(&net.epB, makeId(net.epB.mac, "LUCIA", 150, 80), LMODE_BATTLE, t, 2002);

  // espera descubrimiento con perdida
  for (int i = 0; i < 40 && a.peerCount == 0; i++) {
    t += 200;
    a.tick(t);
    b.tick(t);
    net.deliver(a, b, t);
  }
  CHECK_EQ(a.peerCount, (uint8_t)1);
  CHECK(a.invitePeer(0, t));
  CHECK_EQ(a.state, (uint8_t)LST_INVITING);

  bool bAccepted = false;
  for (int i = 0; i < 80 && !(a.state == LST_CONNECTED && b.state == LST_CONNECTED); i++) {
    t += 100;
    a.tick(t);
    b.tick(t);
    net.deliver(a, b, t);
    if (!bAccepted && b.state == LST_INVITED) {
      CHECK(b.battleFair());
      CHECK(b.acceptInvite(t));
      bAccepted = true;
    }
  }
  CHECK_EQ(a.state, (uint8_t)LST_CONNECTED);
  CHECK_EQ(b.state, (uint8_t)LST_CONNECTED);
  CHECK(a.isHost && !b.isHost);
  CHECK_EQ(a.sharedSeed, b.sharedSeed);
  CHECK(a.sharedSeed != 0);
  CHECK(a.battleFair() && b.battleFair());
  CHECK_EQ(a.roundNum, (uint16_t)1);

  // mensaje de aplicacion fiable: se entrega exactamente una vez pese a duplicados
  uint8_t payload[4] = { 0xDE, 0xAD, 0xBE, 0xEF };
  CHECK(a.sendApp(LMSG_BT_TEAM, payload, 4, true, t));
  int gotApp = 0;
  for (int i = 0; i < 40; i++) {
    t += 100;
    a.tick(t);
    b.tick(t);
    net.deliver(a, b, t);
    LinkEvent ev;
    while (b.popEvent(ev)) {
      if (ev.kind == LEV_APP_MSG && ev.msgType == LMSG_BT_TEAM) {
        CHECK_EQ(ev.len, (uint8_t)4);
        CHECK_EQ(memcmp(ev.data, payload, 4), 0);
        gotApp++;
      }
    }
  }
  CHECK_EQ(gotApp, 1);

  // revancha: ambos piden revancha -> ronda 2 con nueva semilla igual en las dos placas
  uint32_t seed1 = a.sharedSeed;
  CHECK(a.requestRematch(t));
  CHECK(b.requestRematch(t));
  for (int i = 0; i < 50 && !(a.roundNum == 2 && b.roundNum == 2); i++) {
    t += 100;
    a.tick(t);
    b.tick(t);
    net.deliver(a, b, t);
  }
  CHECK_EQ(a.roundNum, (uint16_t)2);
  CHECK_EQ(b.roundNum, (uint16_t)2);
  CHECK_EQ(a.sharedSeed, b.sharedSeed);
  CHECK(a.sharedSeed != seed1);
}

TEST(link, invitacion_mutua_simultanea_no_bloquea) {
  FakeNet net;
  LinkSession a, b;
  uint32_t t = 500;
  a.start(&net.epA, makeId(net.epA.mac, "ALE", 1, 10), LMODE_PLAYDATE, t, 77);
  b.start(&net.epB, makeId(net.epB.mac, "LUCIA", 4, 12), LMODE_PLAYDATE, t, 88);
  a.tick(t);
  b.tick(t);
  net.deliver(a, b, t);
  // los dos invitan a la vez antes de entregar nada
  CHECK(a.invitePeer(0, t));
  CHECK(b.invitePeer(0, t));
  for (int i = 0; i < 10; i++) {
    t += 50;
    net.deliver(a, b, t);
    a.tick(t);
    b.tick(t);
  }
  CHECK_EQ(a.state, (uint8_t)LST_CONNECTED);
  CHECK_EQ(b.state, (uint8_t)LST_CONNECTED);
  CHECK_EQ(a.sharedSeed, b.sharedSeed);
}

TEST(link, silencio_corta_ambos_lados_en_LINK_SILENCE_MS) {
  FakeNet net;
  LinkSession a, b;
  uint32_t t = 1000;
  a.start(&net.epA, makeId(net.epA.mac, "ALE", 25, 20), LMODE_BATTLE, t, 11);
  b.start(&net.epB, makeId(net.epB.mac, "LUCIA", 25, 20), LMODE_BATTLE, t, 22);
  a.tick(t); b.tick(t); net.deliver(a, b, t);
  a.invitePeer(0, t); net.deliver(a, b, t);
  b.acceptInvite(t); net.deliver(a, b, t);
  CHECK_EQ(a.state, (uint8_t)LST_CONNECTED);
  CHECK_EQ(b.state, (uint8_t)LST_CONNECTED);

  // se corta la radio
  net.severed = true;
  for (int i = 0; i < 60; i++) {
    t += 100;
    a.tick(t);
    b.tick(t);
  }
  CHECK_EQ(a.state, (uint8_t)LST_ENDED);
  CHECK_EQ(b.state, (uint8_t)LST_ENDED);
  CHECK_EQ(a.endReason, (uint8_t)LEND_LOST);
  CHECK_EQ(b.endReason, (uint8_t)LEND_LOST);
}

TEST(link, linkbot_flujo_completo_aceptar_revancha_rechazar_y_corte) {
  LinkSession player;
  LinkBot bot;
  uint32_t t = 1000;
  uint8_t myMac[6] = { 0x10, 0x20, 0x30, 0x40, 0x50, 0x60 };
  bot.start(LMODE_PLAYDATE, BOT_ACCEPT, t, "PIKABOT", 25, 30);
  player.start(&bot.toBot, makeId(myMac, "ALE", 4, 18), LMODE_PLAYDATE, t, 999);

  for (int i = 0; i < 15 && player.peerCount == 0; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK_EQ(player.peerCount, (uint8_t)1);
  CHECK_EQ(std::string(player.peers[0].name), std::string("PIKABOT"));
  CHECK(player.invitePeer(0, t));
  for (int i = 0; i < 20 && player.state != LST_CONNECTED; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK_EQ(player.state, (uint8_t)LST_CONNECTED);
  CHECK_EQ(player.sharedSeed, bot.sess.sharedSeed);

  // revancha con el bot
  CHECK(player.requestRematch(t));
  for (int i = 0; i < 20 && player.roundNum < 2; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK_EQ(player.roundNum, (uint16_t)2);
  CHECK_EQ(player.sharedSeed, bot.sess.sharedSeed);

  // modo BOT_DECLINE
  bot.start(LMODE_BATTLE, BOT_DECLINE, t, "NOPEBOT", 6, 50);
  player.start(&bot.toBot, makeId(myMac, "ALE", 4, 18), LMODE_BATTLE, t, 555);
  for (int i = 0; i < 15 && player.peerCount == 0; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK(player.invitePeer(0, t));
  for (int i = 0; i < 20 && player.state != LST_ENDED; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK_EQ(player.endReason, (uint8_t)LEND_DECLINED);

  // modo BOT_DROP: pierde conexion tras el silencio
  bot.start(LMODE_BATTLE, BOT_DROP, t, "DROPBOT", 6, 50);
  player.start(&bot.toBot, makeId(myMac, "ALE", 4, 18), LMODE_BATTLE, t, 777);
  for (int i = 0; i < 15 && player.peerCount == 0; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK(player.invitePeer(0, t));
  for (int i = 0; i < 100 && player.state != LST_ENDED; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK_EQ(player.endReason, (uint8_t)LEND_LOST);
}

TEST(link, nombre_de_entrenador_persiste_en_nvs) {
  mockNvsReset();
  mockSetMillis(1000);
  Pet p;
  p.begin();
  p.chooseStarter(1);
  CHECK_EQ(std::string(p.trainerName), std::string(""));
  p.setTrainerName("ale-99!");
  CHECK_EQ(std::string(p.trainerName), std::string("ALE-99"));

  Pet p2;
  p2.begin();
  CHECK_EQ(std::string(p2.trainerName), std::string("ALE-99"));
}

TEST(link, avatar_de_entrenador_persiste_y_viaja_en_link) {
  // Persistencia en NVS ("tava"): por defecto 0 (chico), guarda 1 (chica) y vuelve a 0
  mockNvsReset();
  mockSetMillis(1000);
  Pet p;
  p.begin();
  CHECK_EQ(p.trainerAvatar, (uint8_t)0);
  p.setTrainerAvatar(1);
  CHECK_EQ(p.trainerAvatar, (uint8_t)1);
  {
    Pet p2;
    p2.begin();
    CHECK_EQ(p2.trainerAvatar, (uint8_t)1);
    p2.setTrainerAvatar(0);
  }
  {
    Pet p3;
    p3.begin();
    CHECK_EQ(p3.trainerAvatar, (uint8_t)0);
  }

  // Enlace: LINK_F_GIRL viaja en HELLO e INVITE sin interferir con LINK_F_FAIR
  FakeNet net;
  LinkSession a, b;
  uint32_t t = 1000;
  LinkIdentity idA = makeId(net.epA.mac, "LEAF", 1, 20);
  idA.flags |= LINK_F_GIRL;
  LinkIdentity idB = makeId(net.epB.mac, "RED", 4, 20);
  a.start(&net.epA, idA, LMODE_BATTLE, t, 11);
  b.start(&net.epB, idB, LMODE_BATTLE, t, 22);
  a.tick(t); b.tick(t); net.deliver(a, b, t);
  CHECK_EQ(a.peerCount, (uint8_t)1);
  CHECK_EQ(b.peerCount, (uint8_t)1);
  CHECK(!a.peers[0].isGirl());
  CHECK(b.peers[0].isGirl());

  CHECK(a.invitePeer(0, t));
  net.deliver(a, b, t);
  CHECK_EQ(b.state, (uint8_t)LST_INVITED);
  CHECK_EQ(b.peerAvatar, (uint8_t)1);
  CHECK(!b.battleFair());
  CHECK_EQ(a.peerAvatar, (uint8_t)0);
}
