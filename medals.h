#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "box.h"     // crc16
#include "tuning.h"  // MEDAL_T (umbrales) y MEDAL_COINS (lo que paga cada tramo)

// Medallas del jugador (v3.4). Logica pura, sin hardware, probada en el PC (test/test_medals.cpp).
// Sustituyen a las medallas de cada bicho (v1.x - v3.3, MED_*): ahora son 21 medallas del jugador, cada una
// con tres tramos (Bronce, Plata, Oro) que pagan sus monedas una sola vez, fuera del tope diario.
//
// Cada medalla mide una cosa, de una de tres fuentes:
// - MSRC_PET: bichos que alguna vez llegaron a algo (Nv.10, vinculo 100, forma final...). Cada bicho lleva
//   sus bits "ya contado" (PetLife::counted: en PetRecord::medals con REC_V3 en la caja y en el hueco 1, y en
//   la clave "pmc" para el hueco 0): asi cuenta UNA vez aunque vaya y vuelva de la caja.
// - MSRC_EVENT: contadores que suben en el momento (evoluciones, despedidas, dias de 10000 pasos, salvajes
//   vencidos, capturas, viajes). Empiezan a 0 al actualizar.
// - MSRC_DERIVED: se leen del estado de siempre (Pokedex, shinies, mejor racha, pasos, estadios, recuerdos,
//   gimnasios expertos).
//
// "pm" (NVS) guarda en una sola entrada (version + CRC) el tramo pagado de cada medalla, los contadores y,
// para los registros de la caja de antes de la v3.4 (sin REC_V3), los bits con que se contaron al migrar.

// las 21 medallas. El ORDEN es del guardado ("pm" guarda por posicion): una nueva va al final
enum : uint8_t {
  MD_LV10 = 0, MD_LV25, MD_LV50, MD_BOND, MD_FINAL, MD_FIT, MD_FAV,  // de bichos (bit i de counted)
  MD_EVOLVE, MD_FAREWELL, MD_DEX, MD_SHINY, MD_STREAK, MD_WALKER, MD_MARATHON,
  MD_STAGES, MD_WILD, MD_CATCH, MD_TRIPS, MD_SOUV,
  MD_PLAYMATES,  // v3.22: escenas de juego y animos vistos en el patio (evento)
  MD_HARD,       // backlog #7: gimnasios expertos vencidos ("bdg2", derivada)
  MEDAL_COUNT
};
static_assert(sizeof(MEDAL_T) / sizeof(MEDAL_T[0]) == MEDAL_COUNT, "tuning.h: un umbral por medalla");

#define MEDAL_TIERS 3
enum : uint8_t { MTIER_NONE = 0, MTIER_BRONZE, MTIER_SILVER, MTIER_GOLD };
enum : uint8_t { MSRC_PET = 0, MSRC_EVENT, MSRC_DERIVED };

// bits de PetLife::counted: el bit i es la medalla i (MD_LV10..MD_FAV)
#define PMB_COUNT 7
#define PMB_ALL ((uint8_t)((1u << PMB_COUNT) - 1))
enum : uint8_t {
  PMB_LV10 = 1 << MD_LV10, PMB_LV25 = 1 << MD_LV25, PMB_LV50 = 1 << MD_LV50, PMB_BOND = 1 << MD_BOND,
  PMB_FINAL = 1 << MD_FINAL, PMB_FIT = 1 << MD_FIT, PMB_FAV = 1 << MD_FAV
};

struct MedalDef {
  uint8_t src;        // MSRC_*
  const uint32_t *t;  // umbrales de Bronce, Plata y Oro (tuning.h)
};

inline uint8_t medalSource(uint8_t i) {
  if (i < PMB_COUNT) return MSRC_PET;
  switch (i) {
    case MD_EVOLVE: case MD_FAREWELL: case MD_MARATHON: case MD_WILD: case MD_CATCH: case MD_TRIPS: case MD_PLAYMATES: return MSRC_EVENT;
    default: return MSRC_DERIVED;
  }
}

inline MedalDef medalDef(uint8_t i) {
  MedalDef d;
  d.src = medalSource(i);
  d.t = MEDAL_T[i < MEDAL_COUNT ? i : 0];
  return d;
}

// el tramo al que llega un valor (0 = ninguno, 3 = Oro)
inline uint8_t medalTier(const MedalDef &d, uint32_t v) {
  uint8_t t = 0;
  while (t < MEDAL_TIERS && v >= d.t[t]) t++;
  return t;
}
inline uint8_t medalTierOf(uint8_t i, uint32_t v) { return medalTier(medalDef(i), v); }

