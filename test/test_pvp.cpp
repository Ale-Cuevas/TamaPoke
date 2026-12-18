// Tests de combates multijugador 4v4 (pvp.h, Pet::pvpBattleDone, PvpBot)
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../pvp.h"

static PvpPetSpec makeSpec(int16_t dex, uint8_t lv, uint8_t g = 100, uint8_t tr = 20, const char *nick = "") {
  PvpPetSpec s;
  s.dex = dex;
  s.level = lv;
  s.gAtk = s.gDef = s.gSpe = g;
  s.tAtk = s.tDef = s.tSpe = tr;
  strncpy(s.nick, nick, sizeof(s.nick) - 1);
  return s;
}

TEST(pvp, team_pack_unpack_and_sanitize) {
  PvpTeamMsg in;
  in.count = 4;
  in.flags = PVP_F_REWARD_OK;
  in.pets[0] = makeSpec(25, 120, 150, 200, "pika!@#");
  in.pets[0].shiny = 3;
  in.pets[1] = makeSpec(6, 50, 50, 40, "char-1");
  in.pets[2] = makeSpec(9, 1, 100, 0, "blastoise");
  in.pets[3] = makeSpec(150, 99, 105, 80, "MEW2");

  uint8_t buf[PVP_TEAM_MAX_LEN];
  uint8_t len = pvpPackTeam(buf, in);
  CHECK_EQ(len, PVP_TEAM_HDR_LEN + 4 * PVP_PET_WIRE_LEN);
  CHECK(len <= LINK_APP_MAX);

  PvpTeamMsg out;
  CHECK(pvpUnpackTeam(buf, len, out));
  CHECK_EQ(out.count, 4);
  CHECK_EQ(out.flags, PVP_F_REWARD_OK);
  CHECK_EQ(out.pets[0].dex, 25);
  CHECK_EQ(out.pets[0].shiny, 1);
  CHECK_EQ(out.pets[0].level, BATTLE_LEVEL_CAP);
  CHECK_EQ(out.pets[0].gAtk, GENE_MAX);
  CHECK_EQ(out.pets[0].tAtk, 100);
  CHECK(strcmp(out.pets[0].nick, "PIKA") == 0);
  CHECK_EQ(out.pets[1].gAtk, GENE_MIN);
  CHECK(strcmp(out.pets[1].nick, "CHAR-1") == 0);

  // tramas invalidas rechazadas
  PvpTeamMsg bad;
  CHECK(!pvpUnpackTeam(buf, 1, bad));
  buf[0] = 0;  // 0 bichos
  CHECK(!pvpUnpackTeam(buf, len, bad));
  buf[0] = 5;  // > TEAM_MAX
  CHECK(!pvpUnpackTeam(buf, len, bad));
  buf[0] = 1;
  buf[2] = 0; buf[3] = 0;  // dex = 0
  CHECK(!pvpUnpackTeam(buf, len, bad));
}

TEST(pvp, start_turn_special_pick_wire_roundtrip) {
  uint8_t st[PVP_START_LEN];
  pvpPackStart(st, 0x12345678u, true);
  uint32_t seed = 0;
  bool fair = false;
  CHECK(pvpUnpackStart(st, sizeof(st), seed, fair));
  CHECK_EQ(seed, 0x12345678u);
  CHECK(fair);
  pvpPackStart(st, 0, false);
  CHECK(!pvpUnpackStart(st, sizeof(st), seed, fair));

  PvpTurnMsg t;
  t.turnSeq = 7;
  t.pairing = 2;
  t.index = 5;
  t.attacker = 1;
  t.flags = PVP_TF_SPECIAL | PVP_TF_CRIT;
  t.eff4 = 8;
  t.damage = 42;
  t.recoil = 0;
  t.hp[0] = 88;
  t.hp[1] = 110;
  t.result = BR_NONE;
  t.koAction = PKO_NONE;
  t.nextIdx = 0;
  uint8_t tb[PVP_TURN_LEN];
  pvpPackTurn(tb, t);
  PvpTurnMsg t2;
  CHECK(pvpUnpackTurn(tb, sizeof(tb), t2));
  CHECK_EQ(t2.turnSeq, 7);
  CHECK_EQ(t2.pairing, 2);
  CHECK_EQ(t2.attacker, 1);
  CHECK(t2.special());
  CHECK(t2.crit());
  CHECK(!t2.sudden());
  CHECK_EQ(t2.eff4, 8);
  CHECK_EQ(t2.damage, 42);
  CHECK_EQ(t2.hp[0], 88);
  CHECK_EQ(t2.hp[1], 110);

  uint8_t sp[PVP_SPECIAL_LEN];
  pvpPackSpecial(sp, 3, 9);
  uint8_t pair = 0, seq = 0;
  CHECK(pvpUnpackSpecial(sp, sizeof(sp), pair, seq));
  CHECK_EQ(pair, 3);
  CHECK_EQ(seq, 9);

  uint8_t pk[PVP_PICK_LEN];
  pvpPackPick(pk, 4, 1, 2);
  uint8_t side = 0, idx = 0;
  CHECK(pvpUnpackPick(pk, sizeof(pk), pair, side, idx));
  CHECK_EQ(pair, 4);
  CHECK_EQ(side, 1);
  CHECK_EQ(idx, 2);
}

