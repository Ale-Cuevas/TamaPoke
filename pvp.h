#pragma once
// ============================================================================================
//  pvp.h: combates multijugador 4v4 entre dos placas (docs/LINK.md §5, Rama 3)
// ============================================================================================
// Logica pura, sin hardware, probada en el PC (test/test_pvp.cpp):
// - Tramas de aplicacion LMSG_BT_TEAM, LMSG_BT_START, LMSG_BT_TURN, LMSG_BT_SPECIAL y
//   LMSG_BT_PICK con saneado estricto (siempre <= LINK_APP_MAX = 160 B).
// - Reglas Libre (niveles reales topados a BATTLE_LEVEL_CAP) vs Igualado Nv.50 (mismos
//   especies, genes y entrenamiento real).
// - Motor PvpRun sobre Battle::beginCarry (vida heredada, muerte subita al ataque 21):
//   el lado 0 es siempre el Anfitrion (Host) y el lado 1 es el Invitado (Guest).
// - Relevo tras KO: con 2+ vivos, ventana de PVP_PICK_MS (6 s) para elegir quien entra
//   (LMSG_BT_PICK); con 1 vivo, entra al momento; si vence el tiempo, entra el siguiente vivo.
// - PvpBot (LinkBotApp): permite probar un combate 4v4 entero en una sola placa (LINKBOT battle)
//   tanto con el jugador como anfitrion o como invitado.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "battle.h"
#include "link_proto.h"
#include "tuning.h"

#ifndef TEAM_MAX
#define TEAM_MAX 4
#endif

#define PVP_FAIR_LEVEL 50

// tamanos de tramas de aplicacion (little-endian)
// BT_TEAM: count(1) flags(1) + count * [dex(2) shiny(1) lv(1) gAtk(1) gDef(1) gSpe(1) tAtk(1) tDef(1) tSpe(1) nick(12)]
#define PVP_TEAM_HDR_LEN 2
#define PVP_PET_WIRE_LEN 22
#define PVP_TEAM_MAX_LEN (PVP_TEAM_HDR_LEN + TEAM_MAX * PVP_PET_WIRE_LEN)
// BT_START (5 B): seed(4) fair(1)
#define PVP_START_LEN 5
// BT_TURN (18 B): turnSeq(2) pairing(1) index(1) attacker(1) flags(1) eff4(1)
//                 damage(2) recoil(2) hp0(2) hp1(2) result(1) koAction(1) nextIdx(1)
#define PVP_TURN_LEN 18
// BT_SPECIAL (2 B): pairing(1) seq(1)
#define PVP_SPECIAL_LEN 2
// BT_PICK (3 B): pairing(1) side(1) petIdx(1)
#define PVP_PICK_LEN 3

static_assert(PVP_TEAM_MAX_LEN <= LINK_APP_MAX, "BT_TEAM cabe en LINK_APP_MAX");
static_assert(PVP_TURN_LEN <= LINK_APP_MAX, "BT_TURN cabe en LINK_APP_MAX");

enum : uint8_t {
  PVP_F_REWARD_OK = 1 << 0,
};

enum : uint8_t {
  PVP_TF_SPECIAL = 1 << 0,
  PVP_TF_CRIT    = 1 << 1,
  PVP_TF_SUDDEN  = 1 << 2,
};

enum PvpKoAction : uint8_t {
  PKO_NONE       = 0,
  PKO_PICK_HOST  = 1,  // cayo el anfitrion y tiene 2+ vivos: elige durante PVP_PICK_MS
  PKO_PICK_GUEST = 2,  // cayo el invitado y tiene 2+ vivos: elige durante PVP_PICK_MS
  PKO_AUTO_HOST  = 3,  // cayo el anfitrion con 1 vivo: entra nextIdx al momento
  PKO_AUTO_GUEST = 4,  // cayo el invitado con 1 vivo: entra nextIdx al momento
  PKO_WIN_HOST   = 5,  // cayo el ultimo bicho del invitado: gana el anfitrion
  PKO_WIN_GUEST  = 6,  // cayo el ultimo bicho del anfitrion: gana el invitado
};

