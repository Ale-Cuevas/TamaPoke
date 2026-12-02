#pragma once
// Usar los muebles a mano: tocar el juguete o el gimnasio en el patio, elegir al bicho y lo usa. Logica pura
// (test/test_furn_use.cpp); los numeros viven en tuning.h (TOY_TAP_*, GYM_SESSION_*).
//
// - Juguete: +TOY_TAP_JOY[nivel] de alegria y luego TOY_TAP_WAIT_MIN de espera por bicho (solo RAM, en Pet).
// - Gimnasio: una sesion de GYM_SESSION_HOURS h de tiempo real (RTC, como satedUntil). Cada GYM_SESSION_EVERY_MIN,
//   +1 a CADA entrenamiento (ATK, DEF, SPD) que siga bajo GYM_CAP[nivel] (los que ya llegan se saltan) por
//   GYM_SESSION_ENE de energia por hora, repartida exacta entre los toques de la hora (eneAcc guarda el resto; un
//   cobro por toque, no por entrenamiento). Acaba al cumplirse, cuando nada queda bajo el
//   techo o la energia no paga el siguiente toque; se corta si se duerme, si empieza un final o si el hueco cambia
//   de bicho. Lo ganado sale en un resumen la siguiente vez que se ve el patio.
// - "gyms" en la NVS: las dos sesiones (una por hueco de casa) con version y CRC. Sin la clave, de otra version o
//   danada: ninguna sesion (nada que migrar: no toca "upg", "hm1" ni PetRecord).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "box.h"      // crc16
#include "upgrade.h"  // gymPick, UPG_TIERS
#include "drink.h"    // v3.33: la Bebida energetica rebaja (o anula) el cobro de ENE de cada toque
#include "tuning.h"

static_assert(60 % GYM_SESSION_EVERY_MIN == 0, "tuning.h: GYM_SESSION_EVERY_MIN divide a 60");
#define GYMS_TICKS_H (60 / GYM_SESSION_EVERY_MIN)  // toques por hora
#define GYMS_HOUR_N (sizeof(GYM_SESSION_HOURS) / sizeof(GYM_SESSION_HOURS[0]))

// por que no (o FU_OK): lo comun a los dos muebles y lo de cada uno
enum : uint8_t {
  FU_OK = 0,
  FU_NONE,      // ese mueble no se tiene
  FU_NOPET,     // un huevo o el hueco vacio
  FU_ASLEEP,    // dormido
  FU_BUSY,      // una despedida, el Revivir o una evolucion
  FU_TRAINING,  // ya esta en una sesion de gimnasio
  FU_WAIT,      // juguete: jugo hace menos de TOY_TAP_WAIT_MIN
  FU_CAP,       // gimnasio: ATK, DEF y SPD ya llegan al techo de este nivel
  FU_TIRED,     // gimnasio: menos de GYM_SESSION_ENE de energia
  FU_NOCLOCK,   // gimnasio: sin hora no hay sesion
  FU_BAD,       // horas que no estan en GYM_SESSION_HOURS
  FU_LATE       // gimnasio: quedan menos de GYM_SESSION_EVERY_MIN hasta BED_HOUR (o es de noche)
};

// ---------- juguete ----------
inline uint8_t toyTapJoy(uint8_t tier) { return tier <= UPG_TIERS ? TOY_TAP_JOY[tier] : 0; }
// jugo (lastMs, have) hace menos de TOY_TAP_WAIT_MIN (millis, sin miedo a la vuelta del contador)
inline bool toyTapWaiting(bool have, uint32_t lastMs, uint32_t nowMs) {
  return have && nowMs - lastMs < (uint32_t)TOY_TAP_WAIT_MIN * 60000UL;
}

// ---------- la sesion de gimnasio ----------
enum : uint8_t { GS_NONE = 0, GS_RUN, GS_DONE };  // GS_DONE: acabada, con el resumen sin ver
enum : uint8_t { GSE_NONE = 0, GSE_TIME, GSE_CAP, GSE_TIRED, GSE_STOP, GSE_CANCEL };  // por que acabo

