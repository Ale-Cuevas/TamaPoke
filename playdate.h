#pragma once
// ============================================================================================
//  playdate.h: citas de juego 1v1 entre dos placas (docs/LINK.md §4, Rama 2)
// ============================================================================================
// Logica pura, sin hardware, probada en el PC (test/test_playdate.cpp):
// - Bloque NVS "lnk" con topes diarios de citas y combates multijugador (version + CRC-16).
// - Tramas de aplicacion LMSG_PD_READY, LMSG_PD_START y LMSG_PD_EMOTE con saneado estricto.
// - Tabla de regalos gratis ponderada por la baya favorita del bicho amigo (PD_GIFT_* en tuning.h).
// - Tirada y especie del Huevo de amistad (EGO_FRIEND): lineal con el vinculo del bicho amigo
//   (FEGG_BASE_PCT..FEGG_MAX_PCT), independiente de generacion (speciesOnBoard / dexBoardBase).
// - Guion determinista de 50 s (PLAYDATE_MS) a partir de sharedSeed: saludo, 3-4 actividades,
//   intercambio de regalos, despedida y emoticonos en vivo al tocar.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "artset.h"
#include "box.h"
#include "food.h"
#include "link_proto.h"
#include "pal_fx.h"
#include "tuning.h"

// ---------- bloque NVS "lnk" (tope diario de recompensas de Enlace) ----------

#define LINK_DAY_VER 1

struct __attribute__((packed)) LinkDaySave {
  uint8_t ver;             // LINK_DAY_VER
  uint32_t day;            // epoch / 86400 (0 si no hay RTC)
  uint8_t battlesToday;    // combates PvP premiados hoy (Rama 3)
  uint8_t playdatesToday;  // citas de juego premiadas hoy (Rama 2)
  uint16_t crc;            // CRC-16/CCITT-FALSE de todo lo anterior
};
static_assert(sizeof(LinkDaySave) == 9, "\"lnk\": 9 bytes");

static inline uint16_t linkDayCrc(const LinkDaySave &d) {
  return crc16((const uint8_t *)&d, offsetof(LinkDaySave, crc));
}
static inline void linkDaySeal(LinkDaySave &d) {
  d.ver = LINK_DAY_VER;
  d.crc = linkDayCrc(d);
}
static inline bool linkDayValid(const LinkDaySave &d) {
  return d.ver == LINK_DAY_VER && d.crc == linkDayCrc(d);
}
static inline void linkDayInit(LinkDaySave &d) {
  memset(&d, 0, sizeof(d));
  d.ver = LINK_DAY_VER;
  d.crc = linkDayCrc(d);
}
static inline void linkDayRollover(LinkDaySave &d, uint32_t today) {
  if (today != 0 && d.day != today) {
    d.day = today;
    d.battlesToday = 0;
    d.playdatesToday = 0;
  }
}
static inline uint8_t linkPlaydatesLeft(const LinkDaySave &d, uint32_t today) {
  uint8_t used = (today != 0 && d.day != today) ? 0 : d.playdatesToday;
  return used < PLAYDATE_REWARD_CAP_DAY ? (uint8_t)(PLAYDATE_REWARD_CAP_DAY - used) : 0;
}
static inline uint8_t linkBattlesLeft(const LinkDaySave &d, uint32_t today) {
  uint8_t used = (today != 0 && d.day != today) ? 0 : d.battlesToday;
  return used < PVP_REWARD_CAP_DAY ? (uint8_t)(PVP_REWARD_CAP_DAY - used) : 0;
}

// ---------- tramas de aplicacion de cita de juego ----------

// PD_READY (19 B): dex(2) shiny(1) lv(1) bond(1) favBerry(1) flags(1) nick(12)
#define PD_READY_LEN 19
// PD_START (4 B): seed(4)
#define PD_START_LEN 4
// PD_EMOTE (2 B): emote(1) seq(1)
#define PD_EMOTE_LEN 2

enum : uint8_t {
  PD_F_REWARD_OK = 1 << 0,
};

enum PdEmoteKind : uint8_t {
  PD_EM_HEART = 0,
  PD_EM_NOTE = 1,
  PD_EM_SPARKLE = 2,
  PD_EM_COUNT = 3,
};

static inline PalEmote pdEmoteToPal(uint8_t k) {
  switch (k) {
    case PD_EM_NOTE:    return PE_NOTE;
    case PD_EM_SPARKLE: return PE_SPARKLE;
    default:            return PE_HEART;
  }
}