enum PvpWinner : uint8_t {
  PVP_WIN_NONE  = 0,
  PVP_WIN_HOST  = 1,
  PVP_WIN_GUEST = 2,
};

// ---------- estructuras de red y empaquetado ----------

struct PvpPetSpec {
  int16_t dex = 1;
  uint8_t shiny = 0;
  uint8_t level = 1;
  uint8_t gAtk = 100, gDef = 100, gSpe = 100;
  uint8_t tAtk = 0, tDef = 0, tSpe = 0;
  char nick[LINK_NAME_MAX] = "";
};

struct PvpTeamMsg {
  uint8_t count = 0;
  uint8_t flags = 0;
  PvpPetSpec pets[TEAM_MAX];
};

struct PvpTurnMsg {
  uint16_t turnSeq = 0;
  uint8_t pairing = 0;
  uint8_t index = 0;
  uint8_t attacker = 0;  // 0 = Host, 1 = Guest
  uint8_t flags = 0;
  uint8_t eff4 = 4;
  uint16_t damage = 0;
  uint16_t recoil = 0;
  uint16_t hp[2] = { 0, 0 };  // [0] = Host, [1] = Guest
  uint8_t result = BR_NONE;
  uint8_t koAction = PKO_NONE;
  uint8_t nextIdx = 0;

  bool special() const { return (flags & PVP_TF_SPECIAL) != 0; }
  bool crit() const { return (flags & PVP_TF_CRIT) != 0; }
  bool sudden() const { return (flags & PVP_TF_SUDDEN) != 0; }
};

static inline uint8_t pvpClampGene(uint8_t g) { return g < GENE_MIN ? GENE_MIN : (g > GENE_MAX ? GENE_MAX : g); }
static inline uint8_t pvpClampTrain(uint8_t t) { return t > 100 ? 100 : t; }

static inline Fighter pvpMakeFighter(const PvpPetSpec &s, bool fair) {
  uint16_t lv = fair ? PVP_FAIR_LEVEL : linkClampLv(s.level);
  return makeFighter(linkClampDex(s.dex) >= 1 ? s.dex : 1, lv,
                     pvpClampGene(s.gAtk), pvpClampGene(s.gDef), pvpClampGene(s.gSpe),
                     pvpClampTrain(s.tAtk), pvpClampTrain(s.tDef), pvpClampTrain(s.tSpe));
}

static inline uint8_t pvpPackTeam(uint8_t out[PVP_TEAM_MAX_LEN], const PvpTeamMsg &t) {
  uint8_t n = t.count > TEAM_MAX ? TEAM_MAX : t.count;
  if (n == 0) return 0;
  out[0] = n;
  out[1] = t.flags;
  for (uint8_t i = 0; i < n; i++) {
    uint8_t *p = out + PVP_TEAM_HDR_LEN + i * PVP_PET_WIRE_LEN;
    const PvpPetSpec &s = t.pets[i];
    int16_t d = linkClampDex(s.dex);
    if (d < 1) d = 1;
    linkWriteU16(p, (uint16_t)d);
    p[2] = s.shiny ? 1 : 0;
    p[3] = linkClampLv(s.level);
    p[4] = pvpClampGene(s.gAtk);
    p[5] = pvpClampGene(s.gDef);
    p[6] = pvpClampGene(s.gSpe);
    p[7] = pvpClampTrain(s.tAtk);
    p[8] = pvpClampTrain(s.tDef);
    p[9] = pvpClampTrain(s.tSpe);
    memset(p + 10, 0, LINK_NAME_MAX);
    char clean[LINK_NAME_MAX];
    linkSanitizeName(clean, sizeof(clean), s.nick, LINK_NAME_MAX);
    strncpy((char *)(p + 10), clean, LINK_NAME_MAX - 1);
  }
  return (uint8_t)(PVP_TEAM_HDR_LEN + n * PVP_PET_WIRE_LEN);
}