#define GYMS_VER 1
#define GYMS_SLOTS 2  // = HOME_SLOTS (pet.h lo comprueba)
struct __attribute__((packed)) GymSess {
  uint32_t uid;       // el bicho de la sesion (0 = ninguna)
  uint32_t endEpoch;  // cuando acaba (RTC)
  uint32_t lastTick;  // el ultimo toque contado (empieza en la hora de inicio)
  uint8_t state;      // GS_*
  uint8_t hours;      // 1..3 (lo elegido)
  uint8_t gained[3];  // puntos de ATK, DEF y SPD de esta sesion
  uint8_t eneAcc;     // el resto de la energia por repartir (0..GYMS_TICKS_H-1)
  uint8_t why;        // GSE_*: por que acabo
};
struct __attribute__((packed)) GymsSave {
  uint8_t ver;  // GYMS_VER
  GymSess s[GYMS_SLOTS];
  uint16_t crc;  // CRC-16 de todo lo anterior
};
static_assert(sizeof(GymSess) == 19 && sizeof(GymsSave) == 41, "\"gyms\": 41 bytes");

inline uint16_t gymsCrc(const GymsSave &g) { return crc16((const uint8_t *)&g, offsetof(GymsSave, crc)); }
inline void gymsSeal(GymsSave &g) {
  g.ver = GYMS_VER;
  g.crc = gymsCrc(g);
}
// se puede cargar: version conocida, CRC bueno y estados con sentido
inline bool gymsValid(const GymsSave &g) {
  if (g.ver != GYMS_VER || g.crc != gymsCrc(g)) return false;
  for (uint8_t i = 0; i < GYMS_SLOTS; i++)
    if (g.s[i].state > GS_DONE) return false;
  return true;
}

inline bool gymsHoursOk(uint8_t h) {
  for (uint8_t i = 0; i < GYMS_HOUR_N; i++)
    if (GYM_SESSION_HOURS[i] == h) return true;
  return false;
}
inline uint8_t gymsTotal(const GymSess &g) { return (uint8_t)(g.gained[0] + g.gained[1] + g.gained[2]); }
inline bool gymsRunning(const GymSess &g, uint32_t uid) { return uid && g.state == GS_RUN && g.uid == uid; }

// se puede empezar con el gimnasio de nivel tier: primero lo que no se arregla esperando (el techo), luego la
// energia
inline uint8_t gymsCheck(uint8_t tier, uint8_t atk, uint8_t def, uint8_t spe, uint8_t ene) {
  if (!tier || tier > UPG_TIERS) return FU_NONE;
  if (gymPick(atk, def, spe, GYM_CAP[tier]) < 0) return FU_CAP;
  if (ene < GYM_SESSION_ENE) return FU_TIRED;
  return FU_OK;
}

inline void gymsBegin(GymSess &g, uint32_t uid, uint32_t now, uint8_t hours) {
  memset(&g, 0, sizeof(g));
  g.uid = uid;
  g.state = GS_RUN;
  g.hours = hours;
  g.lastTick = now;
  g.endEpoch = now + (uint32_t)hours * 3600u;
}
// acaba: con algo ganado queda el resumen por ver (GS_DONE); sin nada, ni eso
inline void gymsEnd(GymSess &g, uint8_t why) {
  if (g.state != GS_RUN) return;
  g.why = why;
  g.state = gymsTotal(g) ? GS_DONE : GS_NONE;
}

// la energia del siguiente toque (sin gastarla)
inline uint8_t gymsNextCost(const GymSess &g) { return (uint8_t)((g.eneAcc + GYM_SESSION_ENE) / GYMS_TICKS_H); }
inline bool gymsCanPayCost(uint8_t c, uint8_t ene) { return ene >= c && ene - c >= GYM_SESSION_ENE_FLOOR; }
inline bool gymsCanPay(const GymSess &g, uint8_t ene) { return gymsCanPayCost(gymsNextCost(g), ene); }
// v3.33: lo que cobra de verdad el toque de la hora t con la Bebida energetica dk (nullptr o start 0 = sin bebida).
// pay = false solo lo mira (el resto de la bebida no cambia)
inline uint8_t gymsTickCost(const GymSess &g, const DrinkRef *dk, uint32_t t, bool pay) {
  uint8_t c = gymsNextCost(g);
  if (!dk || !dk->start || !dk->acc) return c;
  uint8_t ph = drinkPhase(dk->start, t);
  return pay ? drinkCut(ph, *dk->acc, c) : drinkPeek(ph, *dk->acc, c);
}

