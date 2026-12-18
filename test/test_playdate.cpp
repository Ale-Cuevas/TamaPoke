// Tests de citas de juego 1v1 (docs/LINK.md §4, playdate.h, Pet::playdateDone, EGO_FRIEND)
#include <string.h>
#include "framework.h"
#include "../playdate.h"
#include "../pet.h"

static bool kantoOnly(int16_t d) { return d >= 1 && d <= 151; }

TEST(playdate, bloque_nvs_lnk_crc_y_cambio_de_dia) {
  LinkDaySave d;
  linkDayInit(d);
  CHECK(linkDayValid(d));
  CHECK_EQ(linkPlaydatesLeft(d, 100), PLAYDATE_REWARD_CAP_DAY);
  CHECK_EQ(linkBattlesLeft(d, 100), PVP_REWARD_CAP_DAY);

  linkDayRollover(d, 100);
  d.playdatesToday = 2;
  d.battlesToday = 1;
  linkDaySeal(d);
  CHECK(linkDayValid(d));
  CHECK_EQ(linkPlaydatesLeft(d, 100), PLAYDATE_REWARD_CAP_DAY - 2);
  CHECK_EQ(linkBattlesLeft(d, 100), PVP_REWARD_CAP_DAY - 1);

  // dia siguiente: el contador disponible vuelve al maximo sin tocar el struct
  CHECK_EQ(linkPlaydatesLeft(d, 101), PLAYDATE_REWARD_CAP_DAY);
  linkDayRollover(d, 101);
  CHECK_EQ(d.playdatesToday, 0);
  CHECK_EQ(d.battlesToday, 0);
  CHECK_EQ(d.day, 101u);

  // corrupcion de 1 bit: invalido
  linkDaySeal(d);
  d.playdatesToday ^= 1;
  CHECK(!linkDayValid(d));
}

TEST(playdate, tramas_empaquetado_y_saneado) {
  PlaydatePetInfo in;
  in.dex = 25;
  in.shiny = 7;
  in.lv = 150;       // fuera de rango -> 100
  in.bond = 200;     // fuera de rango -> 100
  in.favBerry = 3;   // amarilla (BERRY_GONE) -> naranja (5)
  in.flags = PD_F_REWARD_OK;
  strcpy(in.nick, "pika!@#");

  uint8_t buf[PD_READY_LEN];
  pdPackReady(buf, in);

  PlaydatePetInfo out;
  CHECK(pdUnpackReady(buf, sizeof(buf), out));
  CHECK_EQ(out.dex, 25);
  CHECK_EQ(out.shiny, 1);
  CHECK_EQ(out.lv, 100);
  CHECK_EQ(out.bond, 100);
  CHECK_EQ(out.favBerry, (uint8_t)BERRY_GONE_TO);
  CHECK(strcmp(out.nick, "PIKA") == 0);

  // especie invalida o trama corta -> rechazada
  buf[0] = 0;
  buf[1] = 0;
  CHECK(!pdUnpackReady(buf, sizeof(buf), out));
  CHECK(!pdUnpackReady(buf, PD_READY_LEN - 1, out));

  // PD_START y PD_EMOTE
  uint8_t st[PD_START_LEN];
  pdPackStart(st, 0xCAFEBABEu);
  uint32_t seed = 0;
  CHECK(pdUnpackStart(st, sizeof(st), seed));
  CHECK_EQ(seed, 0xCAFEBABEu);
  pdPackStart(st, 0);
  CHECK(!pdUnpackStart(st, sizeof(st), seed));

  uint8_t em[PD_EMOTE_LEN];
  pdPackEmote(em, 99, 7);
  uint8_t ek = 0, esq = 0;
  CHECK(pdUnpackEmote(em, sizeof(em), ek, esq));
  CHECK(ek < PD_EM_COUNT);
  CHECK_EQ(esq, 7);
}