static inline bool pvpUnpackTeam(const uint8_t *in, uint8_t len, PvpTeamMsg &out) {
  if (!in || len < PVP_TEAM_HDR_LEN) return false;
  uint8_t n = in[0];
  if (n < 1 || n > TEAM_MAX) return false;
  if (len < (uint8_t)(PVP_TEAM_HDR_LEN + n * PVP_PET_WIRE_LEN)) return false;
  out = PvpTeamMsg{};
  out.count = n;
  out.flags = in[1];
  for (uint8_t i = 0; i < n; i++) {
    const uint8_t *p = in + PVP_TEAM_HDR_LEN + i * PVP_PET_WIRE_LEN;
    int16_t d = linkClampDex((int16_t)linkReadU16(p));
    if (d < 1) return false;
    PvpPetSpec &s = out.pets[i];
    s.dex = d;
    s.shiny = p[2] ? 1 : 0;
    s.level = linkClampLv(p[3]);
    s.gAtk = pvpClampGene(p[4]);
    s.gDef = pvpClampGene(p[5]);
    s.gSpe = pvpClampGene(p[6]);
    s.tAtk = pvpClampTrain(p[7]);
    s.tDef = pvpClampTrain(p[8]);
    s.tSpe = pvpClampTrain(p[9]);
    linkSanitizeName(s.nick, sizeof(s.nick), (const char *)(p + 10), LINK_NAME_MAX);
  }
  return true;
}

static inline void pvpPackStart(uint8_t out[PVP_START_LEN], uint32_t seed, bool fair) {
  linkWriteU32(out, seed);
  out[4] = fair ? 1 : 0;
}

static inline bool pvpUnpackStart(const uint8_t *in, uint8_t len, uint32_t &seed, bool &fair) {
  if (!in || len < PVP_START_LEN) return false;
  seed = linkReadU32(in);
  fair = in[4] != 0;
  return seed != 0;
}

static inline void pvpPackTurn(uint8_t out[PVP_TURN_LEN], const PvpTurnMsg &m) {
  linkWriteU16(out, m.turnSeq);
  out[2] = m.pairing;
  out[3] = m.index;
  out[4] = m.attacker ? 1 : 0;
  out[5] = m.flags;
  out[6] = m.eff4;
  linkWriteU16(out + 7, m.damage);
  linkWriteU16(out + 9, m.recoil);
  linkWriteU16(out + 11, m.hp[0]);
  linkWriteU16(out + 13, m.hp[1]);
  out[15] = m.result;
  out[16] = m.koAction;
  out[17] = m.nextIdx;
}

static inline bool pvpUnpackTurn(const uint8_t *in, uint8_t len, PvpTurnMsg &out) {
  if (!in || len < PVP_TURN_LEN) return false;
  out = PvpTurnMsg{};
  out.turnSeq = linkReadU16(in);
  out.pairing = in[2];
  out.index = in[3];
  out.attacker = in[4] ? 1 : 0;
  out.flags = in[5];
  out.eff4 = in[6] > 16 ? 4 : in[6];
  out.damage = linkReadU16(in + 7);
  out.recoil = linkReadU16(in + 9);
  out.hp[0] = linkReadU16(in + 11);
  out.hp[1] = linkReadU16(in + 13);
  out.result = in[15] <= BR_DRAW ? in[15] : (uint8_t)BR_NONE;
  out.koAction = in[16] <= PKO_WIN_GUEST ? in[16] : (uint8_t)PKO_NONE;
  out.nextIdx = in[17] < TEAM_MAX ? in[17] : 0;
  return out.turnSeq != 0;
}

static inline void pvpPackSpecial(uint8_t out[PVP_SPECIAL_LEN], uint8_t pairing, uint8_t seq) {
  out[0] = pairing;
  out[1] = seq;
}