// el siguiente umbral (0 = ya tiene el Oro)
inline uint32_t medalNext(uint8_t i, uint32_t v) {
  MedalDef d = medalDef(i);
  uint8_t t = medalTier(d, v);
  return t < MEDAL_TIERS ? d.t[t] : 0;
}

// v3.15: la barra de la pagina de medallas con el tramo YA PAGADO. Los tramos pagados se conservan aunque tuning.h
// suba un umbral (Coleccionista 5/15/25 -> 5/20/45): una partida vieja puede tener pagado mas de lo que su valor
// alcanza hoy. Lo que se ensena es el camino hacia el primer tramo por encima de los dos (pagado y alcanzado):
// medalNextShown es ese umbral (0 = Oro ya pagado o alcanzado: barra llena) y medalBarFill el relleno de w px,
// desde el umbral del tramo alcanzado (<= v). Nunca divide por 0
inline uint8_t medalShownTier(uint8_t i, uint8_t paid, uint32_t v) {
  uint8_t r = medalTierOf(i, v);
  uint8_t t = paid > r ? paid : r;
  return t > MEDAL_TIERS ? MEDAL_TIERS : t;
}
inline uint32_t medalNextShown(uint8_t i, uint8_t paid, uint32_t v) {
  uint8_t t = medalShownTier(i, paid, v);
  return t < MEDAL_TIERS ? medalDef(i).t[t] : 0;
}
inline int medalBarFill(uint8_t i, uint8_t paid, uint32_t v, int w) {
  if (w <= 0) return 0;
  uint32_t next = medalNextShown(i, paid, v);
  if (!next || v >= next) return w;
  uint8_t r = medalTierOf(i, v);
  uint32_t from = r ? medalDef(i).t[r - 1] : 0;
  if (from > v) from = v;
  if (next <= from) return w;
  uint64_t f = (uint64_t)(v - from) * (uint32_t)w / (next - from);
  return f > (uint64_t)w ? w : (int)f;
}

// monedas del tramo t (1..3) y de pasar del tramo `from` al `to` (cada uno se paga entero)
inline uint16_t medalCoins(uint8_t tier) { return tier >= 1 && tier <= MEDAL_TIERS ? MEDAL_COINS[tier - 1] : 0; }
inline uint16_t medalPayout(uint8_t from, uint8_t to) {
  uint16_t c = 0;
  for (uint8_t t = from + 1; t <= to && t <= MEDAL_TIERS; t++) c += medalCoins(t);
  return c;
}

// a que medallas de bicho llega un individuo ahora (bits PMB_*). Los niveles, el vinculo y "en forma" (nivel,
// peso maximo y descuidos maximos) estan en tuning.h
inline uint8_t medalPetBits(uint16_t level, uint8_t bond, bool finalForm, uint8_t weight, uint8_t mistakes, bool favKnown) {
  uint8_t b = 0;
  if (level >= MEDAL_PET_LV[0]) b |= PMB_LV10;
  if (level >= MEDAL_PET_LV[1]) b |= PMB_LV25;
  if (level >= MEDAL_PET_LV[2]) b |= PMB_LV50;
  if (bond >= MEDAL_BOND) b |= PMB_BOND;
  if (finalForm) b |= PMB_FINAL;
  if (level >= MEDAL_FIT_LV && weight <= MEDAL_FIT_WEIGHT && mistakes <= MEDAL_FIT_MISTAKES) b |= PMB_FIT;
  if (favKnown) b |= PMB_FAV;
  return b;
}

// ---------- "pm": lo que se guarda ----------
// version del formato. Un "pm" con otra version (o danado) se recuenta SIN pagar (pmValid falla): subirla exige
// una migracion de verdad que lea el formato anterior, o los jugadores perderian sus contadores de evento
#define PM_VER 3  // backlog #7: 21 medallas (Campeon experto); un "pm" de la 2 se migra entero (pmFromV2),
                 // uno de la 1 se recuenta sin pagar
#define PM_LEGACY_MAX 8    // registros de antes de la v3.4 que se apuntan al migrar (la caja tiene 6)

struct __attribute__((packed)) PlayerMedals {
  uint8_t ver;                       // PM_VER
  uint8_t tier[MEDAL_COUNT];         // tramo ya pagado de cada medalla (0..3)
  uint16_t cnt[MEDAL_COUNT];         // contadores de las de bicho y de las de evento (las derivadas, 0)
  // el encuentro salvaje (su hora de salida, encSpawnAt) que ya conto su victoria / su captura: un corte de luz
  // antes de "enc" deja volver a pelearlo (o a lanzar la bola), y no cuenta otra vez
  uint32_t wildId, catchId;
  uint8_t legN;                      // registros de la caja de antes de la v3.4 contados al migrar...
  uint32_t legUid[PM_LEGACY_MAX];    // ...su uid...
  uint8_t legBits[PM_LEGACY_MAX];    // ...y con que bits se contaron (al despertarlos no vuelven a contar)
  uint16_t crc;                      // CRC-16 de todo lo anterior
};
static_assert(sizeof(PlayerMedals) <= 120, "pm cabe en una entrada pequena de la NVS");