TEST(playdate, tabla_de_regalos_y_baya_favorita) {
  // baya favorita (roja = 0) en el primer tramo 0..PD_GIFT_FAV_BERRY-1
  CHECK_EQ(pdRollGift(0, 0, 0), (uint8_t)(IT_BERRY_R + 0));
  CHECK_EQ(pdRollGift(0, PD_GIFT_FAV_BERRY - 1, 0), (uint8_t)(IT_BERRY_R + 0));
  // amarilla -> naranja
  CHECK_EQ(pdRollGift(BERRY_GONE, 0, 0), (uint8_t)(IT_BERRY_R + BERRY_GONE_TO));
  // nunca sale baya amarilla en ningun roll
  for (uint32_t r = 0; r < 100; r++) {
    for (uint32_t s = 0; s < 10; s++) {
      uint8_t it = pdRollGift(BERRY_GONE, r, s);
      CHECK(it != IT_BERRY_Y);
      CHECK(it < IT_COUNT);
    }
  }
  // resto de tramos: tarta, dorada, vitamina, bebida energetica
  uint32_t off = PD_GIFT_FAV_BERRY + PD_GIFT_OTHER_BERRY;
  CHECK_EQ(pdRollGift(0, off, 0), (uint8_t)IT_CAKE);
  off += PD_GIFT_CAKE;
  CHECK_EQ(pdRollGift(0, off, 0), (uint8_t)IT_GOLDEN);
  off += PD_GIFT_GOLDEN;
  uint8_t v = pdRollGift(0, off, 1);
  CHECK(v == IT_PROTEIN || v == IT_IRON || v == IT_CARBOS);
  off += PD_GIFT_VITAMIN;
  CHECK_EQ(pdRollGift(0, off, 0), (uint8_t)IT_EDRINK);
}

TEST(playdate, huevo_de_amistad_probabilidad_y_especie_entre_placas) {
  CHECK_EQ(pdFriendEggChance(0), FEGG_BASE_PCT);
  CHECK_EQ(pdFriendEggChance(50), (FEGG_BASE_PCT + FEGG_MAX_PCT) / 2);
  CHECK_EQ(pdFriendEggChance(100), FEGG_MAX_PCT);
  CHECK_EQ(pdFriendEggChance(250), FEGG_MAX_PCT);

  // placa completa (386): Charizard (6) -> Charmander (4); Raichu (26) -> Pichu (172)
  CHECK_EQ(pdFriendEggSpecies(6, 42), 4);
  CHECK_EQ(pdFriendEggSpecies(26, 42), 172);

  // legendario (Mewtwo 150, Psiquico): cae en una base no legendaria de tipo Psiquico
  int16_t legEgg = pdFriendEggSpecies(150, 7);
  CHECK(legEgg >= 1 && legEgg <= DEX_COUNT);
  CHECK(DEX_TBL[legEgg].rarity != R_LEGENDARIO && DEX_TBL[legEgg].rarity != R_ENCUENTRO);
  CHECK(DEX_TBL[legEgg].type1 == TY_PSIQUICO || DEX_TBL[legEgg].type2 == TY_PSIQUICO);

  // placa 1.75C con conjunto Kanto (1..151): Raichu (26) -> Pikachu (25, porque Pichu 172 no esta en la placa)
  CHECK_EQ(pdFriendEggSpecies(26, 42, kantoOnly), 25);

  // especie fuera de la placa (Treecko 252, Planta): cae en una base Planta dentro de Kanto
  int16_t offEgg = pdFriendEggSpecies(252, 3, kantoOnly);
  CHECK(kantoOnly(offEgg));
  CHECK(DEX_TBL[offEgg].rarity != R_LEGENDARIO && DEX_TBL[offEgg].rarity != R_ENCUENTRO);
  CHECK(DEX_TBL[offEgg].type1 == TY_PLANTA || DEX_TBL[offEgg].type2 == TY_PLANTA);
  CHECK_EQ(pdBoardBase(offEgg, kantoOnly), offEgg);
}