static inline bool pvpUnpackSpecial(const uint8_t *in, uint8_t len, uint8_t &pairing, uint8_t &seq) {
  if (!in || len < PVP_SPECIAL_LEN) return false;
  pairing = in[0];
  seq = in[1];
  return true;
}

static inline void pvpPackPick(uint8_t out[PVP_PICK_LEN], uint8_t pairing, uint8_t side, uint8_t petIdx) {
  out[0] = pairing;
  out[1] = side ? 1 : 0;
  out[2] = petIdx < TEAM_MAX ? petIdx : 0;
}

static inline bool pvpUnpackPick(const uint8_t *in, uint8_t len, uint8_t &pairing, uint8_t &side, uint8_t &petIdx) {
  if (!in || len < PVP_PICK_LEN) return false;
  pairing = in[0];
  side = in[1] ? 1 : 0;
  petIdx = in[2] < TEAM_MAX ? in[2] : 0;
  return true;
}

// ---------- motor PvpRun (lado 0 = Anfitrion, lado 1 = Invitado) ----------

struct PvpRun {
  PvpTeamMsg spec[2];          // fichas de ambos equipos (0 = Host, 1 = Guest)
  Fighter team[2][TEAM_MAX];   // estado de combate con HP heredada
  uint8_t teamN[2] = { 0, 0 };
  uint8_t active[2] = { 0, 0 };
  bool fair = false;
  Battle eng;
  SpecialMeter meter[2];       // [0] Host, [1] Guest
  bool guestSpecialArmed = false;  // el invitado mando LMSG_BT_SPECIAL para este cruce
  uint8_t pairing = 0;         // numero de cruce (sube en cada relevo)
  uint16_t turnSeq = 0;        // contador de LMSG_BT_TURN
  uint8_t winner = PVP_WIN_NONE;
  uint8_t koSide = 0xFF;       // lado caido pendiente de relevo (0 o 1), 0xFF si ninguno
  bool pickNeeded = false;     // true si koSide tiene 2+ vivos (ventana de 6 s)
  uint8_t autoNextIdx = 0;     // siguiente bicho si solo queda 1 vivo
  uint32_t rng = 1;

  void begin(const PvpTeamMsg &hostTeam, const PvpTeamMsg &guestTeam, bool fairRule, uint32_t seed) {
    *this = PvpRun{};
    fair = fairRule;
    rng = seed ^ 0x50565034u;
    if (!rng) rng = 1;
    spec[0] = hostTeam;
    spec[1] = guestTeam;
    teamN[0] = hostTeam.count > TEAM_MAX ? TEAM_MAX : hostTeam.count;
    teamN[1] = guestTeam.count > TEAM_MAX ? TEAM_MAX : guestTeam.count;
    for (uint8_t s = 0; s < 2; s++) {
      for (uint8_t i = 0; i < teamN[s]; i++) {
        team[s][i] = pvpMakeFighter(spec[s].pets[i], fair);
        team[s][i].hp = team[s][i].maxHp;
      }
      active[s] = 0;
    }
    if (teamN[0] == 0 && teamN[1] == 0) {
      winner = PVP_WIN_HOST;
      return;
    }
    if (teamN[0] == 0) {
      winner = PVP_WIN_GUEST;
      return;
    }
    if (teamN[1] == 0) {
      winner = PVP_WIN_HOST;
      return;
    }
    eng.beginCarry(team[0][0], team[1][0], battleRand(rng));
  }

  bool over() const { return winner != PVP_WIN_NONE; }
  bool koPending() const { return !over() && koSide != 0xFF; }

  bool isAlive(uint8_t side, uint8_t idx) const {
    return side < 2 && idx < teamN[side] && team[side][idx].hp > 0;
  }

  uint8_t aliveCount(uint8_t side) const {
    if (side >= 2) return 0;
    uint8_t c = 0;
    for (uint8_t i = 0; i < teamN[side]; i++)
      if (team[side][i].hp > 0) c++;
    return c;
  }