// la sesion hasta now: los toques que tocaban (con tr = ATK, DEF, SPD y la energia del bicho). Devuelve los
// puntos de esta llamada (cada entrenamiento ganado cuenta, hasta 3 por toque). Acaba al cumplirse, sin nada bajo el techo cap o sin energia para el siguiente toque
// v3.33: dk = la Bebida energetica del bicho: el cobro de cada toque pasa por ella a la hora de ese toque (en la
// 1.a hora no cobra; en las 2 siguientes, un tercio con su resto). eneAcc sigue repartiendo el coste sin bebida
inline uint8_t gymsAdvance(GymSess &g, uint32_t now, uint8_t cap, uint8_t *tr[3], uint8_t &ene,
                           const DrinkRef *dk = nullptr) {
  if (g.state != GS_RUN) return 0;
  const uint32_t step = (uint32_t)GYM_SESSION_EVERY_MIN * 60u;
  uint32_t lim = now < g.endEpoch ? now : g.endEpoch;
  uint8_t pts = 0;
  while (g.state == GS_RUN && g.lastTick + step <= lim) {
    if (gymPick(*tr[0], *tr[1], *tr[2], cap) < 0) {  // nada bajo el techo
      gymsEnd(g, GSE_CAP);
      break;
    }
    uint32_t t = g.lastTick + step;
    if (!gymsCanPayCost(gymsTickCost(g, dk, t, false), ene)) {
      gymsEnd(g, GSE_TIRED);
      break;
    }
    ene = (uint8_t)(ene - gymsTickCost(g, dk, t, true));
    uint16_t a = (uint16_t)(g.eneAcc + GYM_SESSION_ENE);
    g.eneAcc = (uint8_t)(a % GYMS_TICKS_H);
    for (uint8_t i = 0; i < 3; i++) {
      if (*tr[i] >= cap) continue;  // ya llega al techo: se salta, los otros suben
      if (*tr[i] < 100) (*tr[i])++;
      if (g.gained[i] < 255) g.gained[i]++;
      pts++;
    }
    g.lastTick += step;
  }
  if (g.state != GS_RUN) return pts;
  if (now >= g.endEpoch) gymsEnd(g, GSE_TIME);
  else if (gymPick(*tr[0], *tr[1], *tr[2], cap) < 0) gymsEnd(g, GSE_CAP);  // ya no hay nada que subir: fuera ya
  else if (!gymsCanPayCost(gymsTickCost(g, dk, g.lastTick + step, false), ene)) gymsEnd(g, GSE_TIRED);
  return pts;
}

// minutos que quedan hasta la hora de dormirse solo (BED_HOUR) a la hora local de epoch; 0 sin reloj, desde BED_HOUR
// o antes de WAKE_HOUR (de noche)
inline uint16_t gymsMinToBed(uint32_t epoch) {
  if (!epoch) return 0;
  uint32_t sec = epoch % 86400u;
  if (sec >= (uint32_t)BED_HOUR * 3600u || sec < (uint32_t)WAKE_HOUR * 3600u) return 0;
  return (uint16_t)(((uint32_t)BED_HOUR * 3600u - sec) / 60u);
}
// una sesion de h horas cabe antes de dormirse: la de 1 h siempre (si queda al menos un toque, gymsCheck aparte)
inline bool gymsHourFits(uint8_t h, uint16_t minToBed) { return h <= 1 || (uint32_t)h * 60u <= minToBed; }
inline bool gymsTooLate(uint16_t minToBed) { return minToBed < GYM_SESSION_EVERY_MIN; }

// el reloj se ha puesto hacia atras (de oldNow a now; o now ya es anterior al ultimo toque): la sesion sigue desde
// now con el tiempo que le quedaba (sin esto se quedaria parada hasta volver a lastTick)
inline void gymsRebase(GymSess &g, uint32_t oldNow, uint32_t now) {
  if (g.state != GS_RUN || !now) return;
  bool back = (oldNow && now < oldNow) || now < g.lastTick;
  if (!back) return;
  uint32_t ref = oldNow > g.lastTick ? oldNow : g.lastTick;
  uint32_t rem = g.endEpoch > ref ? g.endEpoch - ref : 0;
  g.lastTick = now;
  g.endEpoch = now + rem;
}

// minutos que faltan (redondeando hacia arriba), 0 si no corre
inline uint16_t gymsMinLeft(const GymSess &g, uint32_t now) {
  if (g.state != GS_RUN || now >= g.endEpoch) return 0;
  return (uint16_t)((g.endEpoch - now + 59) / 60);
}