struct PlaydatePetInfo {
  int16_t dex = 0;
  uint8_t shiny = 0;
  uint8_t lv = 1;
  uint8_t bond = 0;
  uint8_t favBerry = 0;
  uint8_t flags = 0;
  char nick[LINK_NAME_MAX] = "";
};

static inline void pdPackReady(uint8_t out[PD_READY_LEN], const PlaydatePetInfo &p) {
  int16_t d = linkClampDex(p.dex);
  linkWriteU16(out, (uint16_t)d);
  out[2] = p.shiny ? 1 : 0;
  out[3] = linkClampLv(p.lv);
  out[4] = p.bond > 100 ? 100 : p.bond;
  out[5] = berryLive((uint8_t)(p.favBerry % BERRY_COLORS));
  out[6] = p.flags;
  memset(out + 7, 0, LINK_NAME_MAX);
  char clean[LINK_NAME_MAX];
  linkSanitizeName(clean, sizeof(clean), p.nick, LINK_NAME_MAX);
  strncpy((char *)(out + 7), clean, LINK_NAME_MAX - 1);
}

static inline bool pdUnpackReady(const uint8_t *in, uint8_t len, PlaydatePetInfo &out) {
  if (!in || len < PD_READY_LEN) return false;
  int16_t d = linkClampDex((int16_t)linkReadU16(in));
  if (d < 1) return false;
  out.dex = d;
  out.shiny = in[2] ? 1 : 0;
  out.lv = linkClampLv(in[3]);
  out.bond = in[4] > 100 ? 100 : in[4];
  out.favBerry = berryLive((uint8_t)(in[5] % BERRY_COLORS));
  out.flags = in[6];
  linkSanitizeName(out.nick, sizeof(out.nick), (const char *)(in + 7), LINK_NAME_MAX);
  return true;
}

static inline void pdPackStart(uint8_t out[PD_START_LEN], uint32_t seed) { linkWriteU32(out, seed); }
static inline bool pdUnpackStart(const uint8_t *in, uint8_t len, uint32_t &seed) {
  if (!in || len < PD_START_LEN) return false;
  seed = linkReadU32(in);
  return seed != 0;
}

static inline void pdPackEmote(uint8_t out[PD_EMOTE_LEN], uint8_t emote, uint8_t seq) {
  out[0] = (uint8_t)(emote % PD_EM_COUNT);
  out[1] = seq;
}
static inline bool pdUnpackEmote(const uint8_t *in, uint8_t len, uint8_t &emote, uint8_t &seq) {
  if (!in || len < PD_EMOTE_LEN) return false;
  emote = (uint8_t)(in[0] % PD_EM_COUNT);
  seq = in[1];
  return true;
}

// ---------- regalos gratis y Huevo de amistad ----------

// ids de objetos de la mochila (pet.h IT_*, aqui como constantes para no depender de pet.h;
// una static_assert en pet.cpp comprueba que coinciden)
#define PD_IT_GOLDEN 0
#define PD_IT_PROTEIN 1
#define PD_IT_IRON 2
#define PD_IT_CARBOS 3
#define PD_IT_CAKE 7
#define PD_IT_BERRY0 10
#define PD_IT_EDRINK 17

// sortea el regalo gratis de la cita de juego (no gasta la mochila de nadie).
// roll100 en 0..99, subRoll para elegir color de baya o vitamina.
static inline uint8_t pdRollGift(uint8_t friendFavBerry, uint32_t roll100, uint32_t subRoll) {
  uint32_t r = roll100 % 100;
  uint8_t fav = berryLive((uint8_t)(friendFavBerry % BERRY_COLORS));
  if (r < PD_GIFT_FAV_BERRY) return (uint8_t)(PD_IT_BERRY0 + fav);
  r -= PD_GIFT_FAV_BERRY;
  if (r < PD_GIFT_OTHER_BERRY) return (uint8_t)(PD_IT_BERRY0 + berryOffered((uint8_t)(subRoll % BERRY_OFFERED)));
  r -= PD_GIFT_OTHER_BERRY;
  if (r < PD_GIFT_CAKE) return PD_IT_CAKE;
  r -= PD_GIFT_CAKE;
  if (r < PD_GIFT_GOLDEN) return PD_IT_GOLDEN;
  r -= PD_GIFT_GOLDEN;
  if (r < PD_GIFT_VITAMIN) {
    static const uint8_t VITS[3] = { PD_IT_PROTEIN, PD_IT_IRON, PD_IT_CARBOS };
    return VITS[subRoll % 3];
  }
  return PD_IT_EDRINK;
}