  // siguiente bicho vivo en orden circular tras el activo (respaldo al agotar 6 s o con 1 vivo)
  uint8_t nextAlive(uint8_t side) const {
    if (side >= 2 || teamN[side] == 0) return 0;
    for (uint8_t k = 1; k <= teamN[side]; k++) {
      uint8_t idx = (uint8_t)((active[side] + k) % teamN[side]);
      if (team[side][idx].hp > 0) return idx;
    }
    return active[side];
  }

  // toque local del jugador (`side` = 0 en Host, 1 en Guest). Devuelve true si sumo pastilla.
  bool tapLocal(uint8_t side) {
    if (side >= 2 || over() || koPending() || eng.over()) return false;
    return meter[side].tap();
  }

  // el anfitrion recibe LMSG_BT_SPECIAL del invitado
  bool onGuestSpecial(uint8_t msgPairing) {
    if (over() || koPending() || msgPairing != pairing) return false;
    if (meter[1].locked()) return false;
    guestSpecialArmed = true;
    meter[1].pips = SPECIAL_TAPS;
    return true;
  }

  // solo Anfitrion: ejecuta el siguiente ataque y devuelve la trama LMSG_BT_TURN
  PvpTurnMsg stepHost() {
    PvpTurnMsg m;
    if (over() || koPending() || eng.over()) return m;
    uint8_t atkSide = eng.nextAttacker();
    bool sp = false;
    if (atkSide == 0) {
      sp = meter[0].useForAttack();
    } else {
      if (guestSpecialArmed && !meter[1].locked()) {
        sp = true;
        guestSpecialArmed = false;
        meter[1].pips = 0;
        meter[1].cooldown = SPECIAL_COOLDOWN;
      } else {
        guestSpecialArmed = false;
        if (meter[1].cooldown > 0) meter[1].cooldown--;
      }
    }

    BattleEvent ev = eng.step(sp);
    team[0][active[0]].hp = ev.hp[0];
    team[1][active[1]].hp = ev.hp[1];

    m.turnSeq = ++turnSeq;
    m.pairing = pairing;
    m.index = ev.index;
    m.attacker = ev.attacker;
    m.flags = (ev.special ? PVP_TF_SPECIAL : 0) | (ev.crit ? PVP_TF_CRIT : 0) | (ev.sudden ? PVP_TF_SUDDEN : 0);
    m.eff4 = ev.eff4;
    m.damage = ev.damage;
    m.recoil = ev.recoil;
    m.hp[0] = ev.hp[0];
    m.hp[1] = ev.hp[1];
    m.result = ev.result;

    if (ev.result != BR_NONE) {
      uint8_t fallen = (ev.result == BR_WIN_A) ? 1 : 0;
      team[fallen][active[fallen]].hp = 0;
      uint8_t left = aliveCount(fallen);
      if (left == 0) {
        winner = (fallen == 1) ? PVP_WIN_HOST : PVP_WIN_GUEST;
        m.koAction = (winner == PVP_WIN_HOST) ? PKO_WIN_HOST : PKO_WIN_GUEST;
        koSide = 0xFF;
        pickNeeded = false;
      } else if (left == 1) {
        koSide = fallen;
        pickNeeded = false;
        autoNextIdx = nextAlive(fallen);
        m.koAction = (fallen == 0) ? PKO_AUTO_HOST : PKO_AUTO_GUEST;
        m.nextIdx = autoNextIdx;
      } else {
        koSide = fallen;
        pickNeeded = true;
        autoNextIdx = nextAlive(fallen);
        m.koAction = (fallen == 0) ? PKO_PICK_HOST : PKO_PICK_GUEST;
        m.nextIdx = autoNextIdx;
      }
    }
    return m;
  }