inline uint16_t pmCrc(const PlayerMedals &m) { return crc16((const uint8_t *)&m, offsetof(PlayerMedals, crc)); }

inline void pmSeal(PlayerMedals &m) {
  m.ver = PM_VER;
  m.crc = pmCrc(m);
}

inline void pmClear(PlayerMedals &m) {
  memset(&m, 0, sizeof(m));
  pmSeal(m);
}

// se puede cargar: version conocida, CRC bueno y valores con sentido
inline bool pmValid(const PlayerMedals &m) {
  if (m.ver != PM_VER || m.crc != pmCrc(m) || m.legN > PM_LEGACY_MAX) return false;
  for (uint8_t i = 0; i < MEDAL_COUNT; i++)
    if (m.tier[i] > MEDAL_TIERS) return false;
  return true;
}

// El "pm" de la version 1 (hasta la v3.21: 19 medallas, 109 bytes). No se carga, pero sus tramos ya pagados se
// conservan al recontar (medalsMigrate): lo cobrado no se pierde ni se paga otra vez. Sus contadores no se copian
#define PM_V1_MEDALS 19
#define PM_V1_SIZE (1 + PM_V1_MEDALS + 2 * PM_V1_MEDALS + 8 + 1 + 4 * PM_LEGACY_MAX + PM_LEGACY_MAX + 2)
static_assert(PM_V1_SIZE == 109, "el pm de la v1 mide 109 bytes");
static_assert(MEDAL_COUNT > PM_V1_MEDALS, "las medallas de la v1 van delante");

// los tramos de un "pm" de la v1 (b, n bytes) en out; false si no es uno valido (tamano, version, CRC, valores)
inline bool pmV1Tiers(const uint8_t *b, size_t n, uint8_t out[PM_V1_MEDALS]) {
  if (!b || n != PM_V1_SIZE || b[0] != 1) return false;
  uint16_t crc;
  memcpy(&crc, b + PM_V1_SIZE - 2, sizeof(crc));
  if (crc != crc16(b, PM_V1_SIZE - 2)) return false;
  if (b[1 + PM_V1_MEDALS + 2 * PM_V1_MEDALS + 8] > PM_LEGACY_MAX) return false;  // legN
  for (uint8_t i = 0; i < PM_V1_MEDALS; i++)
    if (b[1 + i] > MEDAL_TIERS) return false;
  memcpy(out, b + 1, PM_V1_MEDALS);
  return true;
}

// El "pm" de la version 2 (v3.22 - v4.2: 20 medallas, 112 bytes). Se migra ENTERO (pmFromV2): tramos pagados,
// contadores, los ids del salvaje y los registros de la caja apuntados. La medalla nueva (Campeon experto)
// empieza sin tramo ni contador (es derivada: la lee de "bdg2"). El "pm" nuevo se escribe con el siguiente
// save(); un corte antes deja el de la 2, que se vuelve a migrar igual en el siguiente arranque
#define PM_V2_MEDALS 20
#define PM_V2_SIZE (1 + PM_V2_MEDALS + 2 * PM_V2_MEDALS + 8 + 1 + 4 * PM_LEGACY_MAX + PM_LEGACY_MAX + 2)
static_assert(PM_V2_SIZE == 112, "el pm de la v2 mide 112 bytes");
static_assert(MEDAL_COUNT > PM_V2_MEDALS, "las medallas de la v2 van delante");
static_assert(sizeof(PlayerMedals) != PM_V2_SIZE && sizeof(PlayerMedals) != PM_V1_SIZE,
              "el tamano dice de que version es un \"pm\"");