// probabilidad (%) de recibir un Huevo de amistad: lineal con el vinculo del bicho amigo (0 -> 10 %, 100 -> 60 %)
static inline uint8_t pdFriendEggChance(uint8_t friendBond) {
  if (friendBond > 100) friendBond = 100;
  return (uint8_t)(FEGG_BASE_PCT + ((uint16_t)friendBond * (FEGG_MAX_PCT - FEGG_BASE_PCT)) / 100);
}

// equivalente a dexBoardBase(dex) parametrizado por `has` (para probar conjuntos reducidos en el PC)
static inline int16_t pdBoardBase(int16_t dex, SpeciesPred has = speciesOnBoardP) {
  if (dex < 1 || dex > DEX_COUNT) return 0;
  int16_t b = DEX_TBL[dex].base;
  if (b >= 1 && has(b)) return b;
  int16_t cur = dex;
  for (int guard = 0; guard < 4; guard++) {
    int16_t p = dexPrevo(cur);
    if (p < 1 || !has(p)) break;
    cur = p;
  }
  return has(cur) ? cur : 0;
}

static inline bool pdIsBaseCandidate(int16_t d, SpeciesPred has) {
  if (d < 1 || d > DEX_COUNT || !has(d)) return false;
  uint8_t r = DEX_TBL[d].rarity;
  if (r == R_LEGENDARIO || r == R_ENCUENTRO) return false;
  return pdBoardBase(d, has) == d;
}

// especie del Huevo de amistad:
// - si la linea del bicho amigo no es legendaria ni exclusiva de encuentro y su base en esta placa existe, devuelve esa base;
// - si no (especie fuera de la placa o legendaria/exclusiva), elige al azar una especie base de esta placa
//   no legendaria del mismo type1 (o type2, o cualquiera de la placa).
static inline int16_t pdFriendEggSpecies(int16_t friendDex, uint32_t rngVal, SpeciesPred has = speciesOnBoardP) {
  if (friendDex >= 1 && friendDex <= DEX_COUNT) {
    uint8_t fr = DEX_TBL[friendDex].rarity;
    if (fr != R_LEGENDARIO && fr != R_ENCUENTRO) {
      int16_t b = pdBoardBase(friendDex, has);
      if (b >= 1 && has(b)) {
        uint8_t br = DEX_TBL[b].rarity;
        if (br != R_LEGENDARIO && br != R_ENCUENTRO) return b;
      }
    }
  }

  uint8_t t1 = (friendDex >= 1 && friendDex <= DEX_COUNT) ? DEX_TBL[friendDex].type1 : (uint8_t)TY_NONE;
  uint8_t t2 = (friendDex >= 1 && friendDex <= DEX_COUNT) ? DEX_TBL[friendDex].type2 : (uint8_t)TY_NONE;

  auto pickType = [&](uint8_t ty) -> int16_t {
    if (ty == TY_NONE) return 0;
    uint16_t count = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      if (!pdIsBaseCandidate(d, has)) continue;
      if (DEX_TBL[d].type1 == ty || DEX_TBL[d].type2 == ty) count++;
    }
    if (!count) return 0;
    uint16_t target = (uint16_t)(rngVal % count);
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      if (!pdIsBaseCandidate(d, has)) continue;
      if (DEX_TBL[d].type1 == ty || DEX_TBL[d].type2 == ty) {
        if (target-- == 0) return d;
      }
    }
    return 0;
  };

  int16_t res = pickType(t1);
  if (res > 0) return res;
  res = pickType(t2);
  if (res > 0) return res;

  // ultimo recurso: cualquier base no legendaria en esta placa
  uint16_t count = 0;
  for (int16_t d = 1; d <= DEX_COUNT; d++)
    if (pdIsBaseCandidate(d, has)) count++;
  if (!count) return 1;
  uint16_t target = (uint16_t)(rngVal % count);
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    if (pdIsBaseCandidate(d, has) && target-- == 0) return d;
  }
  return 1;
}

// ---------- guion determinista de la cita (50 s) ----------

enum PdPhase : uint8_t {
  PD_PH_GREET = 0,  // 0..5 s: entrar y saludar
  PD_PH_ACT,        // 5..37 s: 3-4 actividades aleatorias
  PD_PH_GIFT,       // 37..45 s: intercambio y apertura de regalos
  PD_PH_BYE,        // 45..50 s: despedida y salida
  PD_PH_DONE,       // >= PLAYDATE_MS: pantalla de resultado
};

enum PdActKind : uint8_t {
  PDA_HOP = 0,      // saltos sincronizados con notas
  PDA_CHASE,        // correteo de lado a lado
  PDA_BALL,         // pases de pelota en arco
  PDA_NUZZLE,       // acercarse con corazones
  PDA_SPARKLE,      // chispas de tipo
  PDA_COUNT,
};