  // solo Invitado: aplica una trama LMSG_BT_TURN del anfitrion y rellena BattleEvent para animar
  bool applyGuestTurn(const PvpTurnMsg &m, BattleEvent &outEv) {
    if (over() || m.turnSeq <= turnSeq) return false;
    turnSeq = m.turnSeq;
    uint16_t hp0 = m.hp[0] > team[0][active[0]].maxHp ? team[0][active[0]].maxHp : m.hp[0];
    uint16_t hp1 = m.hp[1] > team[1][active[1]].maxHp ? team[1][active[1]].maxHp : m.hp[1];
    team[0][active[0]].hp = hp0;
    team[1][active[1]].hp = hp1;
    eng.f[0].hp = hp0;
    eng.f[1].hp = hp1;
    eng.attacks = (uint8_t)(m.index + 1);
    eng.result = m.result;

    // sincroniza el medidor local del invitado cuando ataca el invitado
    if (m.attacker == 1) {
      if (m.special()) {
        meter[1].pips = 0;
        meter[1].cooldown = SPECIAL_COOLDOWN;
      } else if (meter[1].cooldown > 0) {
        meter[1].cooldown--;
      }
    }

    outEv = BattleEvent{};
    outEv.index = m.index;
    outEv.attacker = m.attacker;
    outEv.damage = m.damage;
    outEv.eff4 = m.eff4;
    outEv.crit = m.crit();
    outEv.special = m.special();
    outEv.hp[0] = hp0;
    outEv.hp[1] = hp1;
    outEv.result = m.result;
    outEv.recoil = m.recoil;
    outEv.sudden = m.sudden();

    if (m.koAction == PKO_WIN_HOST) {
      winner = PVP_WIN_HOST;
      koSide = 0xFF;
      pickNeeded = false;
    } else if (m.koAction == PKO_WIN_GUEST) {
      winner = PVP_WIN_GUEST;
      koSide = 0xFF;
      pickNeeded = false;
    } else if (m.koAction == PKO_PICK_HOST || m.koAction == PKO_AUTO_HOST) {
      koSide = 0;
      pickNeeded = (m.koAction == PKO_PICK_HOST);
      autoNextIdx = isAlive(0, m.nextIdx) ? m.nextIdx : nextAlive(0);
    } else if (m.koAction == PKO_PICK_GUEST || m.koAction == PKO_AUTO_GUEST) {
      koSide = 1;
      pickNeeded = (m.koAction == PKO_PICK_GUEST);
      autoNextIdx = isAlive(1, m.nextIdx) ? m.nextIdx : nextAlive(1);
    }
    return true;
  }

  // compromete el relevo del lado `side` por el bicho `idx` (en ambos lados)
  uint8_t commitSwap(uint8_t side, uint8_t idx) {
    if (side >= 2 || over()) return 0;
    if (!isAlive(side, idx)) idx = nextAlive(side);
    active[side] = idx;
    meter[side] = SpecialMeter{};
    if (side == 1) guestSpecialArmed = false;
    pairing++;
    koSide = 0xFF;
    pickNeeded = false;
    eng.beginCarry(team[0][active[0]], team[1][active[1]], battleRand(rng));
    return idx;
  }
};

// ---------- PvpBot: oponente simulado 4v4 para pruebas en una sola placa (LINKBOT battle) ----------

struct PvpBot : LinkBotApp {
  PvpTeamMsg botTeam;
  PvpTeamMsg peerTeam;
  bool teamPending = false;
  uint32_t teamAt = 0;
  bool botReady = false;
  bool peerReady = false;
  bool running = false;
  bool fair = false;
  PvpRun run;
  uint32_t nextActAt = 0;
  uint32_t pickDeadline = 0;
  uint8_t specialSeq = 0;
  uint8_t guestTapCount = 0;

