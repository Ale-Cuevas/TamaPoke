#pragma once
// Soltar al bicho desde su ficha: la ultima pagina (renderCardRelease en TamaPoke.ino) tiene un boton rojo que hay
// que MANTENER RELEASE_HOLD_MS. Mientras el dedo sigue dentro, un relleno de otro color crece de izquierda a
// derecha; salirse del boton, moverse (un deslizar) o levantar el dedo lo deja a cero. Al llenarse se cierra la
// ficha y sale el dialogo "Soltar a X?" de siempre (el segundo paso: SI suelta). Era la pulsacion larga de 3 s sobre
// el bicho del patio, que se disparaba sin querer.
//
// Aqui solo la geometria del boton y el estado del dedo (logica pura, test/test_card_release.cpp); el dibujo y el
// dialogo estan en TamaPoke.ino (handleTouch, onTap, renderCardRelease).
#include <stdint.h>
#include <stdlib.h>
#include "yard_ui.h"
#include "tuning.h"

#define REL_BTN_W 280
#define REL_BTN_H 64
#define REL_BTN_X (Y_CX - REL_BTN_W / 2)
#define REL_BTN_Y 196
#define REL_BTN_R 32      // una pastilla (medio alto)
#define REL_HIT_PAD 10    // el toque cuenta un poco fuera de lo dibujado
#define REL_SLOP_PX 30    // moverse mas que esto desde donde se apoyo es un deslizar: no cuenta (como la vieja pulsacion larga)
#define REL_NOTE_Y (REL_BTN_Y + REL_BTN_H + 22)  // la nota en gris (huevo, despedida)

// el dedo sobre el boton (o cerca)
inline bool relBtnHit(int x, int y) {
  return yInRect(x, y, REL_BTN_X - REL_HIT_PAD, REL_BTN_Y - REL_HIT_PAD, REL_BTN_W + 2 * REL_HIT_PAD,
                 REL_BTN_H + 2 * REL_HIT_PAD);
}

struct ReleaseHold {
  bool active = false;  // el dedo sigue apoyado en el boton desde t0
  uint32_t t0 = 0;
  int16_t x0 = 0, y0 = 0;
};

// se apoya el dedo: empieza a llenarse si cae en el boton y se puede soltar (enabled). true si empezo
// hit = la zona del boton (v4.45: la usa tambien "Borrar" de un huevo, eggDelHit)
typedef bool (*HoldHit)(int, int);
inline bool relHoldDown(ReleaseHold &h, int x, int y, uint32_t now, bool enabled, HoldHit hit = relBtnHit) {
  h = ReleaseHold{};
  if (!enabled || !hit(x, y)) return false;
  h.active = true;
  h.t0 = now;
  h.x0 = (int16_t)x;
  h.y0 = (int16_t)y;
  return true;
}

// el dedo sigue abajo, en (x, y): fuera del boton o movido (un deslizar) se deja a cero y ya no vuelve en este
// gesto. true una sola vez: el relleno se completo (y se deja a cero)
inline bool relHoldMove(ReleaseHold &h, int x, int y, uint32_t now, HoldHit hit = relBtnHit) {
  if (!h.active) return false;
  if (!hit(x, y) || abs(x - h.x0) > REL_SLOP_PX || abs(y - h.y0) > REL_SLOP_PX) {
    h = ReleaseHold{};
    return false;
  }
  if (now - h.t0 >= RELEASE_HOLD_MS) {
    h = ReleaseHold{};
    return true;
  }
  return false;
}

// levanta el dedo: a cero
inline void relHoldUp(ReleaseHold &h) { h = ReleaseHold{}; }

// cuanto del boton esta lleno ahora (0..1)
inline float relHoldFrac(const ReleaseHold &h, uint32_t now) {
  if (!h.active) return 0.0f;
  uint32_t t = now - h.t0;
  return t >= RELEASE_HOLD_MS ? 1.0f : (float)t / (float)RELEASE_HOLD_MS;
}

// el ancho del relleno para esa fraccion (px, 0..REL_BTN_W)
inline int relHoldFillW(float f) {
  if (f <= 0) return 0;
  if (f >= 1) return REL_BTN_W;
  return (int)(f * REL_BTN_W);
}