TEST(pvp, fair_lv50_keeps_genes_and_training) {
  PvpPetSpec s = makeSpec(25, 18, 108, 65, "SPARKY");
  Fighter openF = pvpMakeFighter(s, false);
  Fighter fairF = pvpMakeFighter(s, true);
  CHECK_EQ(openF.level, 18);
  CHECK_EQ(fairF.level, PVP_FAIR_LEVEL);
  CHECK(fairF.maxHp > openF.maxHp);

  // el entrenamiento real se conserva en Igualado Nv.50
  PvpPetSpec untrained = makeSpec(25, 90, 108, 0, "LAZY");
  Fighter fairUntrained = pvpMakeFighter(untrained, true);
  CHECK_EQ(fairUntrained.level, PVP_FAIR_LEVEL);
  CHECK_EQ(fairF.atk - fairUntrained.atk, 65);
  CHECK_EQ(fairF.def - fairUntrained.def, 65);
  CHECK_EQ(fairF.spe - fairUntrained.spe, 65);
}

TEST(pvp, host_guest_sync_ko_counterpick_and_special) {
  PvpTeamMsg hostT, guestT;
  hostT.count = 3;
  hostT.pets[0] = makeSpec(1, 30, 100, 20, "BULBA");
  hostT.pets[1] = makeSpec(6, 40, 105, 40, "ZARD");
  hostT.pets[2] = makeSpec(9, 40, 105, 40, "BLAST");

  guestT.count = 3;
  guestT.pets[0] = makeSpec(4, 30, 100, 20, "CHAR");
  guestT.pets[1] = makeSpec(25, 35, 100, 30, "PIKA");
  guestT.pets[2] = makeSpec(131, 35, 100, 30, "LAPRAS");

  PvpRun hostRun, guestRun;
  hostRun.begin(hostT, guestT, false, 0xCAFEBABEu);
  guestRun.begin(hostT, guestT, false, 0xCAFEBABEu);

  bool sawPick = false;
  bool sawAutoSwap = false;
  bool sawGuestSpecial = false;

  for (int guard = 0; guard < 300 && !hostRun.over(); guard++) {
    // el invitado intenta cargar su especial
    if (!guestRun.meter[1].locked()) {
      for (int k = 0; k < SPECIAL_TAPS; k++) guestRun.tapLocal(1);
      if (guestRun.meter[1].armed()) hostRun.onGuestSpecial(guestRun.pairing);
    }

    PvpTurnMsg tm = hostRun.stepHost();
    CHECK(tm.turnSeq > 0);
    if (tm.attacker == 1 && tm.special()) sawGuestSpecial = true;

    uint8_t wire[PVP_TURN_LEN];
    pvpPackTurn(wire, tm);
    PvpTurnMsg rx;
    CHECK(pvpUnpackTurn(wire, sizeof(wire), rx));
    BattleEvent ev;
    CHECK(guestRun.applyGuestTurn(rx, ev));

    // HP y estado identicos en ambas placas tras cada golpe
    CHECK_EQ(hostRun.team[0][hostRun.active[0]].hp, guestRun.team[0][guestRun.active[0]].hp);
    CHECK_EQ(hostRun.team[1][hostRun.active[1]].hp, guestRun.team[1][guestRun.active[1]].hp);
    CHECK_EQ(hostRun.winner, guestRun.winner);
    CHECK_EQ(hostRun.koSide, guestRun.koSide);
    CHECK_EQ(hostRun.pickNeeded, guestRun.pickNeeded);

    if (hostRun.koPending()) {
      uint8_t s = hostRun.koSide;
      uint8_t chosen = 0;
      if (hostRun.pickNeeded) {
        sawPick = true;
        // elige el ultimo vivo (distinto del orden por defecto para probar counter-pick)
        for (int i = hostRun.teamN[s] - 1; i >= 0; i--)
          if (hostRun.isAlive(s, (uint8_t)i)) { chosen = (uint8_t)i; break; }
      } else {
        sawAutoSwap = true;
        chosen = hostRun.autoNextIdx;
      }
      uint8_t hIdx = hostRun.commitSwap(s, chosen);
      uint8_t gIdx = guestRun.commitSwap(s, hIdx);
      CHECK_EQ(hIdx, gIdx);
      CHECK_EQ(hostRun.active[s], guestRun.active[s]);
      CHECK_EQ(hostRun.pairing, guestRun.pairing);
    }
  }

  CHECK(hostRun.over());
  CHECK_EQ(hostRun.winner, guestRun.winner);
  CHECK(sawPick);
  CHECK(sawAutoSwap);
  CHECK(sawGuestSpecial);
}