  void buildDefaultTeam(const LinkIdentity &id) {
    botTeam = PvpTeamMsg{};
    botTeam.count = 3;
    botTeam.flags = PVP_F_REWARD_OK;
    int16_t dexes[3] = { id.leadDex >= 1 ? id.leadDex : (int16_t)25, 6, 9 };
    if (dexes[0] == 6) dexes[1] = 3;
    if (dexes[0] == 9) dexes[2] = 3;
    uint8_t lv = linkClampLv(id.leadLv);
    for (uint8_t i = 0; i < 3; i++) {
      PvpPetSpec &p = botTeam.pets[i];
      p.dex = linkClampDex(dexes[i]);
      if (p.dex < 1) p.dex = 25;
      p.shiny = (i == 0 && id.leadShiny) ? 1 : 0;
      p.level = lv;
      p.gAtk = p.gDef = p.gSpe = 100;
      p.tAtk = p.tDef = p.tSpe = 35;
      linkSanitizeName(p.nick, sizeof(p.nick), dexName(p.dex), LINK_NAME_MAX);
    }
  }

  void reset() override {
    teamPending = botReady = peerReady = running = false;
    teamAt = nextActAt = pickDeadline = 0;
    specialSeq = guestTapCount = 0;
    run = PvpRun{};
  }

  void onEvent(LinkSession &sess, const LinkEvent &ev, uint32_t now) override {
    if (sess.mode != LMODE_BATTLE) return;
    if (ev.kind == LEV_CONNECTED || ev.kind == LEV_REMATCH_GO) {
      reset();
      fair = sess.battleFair();
      buildDefaultTeam(sess.self);
      teamPending = true;
      teamAt = now + 700;
    } else if (ev.kind == LEV_ENDED) {
      reset();
    } else if (ev.kind == LEV_APP_MSG) {
      if (ev.msgType == LMSG_BT_TEAM) {
        PvpTeamMsg tm;
        if (pvpUnpackTeam(ev.data, ev.len, tm)) {
          peerTeam = tm;
          peerReady = true;
          tryStartHost(sess, now);
        }
      } else if (ev.msgType == LMSG_BT_START) {
        uint32_t seed = 0;
        bool f = false;
        if (pvpUnpackStart(ev.data, ev.len, seed, f) && botReady && peerReady && !running) {
          fair = f;
          if (sess.isHost) run.begin(botTeam, peerTeam, fair, seed);
          else run.begin(peerTeam, botTeam, fair, seed);
          running = true;
          nextActAt = now + INTRO_MS;
        }
      } else if (ev.msgType == LMSG_BT_TURN && running && !sess.isHost) {
        PvpTurnMsg tm;
        BattleEvent bev;
        if (pvpUnpackTurn(ev.data, ev.len, tm) && run.applyGuestTurn(tm, bev)) {
          if (run.koPending()) {
            if (run.koSide == 1 && run.pickNeeded) {
              // el bot (invitado) elige su siguiente bicho tras 900 ms
              pickDeadline = now + 900;
            } else if (!run.pickNeeded) {
              run.commitSwap(run.koSide, run.autoNextIdx);
            }
          }
          // el bot invitado carga especial de vez en cuando
          if (!run.over() && !run.koPending() && !run.meter[1].locked()) {
            guestTapCount++;
            if (guestTapCount >= 3) {
              guestTapCount = 0;
              uint8_t sp[PVP_SPECIAL_LEN];
              pvpPackSpecial(sp, run.pairing, ++specialSeq);
              sess.sendApp(LMSG_BT_SPECIAL, sp, PVP_SPECIAL_LEN, true, now);
            }
          }
        }
      } else if (ev.msgType == LMSG_BT_SPECIAL && running && sess.isHost) {
        uint8_t pair = 0, sq = 0;
        if (pvpUnpackSpecial(ev.data, ev.len, pair, sq)) run.onGuestSpecial(pair);
      } else if (ev.msgType == LMSG_BT_PICK && running) {
        uint8_t pair = 0, side = 0, idx = 0;
        if (pvpUnpackPick(ev.data, ev.len, pair, side, idx)) {
          if (sess.isHost) {
            if (run.koPending() && run.pickNeeded && run.koSide == 1 && side == 1 && pair == run.pairing) {
              uint8_t chosen = run.commitSwap(1, idx);
              uint8_t pk[PVP_PICK_LEN];
              pvpPackPick(pk, (uint8_t)(run.pairing - 1), 1, chosen);
              sess.sendApp(LMSG_BT_PICK, pk, PVP_PICK_LEN, true, now);
              nextActAt = now + ATTACK_MS;
              pickDeadline = 0;
            }
          } else {
            if (run.koPending() && pair == run.pairing && side == run.koSide) {
              run.commitSwap(side, idx);
              pickDeadline = 0;
            }
          }
        }
      }
    }
  }