TEST(playdate, guion_sincronizado_de_50s_y_emoticonos) {
  PlaydateScene a, b;
  a.start(0x1234ABCDu, 1000);
  b.start(0x1234ABCDu, 1000);
  CHECK(a.actCount == 3 || a.actCount == 4);
  CHECK_EQ(a.actCount, b.actCount);
  for (uint8_t i = 0; i < a.actCount; i++) {
    CHECK_EQ(a.acts[i], b.acts[i]);
    if (i > 0) CHECK(a.acts[i] != a.acts[i - 1]);
  }

  // fases exactas a lo largo de PLAYDATE_MS
  CHECK_EQ(a.eval(1000).phase, PD_PH_GREET);
  CHECK_EQ(a.eval(1000 + PD_GREET_END_MS + 500).phase, PD_PH_ACT);
  PlaydatePose g1 = a.eval(1000 + PD_ACT_END_MS + 500);
  CHECK_EQ(g1.phase, PD_PH_GIFT);
  CHECK(g1.giftShown && !g1.giftOpened);
  PlaydatePose g2 = a.eval(1000 + PD_ACT_END_MS + 4000);
  CHECK_EQ(g2.phase, PD_PH_GIFT);
  CHECK(g2.giftShown && g2.giftOpened);
  CHECK_EQ(a.eval(1000 + PD_GIFT_END_MS + 500).phase, PD_PH_BYE);
  CHECK(!a.finished(1000 + PLAYDATE_MS - 1));
  CHECK(a.finished(1000 + PLAYDATE_MS));
  CHECK_EQ(a.eval(1000 + PLAYDATE_MS).phase, PD_PH_DONE);

  // enfriamiento de toques para emoticonos en vivo
  uint8_t k = 0, sq = 0;
  CHECK(a.triggerMyEmote(5000, k, sq));
  CHECK_EQ(k, (uint8_t)PD_EM_HEART);
  CHECK(!a.triggerMyEmote(5000 + PD_EMOTE_CD_MS - 1, k, sq));
  CHECK(a.triggerMyEmote(5000 + PD_EMOTE_CD_MS, k, sq));
  CHECK_EQ(k, (uint8_t)PD_EM_NOTE);
}

TEST(playdate, linkbot_flujo_completo_de_cita) {
  LinkSession player;
  LinkBot bot;
  LinkIdentity pid;
  uint8_t pmac[6] = { 0x10, 0x20, 0x30, 0x40, 0x50, 0x60 };
  memcpy(pid.mac, pmac, 6);
  strcpy(pid.name, "ALE");
  pid.leadDex = 133;
  pid.leadLv = 20;

  uint32_t t = 1000;
  bot.start(LMODE_PLAYDATE, BOT_ACCEPT, t, "PIKABOT", 25, 30, 80);
  player.start(&bot.toBot, pid, LMODE_PLAYDATE, t, 777);

  // descubrir e invitar
  for (int i = 0; i < 15 && player.peerCount == 0; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
  }
  CHECK_EQ(player.peerCount, 1);
  CHECK(player.invitePeer(0, t));

  bool connected = false, gotBotReady = false, gotStart = false, gotEmote = false;
  PlaydatePetInfo botPet;
  for (int i = 0; i < 120; i++) {
    t += 100;
    player.tick(t);
    bot.step(player, t);
    LinkEvent ev;
    while (player.popEvent(ev)) {
      if (ev.kind == LEV_CONNECTED) {
        connected = true;
        // el jugador manda su PD_READY
        PlaydatePetInfo mine;
        mine.dex = 133;
        mine.lv = 20;
        mine.bond = 50;
        strcpy(mine.nick, "EEVEE");
        uint8_t pl[PD_READY_LEN];
        pdPackReady(pl, mine);
        CHECK(player.sendApp(LMSG_PD_READY, pl, PD_READY_LEN, true, t));
      } else if (ev.kind == LEV_APP_MSG && ev.msgType == LMSG_PD_READY) {
        CHECK(pdUnpackReady(ev.data, ev.len, botPet));
        gotBotReady = true;
      } else if (ev.kind == LEV_APP_MSG && ev.msgType == LMSG_PD_START) {
        uint32_t sd = 0;
        CHECK(pdUnpackStart(ev.data, ev.len, sd));
        CHECK_EQ(sd, player.sharedSeed);
        gotStart = true;
      } else if (ev.kind == LEV_APP_MSG && ev.msgType == LMSG_PD_EMOTE) {
        gotEmote = true;
      }
    }
    if (connected && gotBotReady && gotStart && gotEmote) break;
  }
  CHECK(connected);
  CHECK(gotBotReady);
  CHECK_EQ(botPet.dex, 25);
  CHECK_EQ(botPet.bond, 80);
  CHECK(gotStart);
  CHECK(gotEmote);
}