TEST(pvp, linkbot_end_to_end_both_host_and_guest_plus_rematch) {
  for (int role = 0; role < 2; role++) {
    LinkBot bot;
    PvpBot pvpBot;
    bot.app = &pvpBot;

    LinkSession player;
    LinkIdentity pid;
    // role 0: jugador es Host (MAC < LINK_BOT_MAC); role 1: jugador es Guest (MAC > LINK_BOT_MAC)
    uint8_t mac[6] = { (uint8_t)(role == 0 ? 0x01 : 0xAA), 0x11, 0x22, 0x33, 0x44, 0x55 };
    memcpy(pid.mac, mac, 6);
    strcpy(pid.name, "ALE");
    pid.leadDex = 6;
    pid.leadLv = 40;

    uint32_t t = 1000;
    bot.start(LMODE_BATTLE, BOT_ACCEPT, t, "PIKABOT", 25, 35);
    player.start(&bot.toBot, pid, LMODE_BATTLE, t, 0x13579BDFu ^ (uint32_t)role);

    // descubrimiento
    for (int i = 0; i < 10 && player.peerCount == 0; i++) {
      t += 200;
      player.tick(t);
      bot.step(player, t);
    }
    CHECK_EQ(player.peerCount, 1);
    CHECK(player.invitePeer(0, t));

    bool connected = false;
    bool battleStarted = false;
    bool battleDone = false;
    bool rematchDone = false;
    PvpTeamMsg myTeam, peerTeam;
    myTeam.count = 2;
    myTeam.pets[0] = makeSpec(6, 45, 100, 40, "ZARD");
    myTeam.pets[1] = makeSpec(9, 45, 100, 40, "BLAST");
    bool myTeamSent = false, peerTeamGot = false;
    PvpRun run;
    uint32_t nextAtk = 0;

    for (int step = 0; step < 600 && !rematchDone; step++) {
      t += 150;
      player.tick(t);
      bot.step(player, t);

      LinkEvent ev;
      while (player.popEvent(ev)) {
        if (ev.kind == LEV_CONNECTED || ev.kind == LEV_REMATCH_GO) {
          if (ev.kind == LEV_REMATCH_GO) {
            rematchDone = true;
            break;
          }
          connected = true;
          CHECK_EQ(player.isHost, role == 0);
          uint8_t pl[PVP_TEAM_MAX_LEN];
          uint8_t n = pvpPackTeam(pl, myTeam);
          CHECK(player.sendApp(LMSG_BT_TEAM, pl, n, true, t));
          myTeamSent = true;
        } else if (ev.kind == LEV_APP_MSG) {
          if (ev.msgType == LMSG_BT_TEAM) {
            CHECK(pvpUnpackTeam(ev.data, ev.len, peerTeam));
            peerTeamGot = true;
            if (player.isHost && myTeamSent && !battleStarted) {
              uint8_t st[PVP_START_LEN];
              pvpPackStart(st, player.sharedSeed, false);
              CHECK(player.sendApp(LMSG_BT_START, st, PVP_START_LEN, true, t));
              run.begin(myTeam, peerTeam, false, player.sharedSeed);
              battleStarted = true;
              nextAtk = t + 200;
            }
          } else if (ev.msgType == LMSG_BT_START && !player.isHost) {
            uint32_t sd = 0;
            bool fr = false;
            CHECK(pvpUnpackStart(ev.data, ev.len, sd, fr));
            run.begin(peerTeam, myTeam, fr, sd);
            battleStarted = true;
          } else if (ev.msgType == LMSG_BT_TURN && !player.isHost && battleStarted) {
            PvpTurnMsg tm;
            BattleEvent bev;
            CHECK(pvpUnpackTurn(ev.data, ev.len, tm));
            CHECK(run.applyGuestTurn(tm, bev));
            if (run.over()) {
              battleDone = true;
              CHECK(player.requestRematch(t));
            } else if (run.koPending()) {
              if (run.pickNeeded && run.koSide == 1) {
                uint8_t pk[PVP_PICK_LEN];
                pvpPackPick(pk, run.pairing, 1, run.nextAlive(1));
                player.sendApp(LMSG_BT_PICK, pk, PVP_PICK_LEN, true, t);
              } else if (!run.pickNeeded) {
                run.commitSwap(run.koSide, run.autoNextIdx);
              }
            }
          } else if (ev.msgType == LMSG_BT_PICK && battleStarted) {
            uint8_t pair = 0, side = 0, idx = 0;
            CHECK(pvpUnpackPick(ev.data, ev.len, pair, side, idx));
            if (player.isHost && run.koPending() && run.koSide == 1 && pair == run.pairing) {
              uint8_t chosen = run.commitSwap(1, idx);
              uint8_t pk[PVP_PICK_LEN];
              pvpPackPick(pk, (uint8_t)(run.pairing - 1), 1, chosen);
              player.sendApp(LMSG_BT_PICK, pk, PVP_PICK_LEN, true, t);
              nextAtk = t + 200;
            } else if (!player.isHost && run.koPending() && side == run.koSide && pair == run.pairing) {
              run.commitSwap(side, idx);
            }
          } else if (ev.msgType == LMSG_BT_SPECIAL && player.isHost && battleStarted) {
            uint8_t pair = 0, sq = 0;
            if (pvpUnpackSpecial(ev.data, ev.len, pair, sq)) run.onGuestSpecial(pair);
          }
        }
      }

      if (player.isHost && battleStarted && !battleDone) {
        if (run.koPending() && !run.pickNeeded) {
          run.commitSwap(run.koSide, run.autoNextIdx);
          nextAtk = t + 200;
        } else if (run.koPending() && run.pickNeeded && run.koSide == 0) {
          uint8_t prev = run.pairing;
          uint8_t chosen = run.commitSwap(0, run.nextAlive(0));
          uint8_t pk[PVP_PICK_LEN];
          pvpPackPick(pk, prev, 0, chosen);
          player.sendApp(LMSG_BT_PICK, pk, PVP_PICK_LEN, true, t);
          nextAtk = t + 200;
        } else if (!run.koPending() && !run.over() && (int32_t)(t - nextAtk) >= 0) {
          PvpTurnMsg tm = run.stepHost();
          uint8_t pl[PVP_TURN_LEN];
          pvpPackTurn(pl, tm);
          player.sendApp(LMSG_BT_TURN, pl, PVP_TURN_LEN, true, t);
          if (run.over()) {
            battleDone = true;
            CHECK(player.requestRematch(t));
          } else {
            nextAtk = t + 200;
          }
        }
      }
    }

    CHECK(connected);
    CHECK(peerTeamGot);
    CHECK(battleStarted);
    CHECK(battleDone);
    CHECK(rematchDone);
    CHECK_EQ(player.roundNum, 2);
  }
}

