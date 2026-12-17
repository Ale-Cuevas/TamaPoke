#pragma once
// Gestos del tactil (logica pura, test/test_gesture.cpp). handleTouch (TamaPoke.ino) lee el chip cada 20 ms y pasa
// cada lectura a touchStep, que sigue el dedo; al levantarlo, gestClassify dice si fue tocar, deslizar o nada.
//
// - Levantar: getPoint() devuelve 0 tanto al soltar como cuando una lectura falla (bus, ACK del chip). Una sola
//   lectura vacia no levanta el dedo: hacen falta TOUCH_LIFT_READS seguidas. Si el dedo vuelve antes, sigue el mismo
//   gesto (cuenta como una perdida, drops).
// - Deslizar: por el eje principal (SWIPE_MIN_PX y SWIPE_AXIS_X10 / 10 veces el otro), no con un tope fijo del otro
//   eje: un deslizar largo con algo de arco seguia sin ser ni deslizar ni toque.
// - La duracion va hasta la ultima lectura con dedo, no hasta que se confirma la suelta.
#include <stdint.h>
#include <stdlib.h>
#include "tuning.h"

enum TouchEv : uint8_t { TEV_NONE, TEV_DOWN, TEV_MOVE, TEV_UP };

struct TouchTrack {
  bool down = false;           // hay un gesto en curso (el dedo se da por apoyado)
  int16_t x0 = 0, y0 = 0;      // donde se apoyo
  int16_t xl = 0, yl = 0;      // ultima lectura con dedo
  uint32_t t0 = 0, tl = 0;     // cuando (ms)
  uint8_t misses = 0;          // lecturas vacias seguidas desde la ultima con dedo
  uint16_t reads = 0;          // lecturas con dedo en este gesto (diagnostico: TOUCHLOG)
  uint16_t drops = 0;          // lecturas vacias sueltas que no lo levantaron
  uint16_t maxGap = 0;         // mayor hueco entre dos lecturas con dedo (ms): lo que tarda un frame
};

// una lectura del chip: pressed y, si lo hay, donde. Devuelve que paso con el gesto
inline TouchEv touchStep(TouchTrack &t, bool pressed, int x, int y, uint32_t now) {
  if (pressed) {
    if (!t.down) {
      t = TouchTrack{};
      t.down = true;
      t.x0 = t.xl = (int16_t)x;
      t.y0 = t.yl = (int16_t)y;
      t.t0 = t.tl = now;
      t.reads = 1;
      return TEV_DOWN;
    }
    if (t.misses) t.drops++;
    t.misses = 0;
    uint32_t gap = now - t.tl;
    if (gap > t.maxGap) t.maxGap = gap > 0xFFFF ? 0xFFFF : (uint16_t)gap;
    t.xl = (int16_t)x;
    t.yl = (int16_t)y;
    t.tl = now;
    if (t.reads < 0xFFFF) t.reads++;
    return TEV_MOVE;
  }
  if (!t.down) return TEV_NONE;
  if (++t.misses < TOUCH_LIFT_READS) return TEV_NONE;  // puede ser una lectura perdida: se espera a la siguiente
  t.down = false;
  return TEV_UP;
}

// olvida el gesto en curso (pantallas que leen el dedo a su manera, pantalla apagada)
inline void touchReset(TouchTrack &t) { t = TouchTrack{}; }

enum GestKind : uint8_t { GEST_NONE, GEST_TAP, GEST_SWIPE_H, GEST_SWIPE_V };

struct Gesture {
  GestKind kind;
  int8_t dir;  // deslizar: +1 a la derecha / abajo, -1 a la izquierda / arriba
};

// dx, dy: de donde se apoyo a la ultima lectura; dt: ms entre las dos
inline Gesture gestClassify(int dx, int dy, uint32_t dt) {
  int ax = abs(dx), ay = abs(dy);
  if (dt < (uint32_t)SWIPE_MAX_MS) {
    if (ax >= SWIPE_MIN_PX && 10 * ax >= SWIPE_AXIS_X10 * ay) return Gesture{ GEST_SWIPE_H, (int8_t)(dx > 0 ? 1 : -1) };
    if (ay >= SWIPE_MIN_PX && 10 * ay >= SWIPE_AXIS_X10 * ax) return Gesture{ GEST_SWIPE_V, (int8_t)(dy > 0 ? 1 : -1) };
  }
  if (dt < (uint32_t)TAP_MAX_MS && ax < TAP_SLOP_PX && ay < TAP_SLOP_PX) return Gesture{ GEST_TAP, 0 };
  return Gesture{ GEST_NONE, 0 };
}

// el gesto del seguimiento recien levantado
inline Gesture gestOf(const TouchTrack &t) { return gestClassify(t.xl - t.x0, t.yl - t.y0, t.tl - t.t0); }

// nombre corto para el registro por serie (TOUCHLOG)
inline const char *gestName(const Gesture &g) {
  switch (g.kind) {
    case GEST_TAP: return "tap";
    case GEST_SWIPE_H: return g.dir > 0 ? "swipe-right" : "swipe-left";
    case GEST_SWIPE_V: return g.dir > 0 ? "swipe-down" : "swipe-up";
    default: return "none";
  }
}