// tiempos de cada fase (ms), proporcionales a PLAYDATE_MS (50 s por defecto)
#define PD_GREET_END_MS 5000UL
#define PD_ACT_END_MS   37000UL
#define PD_GIFT_END_MS  45000UL

struct PlaydatePose {
  uint8_t phase = PD_PH_GREET;
  uint8_t actKind = PDA_HOP;
  uint8_t actIdx = 0;
  int16_t lx = -68, ly = 0;   // desplazamiento respecto al centro de la escena (tu bicho, izquierda)
  int16_t rx = 68, ry = 0;    // amigo (derecha)
  bool lHop = false, rHop = false;
  bool lWalk = false, rWalk = false;
  PalEmote lEmote = PE_NONE, rEmote = PE_NONE;
  bool sparkleBurst = false;
  uint16_t sparkleT = 0;      // ms dentro del destello (0..1200)
  bool ballActive = false;
  int16_t ballX = 0, ballY = 0;
  bool giftShown = false;
  bool giftOpened = false;
};

struct PlaydateScene {
  uint32_t seed = 0;
  uint32_t startedAt = 0;
  uint8_t actCount = 3;
  uint8_t acts[4] = { PDA_HOP, PDA_BALL, PDA_NUZZLE, PDA_SPARKLE };

  // emoticonos en vivo (toques locales y recibidos por radio)
  uint8_t myEmoteKind = PD_EM_HEART;
  uint32_t myEmoteAt = 0;
  uint8_t peerEmoteKind = PD_EM_HEART;
  uint32_t peerEmoteAt = 0;
  uint8_t nextEmoteSeq = 0;
  uint32_t lastTapAt = 0;

  void start(uint32_t sharedSeed, uint32_t now) {
    seed = sharedSeed ? sharedSeed : 0x5A17C0DEu;
    startedAt = now;
    myEmoteAt = 0;
    peerEmoteAt = 0;
    nextEmoteSeq = 0;
    lastTapAt = 0;
    uint32_t r = seed;
    actCount = (uint8_t)(3 + (linkNextRng(r) & 1u));  // 3 o 4 actividades
    uint8_t pool[PDA_COUNT] = { PDA_HOP, PDA_CHASE, PDA_BALL, PDA_NUZZLE, PDA_SPARKLE };
    for (uint8_t i = 0; i < actCount; i++) {
      uint8_t j = (uint8_t)(i + (linkNextRng(r) % (PDA_COUNT - i)));
      uint8_t tmp = pool[i];
      pool[i] = pool[j];
      pool[j] = tmp;
      acts[i] = pool[i];
    }
  }

  uint32_t elapsed(uint32_t now) const { return (uint32_t)(now - startedAt); }
  bool finished(uint32_t now) const { return elapsed(now) >= PLAYDATE_MS; }

  // toque local: devuelve true si debe enviar LMSG_PD_EMOTE (respetando PD_EMOTE_CD_MS)
  bool triggerMyEmote(uint32_t now, uint8_t &outKind, uint8_t &outSeq) {
    if (lastTapAt && (uint32_t)(now - lastTapAt) < PD_EMOTE_CD_MS) return false;
    lastTapAt = now;
    outKind = (uint8_t)(nextEmoteSeq % PD_EM_COUNT);
    outSeq = nextEmoteSeq++;
    myEmoteKind = outKind;
    myEmoteAt = now ? now : 1;
    return true;
  }

  void onPeerEmote(uint8_t kind, uint32_t now) {
    peerEmoteKind = (uint8_t)(kind % PD_EM_COUNT);
    peerEmoteAt = now ? now : 1;
  }