TEST(pvp, rewards_win_loss_box_and_daily_cap) {
  mockNvsReset();
  mockSetMillis(1000);
  Pet p;
  p.begin();
  // primero un bicho a la caja (hueco 0)
  p.chooseStarter(7);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.syncClock(1000 * 86400u + 3600u);
  uint32_t boxUid = p.uid;
  CHECK(p.store(0));
  CHECK(p.boxIsPet(0));

  // segundo bicho en casa (eclosiona desde la mochila)
  p.items[IT_EGG] = 1;
  CHECK(p.hatchFromBag());
  p.syncClock(p.lastSeenEpoch + (EGG_HATCH_MIN + 5) * 60u);
  CHECK(p.hatched());
  uint32_t homeUid = p.uid;

  uint32_t growHome0 = p.growMin;
  uint8_t bondHome0 = p.bond;
  p.joy = 50;
  p.energy = 80;
  p.fullness = 75;
  uint32_t growBox0 = p.boxRecord(0).growMin;
  uint8_t bondBox0 = p.boxRecord(0).bond;
  uint16_t coins0 = p.coins;

  // 1. Victoria con bicho de casa + bicho de caja (+ UID duplicado ignorado)
  uint32_t uids[3] = { homeUid, boxUid, homeUid };
  Pet::PvpReward w = p.pvpBattleDone(true, uids, 3, true);
  CHECK(w.rewarded);
  CHECK_EQ(w.pets, 2);
  CHECK_EQ(w.growMin, PVP_WIN_GROW_MIN);
  CHECK_EQ(w.bond, PVP_WIN_BOND);
  CHECK_EQ(w.joy, PVP_WIN_JOY);
  CHECK_EQ(w.coins, PVP_WIN_COINS);
  CHECK_EQ(p.growMin, growHome0 + PVP_WIN_GROW_MIN);
  CHECK_EQ(p.bond, bondHome0 + PVP_WIN_BOND);
  CHECK_EQ(p.joy, 50 + PVP_WIN_JOY);
  CHECK_EQ(p.energy, 80);  // gratis: 0 ENE
  CHECK_EQ(p.fullness, 75);  // gratis: 0 FOOD
  CHECK_EQ(p.boxRecord(0).growMin, growBox0 + PVP_WIN_GROW_MIN);
  CHECK_EQ(p.boxRecord(0).bond, bondBox0 + PVP_WIN_BOND);
  CHECK_EQ(p.coins, coins0 + PVP_WIN_COINS);
  CHECK(p.savePending());
  CHECK_EQ(p.battlesLeftToday(), PVP_REWARD_CAP_DAY - 1);

  // 2. Derrota: premios de derrota
  uint16_t coins1 = p.coins;
  uint32_t growHome1 = p.growMin;
  Pet::PvpReward l = p.pvpBattleDone(false, uids, 2, false);
  CHECK(l.rewarded);
  CHECK_EQ(l.growMin, PVP_LOSS_GROW_MIN);
  CHECK_EQ(l.bond, PVP_LOSS_BOND);
  CHECK_EQ(l.joy, PVP_LOSS_JOY);
  CHECK_EQ(l.coins, PVP_LOSS_COINS);
  CHECK_EQ(p.growMin, growHome1 + PVP_LOSS_GROW_MIN);
  CHECK_EQ(p.coins, coins1 + PVP_LOSS_COINS);

  // 3. Tercer combate premiado alcanza el tope diario
  Pet::PvpReward r3 = p.pvpBattleDone(true, uids, 1, false);
  CHECK(r3.rewarded);
  CHECK_EQ(p.battlesLeftToday(), 0);
  // el tope de citas de juego es independiente
  CHECK_EQ(p.playdatesLeftToday(), PLAYDATE_REWARD_CAP_DAY);

  // 4. Cuarto combate el mismo dia: amistoso, sin premios
  uint16_t coinsCap = p.coins;
  uint32_t growCap = p.growMin;
  Pet::PvpReward r4 = p.pvpBattleDone(true, uids, 2, false);
  CHECK(!r4.rewarded);
  CHECK_EQ(r4.coins, 0);
  CHECK_EQ(p.coins, coinsCap);
  CHECK_EQ(p.growMin, growCap);

  // 5. Dia siguiente: el tope se reinicia
  p.syncClock(1001 * 86400u + 3600u);
  CHECK_EQ(p.battlesLeftToday(), PVP_REWARD_CAP_DAY);
  Pet::PvpReward rNext = p.pvpBattleDone(true, uids, 1, false);
  CHECK(rNext.rewarded);
  CHECK_EQ(p.battlesLeftToday(), PVP_REWARD_CAP_DAY - 1);
}