  void onTick(LinkSession &sess, uint32_t now) override {
    if (sess.mode != LMODE_BATTLE) return;
    if (teamPending && (int32_t)(now - teamAt) >= 0) {
      teamPending = false;
      botReady = true;
      uint8_t pl[PVP_TEAM_MAX_LEN];
      uint8_t n = pvpPackTeam(pl, botTeam);
      if (n > 0) sess.sendApp(LMSG_BT_TEAM, pl, n, true, now);
      tryStartHost(sess, now);
    }
    if (!running || run.over()) return;

    if (sess.isHost) {
      if (run.koPending()) {
        if (!run.pickNeeded) {
          if ((int32_t)(now - nextActAt) >= 0) {
            run.commitSwap(run.koSide, run.autoNextIdx);
            nextActAt = now + ATTACK_MS;
          }
        } else if (pickDeadline && (int32_t)(now - pickDeadline) >= 0) {
          uint8_t side = run.koSide;
          uint8_t prevPair = run.pairing;
          uint8_t chosen = run.commitSwap(side, run.nextAlive(side));
          uint8_t pk[PVP_PICK_LEN];
          pvpPackPick(pk, prevPair, side, chosen);
          sess.sendApp(LMSG_BT_PICK, pk, PVP_PICK_LEN, true, now);
          nextActAt = now + ATTACK_MS;
          pickDeadline = 0;
        }
      } else if ((int32_t)(now - nextActAt) >= 0) {
        // el bot anfitrion toca su medidor 2 veces por turno propio
        if (run.eng.nextAttacker() == 0) {
          run.tapLocal(0);
          run.tapLocal(0);
        }
        PvpTurnMsg tm = run.stepHost();
        uint8_t pl[PVP_TURN_LEN];
        pvpPackTurn(pl, tm);
        sess.sendApp(LMSG_BT_TURN, pl, PVP_TURN_LEN, true, now);
        if (run.koPending()) {
          if (run.pickNeeded) {
            pickDeadline = now + (run.koSide == 0 ? 1000UL : PVP_PICK_MS);
          } else {
            nextActAt = now + 1500UL;
          }
        } else {
          nextActAt = now + ATTACK_MS;
        }
      }
    } else {
      // bot invitado enviando su eleccion tras KO
      if (run.koPending() && run.koSide == 1 && run.pickNeeded && pickDeadline && (int32_t)(now - pickDeadline) >= 0) {
        pickDeadline = 0;
        uint8_t pk[PVP_PICK_LEN];
        pvpPackPick(pk, run.pairing, 1, run.nextAlive(1));
        sess.sendApp(LMSG_BT_PICK, pk, PVP_PICK_LEN, true, now);
      }
    }
  }

private:
  void tryStartHost(LinkSession &sess, uint32_t now) {
    if (!sess.isHost || !botReady || !peerReady || running) return;
    uint8_t st[PVP_START_LEN];
    pvpPackStart(st, sess.sharedSeed, fair);
    sess.sendApp(LMSG_BT_START, st, PVP_START_LEN, true, now);
    run.begin(botTeam, peerTeam, fair, sess.sharedSeed);
    running = true;
    nextActAt = now + INTRO_MS;
  }
};