// un "pm" de la v2 (b, n bytes) en out (sellado con PM_VER); false si no es uno valido (tamano, version, CRC,
// valores) y entonces out no cambia
inline bool pmFromV2(const uint8_t *b, size_t n, PlayerMedals &out) {
  if (!b || n != PM_V2_SIZE || b[0] != 2) return false;
  uint16_t crc;
  memcpy(&crc, b + PM_V2_SIZE - 2, sizeof(crc));
  if (crc != crc16(b, PM_V2_SIZE - 2)) return false;
  size_t o = 1;
  const uint8_t *tier = b + o;
  o += PM_V2_MEDALS;
  const uint8_t *cnt = b + o;
  o += 2 * PM_V2_MEDALS;
  const uint8_t *ids = b + o;
  o += 8;
  uint8_t legN = b[o++];
  const uint8_t *legUid = b + o;
  o += 4 * PM_LEGACY_MAX;
  const uint8_t *legBits = b + o;
  if (legN > PM_LEGACY_MAX) return false;
  for (uint8_t i = 0; i < PM_V2_MEDALS; i++)
    if (tier[i] > MEDAL_TIERS) return false;
  PlayerMedals m;
  memset(&m, 0, sizeof(m));
  memcpy(m.tier, tier, PM_V2_MEDALS);
  memcpy(m.cnt, cnt, 2 * PM_V2_MEDALS);
  memcpy(&m.wildId, ids, 4);
  memcpy(&m.catchId, ids + 4, 4);
  m.legN = legN;
  memcpy(m.legUid, legUid, 4 * PM_LEGACY_MAX);
  memcpy(m.legBits, legBits, PM_LEGACY_MAX);
  pmSeal(m);
  out = m;
  return true;
}

// los bits con que se conto al migrar un registro de antes de la v3.4 (0 si no se apunto)
inline uint8_t pmLegacyBits(const PlayerMedals &m, uint32_t uid) {
  if (!uid) return 0;
  for (uint8_t i = 0; i < m.legN && i < PM_LEGACY_MAX; i++)
    if (m.legUid[i] == uid) return m.legBits[i] & PMB_ALL;
  return 0;
}

// apunta (o amplia) los bits de un registro de la caja al migrar; false = la lista esta llena
inline bool pmLegacyAdd(PlayerMedals &m, uint32_t uid, uint8_t bits) {
  if (!uid) return false;
  for (uint8_t i = 0; i < m.legN && i < PM_LEGACY_MAX; i++)
    if (m.legUid[i] == uid) {
      m.legBits[i] |= bits & PMB_ALL;
      return true;
    }
  if (m.legN >= PM_LEGACY_MAX) return false;
  m.legUid[m.legN] = uid;
  m.legBits[m.legN] = bits & PMB_ALL;
  m.legN++;
  return true;
}

// un contador +n (sin dar la vuelta)
inline void pmBump(PlayerMedals &m, uint8_t i, uint16_t n = 1) {
  if (i >= MEDAL_COUNT) return;
  uint32_t v = (uint32_t)m.cnt[i] + n;
  m.cnt[i] = v > 0xFFFF ? 0xFFFF : (uint16_t)v;
}

// un bicho llega a `reached`: lo que aun no tenia contado suma 1 a su medalla, una sola vez. Devuelve los
// bits nuevos (y los deja en counted)
inline uint8_t pmCountPet(PlayerMedals &m, uint8_t &counted, uint8_t reached) {
  uint8_t fresh = (uint8_t)(reached & PMB_ALL & ~counted);
  for (uint8_t i = 0; i < PMB_COUNT; i++)
    if (fresh & (1u << i)) pmBump(m, i);
  counted |= fresh;
  return fresh;
}

// ---------- los banners que esperan (la UI los ensena con la pantalla a la vista) ----------
struct MedalNews {
  uint8_t medal;   // MD_*
  uint8_t tier;    // el tramo mas alto alcanzado
  uint16_t coins;  // monedas que entraron (todas las de los tramos nuevos de esa medalla)
};

// una medalla que ya espera se funde (el tramo mas alto y la suma de monedas): con una por medalla nunca
// se llena (cap = MEDAL_COUNT)
inline void medalNewsPush(MedalNews *q, uint8_t &n, uint8_t cap, uint8_t medal, uint8_t tier, uint16_t coins) {
  for (uint8_t i = 0; i < n; i++)
    if (q[i].medal == medal) {
      if (tier > q[i].tier) q[i].tier = tier;
      uint32_t c = (uint32_t)q[i].coins + coins;
      q[i].coins = c > 0xFFFF ? 0xFFFF : (uint16_t)c;
      return;
    }
  if (n >= cap) return;
  q[n].medal = medal;
  q[n].tier = tier;
  q[n].coins = coins;
  n++;
}

// numero corto para la pagina de medallas: 999, 52k, 250k, 1M, 1.2M (en buf, de al menos 8)
inline void medalShortNum(char *buf, size_t n, uint32_t v) {
  if (v < 10000) snprintf(buf, n, "%lu", (unsigned long)v);
  else if (v < 1000000) snprintf(buf, n, "%luk", (unsigned long)(v / 1000));
  else if (v % 1000000 == 0 || v >= 10000000) snprintf(buf, n, "%luM", (unsigned long)(v / 1000000));
  else snprintf(buf, n, "%lu.%luM", (unsigned long)(v / 1000000), (unsigned long)((v / 100000) % 10));
}