  // evalua la postura exacta de ambos bichos en el instante `now`
  PlaydatePose eval(uint32_t now) const {
    PlaydatePose p;
    uint32_t el = elapsed(now);
    if (el >= PLAYDATE_MS) {
      p.phase = PD_PH_DONE;
      p.lx = -170;
      p.rx = 170;
      return p;
    }

    if (el < PD_GREET_END_MS) {
      p.phase = PD_PH_GREET;
      if (el < 2400) {
        int32_t x = 160 - (int32_t)(92 * el / 2400);
        p.lx = (int16_t)-x;
        p.rx = (int16_t)x;
        p.lWalk = p.rWalk = true;
      } else {
        p.lx = -68;
        p.rx = 68;
        p.lHop = p.rHop = (el >= 2800 && el < 3800);
        p.lEmote = p.rEmote = (el < 3600) ? PE_EXCLAIM : PE_HEART;
      }
      return p;
    }

    if (el < PD_ACT_END_MS) {
      p.phase = PD_PH_ACT;
      uint32_t actSpan = (PD_ACT_END_MS - PD_GREET_END_MS) / actCount;
      uint32_t rel = el - PD_GREET_END_MS;
      uint8_t idx = (uint8_t)(rel / actSpan);
      if (idx >= actCount) idx = (uint8_t)(actCount - 1);
      uint32_t t = rel - idx * actSpan;
      p.actIdx = idx;
      p.actKind = acts[idx];

      switch (p.actKind) {
        case PDA_HOP: {
          p.lx = -68;
          p.rx = 68;
          uint32_t cyc = t % 1200;
          int16_t h = (cyc < 600) ? (int16_t)(18 * PAL_SIN16[(cyc * 8 / 600) & 15] / 100) : 0;
          p.ly = (int16_t)-h;
          p.ry = (int16_t)-h;
          p.lHop = p.rHop = true;
          p.lEmote = p.rEmote = PE_NOTE;
          break;
        }
        case PDA_CHASE: {
          // ambos corren juntos de izquierda a derecha y de vuelta
          uint32_t cyc = t % 3200;
          int16_t off;
          if (cyc < 1600) off = (int16_t)(-44 + (int32_t)(88 * cyc / 1600));
          else off = (int16_t)(44 - (int32_t)(88 * (cyc - 1600) / 1600));
          p.lx = (int16_t)(off - 42);
          p.rx = (int16_t)(off + 42);
          p.lWalk = p.rWalk = true;
          p.lEmote = (cyc < 1600) ? PE_NOTE : PE_EXCLAIM;
          p.rEmote = (cyc < 1600) ? PE_EXCLAIM : PE_NOTE;
          break;
        }
        case PDA_BALL: {
          p.lx = -76;
          p.rx = 76;
          p.ballActive = true;
          uint32_t cyc = t % 2000;
          bool toRight = cyc < 1000;
          uint32_t u = toRight ? cyc : (cyc - 1000);
          p.ballX = (int16_t)(toRight ? (-56 + (int32_t)(112 * u / 1000)) : (56 - (int32_t)(112 * u / 1000)));
          // arco parabolico de hasta 46 px de altura
          int32_t arc = (int32_t)(4 * u * (1000 - u) / 1000000);
          p.ballY = (int16_t)(-16 - 46 * arc);
          p.lHop = (!toRight && u > 800) || (toRight && u < 200);
          p.rHop = (toRight && u > 800) || (!toRight && u < 200);
          p.lEmote = p.lHop ? PE_NOTE : PE_NONE;
          p.rEmote = p.rHop ? PE_NOTE : PE_NONE;
          break;
        }
        case PDA_NUZZLE: {
          int16_t sway = (int16_t)(6 * PAL_SIN16[((t / 140) & 15)] / 100);
          p.lx = (int16_t)(-34 + sway);
          p.rx = (int16_t)(34 - sway);
          p.lEmote = p.rEmote = PE_HEART;
          break;
        }
        case PDA_SPARKLE:
        default: {
          p.lx = -64;
          p.rx = 64;
          p.lHop = p.rHop = true;
          p.lEmote = p.rEmote = PE_SPARKLE;
          p.sparkleBurst = true;
          p.sparkleT = (uint16_t)(t % 1200);
          break;
        }
      }
      return p;
    }

    if (el < PD_GIFT_END_MS) {
      p.phase = PD_PH_GIFT;
      uint32_t t = el - PD_ACT_END_MS;
      p.lx = -72;
      p.rx = 72;
      p.giftShown = true;
      p.giftOpened = t >= 3000;
      p.lHop = p.rHop = p.giftOpened && t < 5000;
      p.lEmote = p.rEmote = p.giftOpened ? PE_HEART : PE_EXCLAIM;
      if (p.giftOpened && t < 4400) {
        p.sparkleBurst = true;
        p.sparkleT = (uint16_t)(t - 3000);
      }
      return p;
    }

    // despedida (45..50 s)
    p.phase = PD_PH_BYE;
    uint32_t t = el - PD_GIFT_END_MS;
    if (t < 2200) {
      p.lx = -68;
      p.rx = 68;
      p.lHop = p.rHop = true;
      p.lEmote = p.rEmote = PE_HEART;
    } else {
      uint32_t u = t - 2200;
      int32_t x = 68 + (int32_t)(102 * u / 2800);
      p.lx = (int16_t)-x;
      p.rx = (int16_t)x;
      p.lWalk = p.rWalk = true;
    }
    return p;
  }
};