TEST(playdate, recompensas_tope_diario_y_huevo_de_amistad_en_nvs) {
  mockNvsReset();
  mockSetMillis(1000);
  Pet p;
  p.begin();
  p.chooseStarter(25);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.syncClock(1000 * 86400u + 3600u);
  p.joy = 40;
  p.bond = 10;
  uint32_t grow0 = p.growMin;
  uint32_t uid = p.uid;
  uint8_t eggs0 = p.items[IT_EGG];

  CHECK_EQ(p.playdatesLeftToday(), PLAYDATE_REWARD_CAP_DAY);

  // busca una semilla que saque Huevo de amistad con vinculo 100 (60 %)
  uint32_t eggSeed = 1;
  for (uint32_t s = 1; s < 200; s++) {
    uint32_t r = s;
    linkNextRng(r);
    linkNextRng(r);
    uint32_t r3 = linkNextRng(r);
    if ((r3 % 100u) < pdFriendEggChance(100)) { eggSeed = s; break; }
  }

  Pet::PlaydateReward rw = p.playdateDone(uid, 6, 100, favBerryOf(6), eggSeed, false);
  CHECK(rw.rewarded);
  CHECK_EQ(rw.joy, PLAYDATE_JOY);
  CHECK_EQ(rw.bond, PLAYDATE_BOND);
  CHECK_EQ(rw.growMin, PLAYDATE_GROW_MIN);
  CHECK(rw.giftItem < IT_COUNT);
  CHECK_EQ(rw.friendEggDex, 4);  // Charizard (6) -> Charmander (4)
  CHECK_EQ(p.joy, 40 + PLAYDATE_JOY);
  CHECK_EQ(p.bond, 10 + PLAYDATE_BOND);
  CHECK_EQ(p.growMin, grow0 + PLAYDATE_GROW_MIN);
  CHECK_EQ(p.items[IT_EGG], (uint8_t)(eggs0 + 1));
  CHECK_EQ(p.knownEggs(), 1);
  CHECK_EQ(p.knownEggOrigin(0), EGO_FRIEND);
  CHECK_EQ(p.knownEggSpecies(0), 4);
  CHECK_EQ(p.playdatesLeftToday(), PLAYDATE_REWARD_CAP_DAY - 1);

  // persiste en NVS tras recargar
  Pet p2;
  p2.begin();
  CHECK_EQ(p2.playdatesLeftToday(), PLAYDATE_REWARD_CAP_DAY - 1);
  CHECK_EQ(p2.knownEggs(), 1);
  CHECK_EQ(p2.knownEggOrigin(0), EGO_FRIEND);
  CHECK_EQ(p2.knownEggSpecies(0), 4);

  // agota las 2 citas premiadas restantes y comprueba que la 4.a no da premio
  CHECK(p2.playdateDone(uid, 133, 50, 0, 11, false).rewarded);
  CHECK(p2.playdateDone(uid, 133, 50, 0, 12, false).rewarded);
  CHECK_EQ(p2.playdatesLeftToday(), 0);
  Pet::PlaydateReward capped = p2.playdateDone(uid, 133, 100, 0, eggSeed, false);
  CHECK(!capped.rewarded);
  CHECK_EQ(capped.giftItem, (uint8_t)IT_COUNT);
  CHECK_EQ(capped.friendEggDex, 0);

  // al dia siguiente el tope vuelve a PLAYDATE_REWARD_CAP_DAY
  p2.syncClock(1001 * 86400u + 3600u);
  CHECK_EQ(p2.playdatesLeftToday(), PLAYDATE_REWARD_CAP_DAY);
  CHECK(p2.playdateDone(uid, 133, 50, 0, 13, false).rewarded);
}

TEST(playdate, recompensa_a_bicho_de_la_caja) {
  mockNvsReset();
  mockSetMillis(1000);
  Pet p;
  p.begin();
  p.chooseStarter(25);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.syncClock(1000 * 86400u + 3600u);
  uint32_t boxUid = p.uid;
  uint32_t grow0 = p.growMin;
  uint8_t bond0 = p.bond;
  CHECK(p.store(0));
  CHECK(p.boxIsPet(0));

  Pet::PlaydateReward rw = p.playdateDone(boxUid, 1, 50, 0, 55, false);
  CHECK(rw.rewarded);
  CHECK_EQ(rw.joy, 0);  // bicho de caja: sin JOY de casa
  CHECK_EQ(rw.bond, PLAYDATE_BOND);
  CHECK_EQ(rw.growMin, PLAYDATE_GROW_MIN);
  const PetRecord &rec = p.boxRecord(0);
  CHECK_EQ(rec.bond, (uint8_t)(bond0 + PLAYDATE_BOND));
  CHECK_EQ(rec.growMin, grow0 + PLAYDATE_GROW_MIN);
}
