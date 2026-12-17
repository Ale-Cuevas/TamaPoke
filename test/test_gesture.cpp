// Gestos del tactil (gesture.h): seguir el dedo lectura a lectura sin cortar el gesto por una lectura perdida, y
// decidir al levantarlo si fue tocar, deslizar (y hacia donde) o nada. Los umbrales salen de tuning.h.
#include "framework.h"
#include "../gesture.h"

namespace {
const uint32_t POLL = 20;  // handleTouch lee el chip cada 20 ms

// un gesto entero: el dedo va en linea recta de (x0, y0) a (x1, y1) en n lecturas cada `every` ms y se levanta.
// Devuelve lo que se decidio al levantar (GEST_NONE si no llego a levantarse)
Gesture runStroke(TouchTrack &t, int x0, int y0, int x1, int y1, int n, uint32_t every = POLL, uint32_t start = 1000) {
  uint32_t now = start;
  for (int i = 0; i < n; i++) {
    int x = x0 + (x1 - x0) * i / (n > 1 ? n - 1 : 1), y = y0 + (y1 - y0) * i / (n > 1 ? n - 1 : 1);
    touchStep(t, true, x, y, now);
    now += every;
  }
  for (int i = 0; i < TOUCH_LIFT_READS; i++) {
    if (touchStep(t, false, 0, 0, now) == TEV_UP) return gestOf(t);
    now += POLL;
  }
  return Gesture{ GEST_NONE, 0 };
}
}  // namespace

TEST(gesture, apoyar_mover_y_levantar) {
  TouchTrack t;
  CHECK(touchStep(t, false, 0, 0, 0) == TEV_NONE);  // sin dedo y sin gesto: nada
  CHECK(touchStep(t, true, 100, 200, 1000) == TEV_DOWN);
  CHECK(t.down);
  CHECK(touchStep(t, true, 120, 205, 1020) == TEV_MOVE);
  CHECK_EQ(t.x0, 100);
  CHECK_EQ(t.xl, 120);
  CHECK_EQ(t.yl, 205);
  CHECK_EQ(t.tl, 1020u);
  TouchEv last = TEV_NONE;
  for (int i = 0; i < TOUCH_LIFT_READS; i++) last = touchStep(t, false, 0, 0, 1040 + i * POLL);
  CHECK(last == TEV_UP);
  CHECK(!t.down);
  CHECK_EQ(t.reads, 2);
  CHECK_EQ(t.drops, 0);
}

// lo que pasaba en la placa: una lectura vacia en mitad de un deslizar lo cortaba (lo que llevaba no llegaba a
// deslizar y el resto empezaba un gesto nuevo). Ahora sigue siendo el mismo gesto
TEST(gesture, una_lectura_perdida_no_corta_el_gesto) {
  CHECK(TOUCH_LIFT_READS >= 2);
  TouchTrack t;
  touchStep(t, true, 100, 233, 0);
  touchStep(t, true, 130, 233, 20);
  CHECK(touchStep(t, false, 0, 0, 40) == TEV_NONE);  // perdida
  CHECK(t.down);
  CHECK(touchStep(t, true, 190, 233, 60) == TEV_MOVE);  // vuelve: el mismo gesto, desde el mismo inicio
  CHECK_EQ(t.x0, 100);
  CHECK_EQ(t.drops, 1);
  touchStep(t, true, 230, 233, 80);
  TouchEv last = TEV_NONE;
  for (int i = 0; i < TOUCH_LIFT_READS; i++) last = touchStep(t, false, 0, 0, 100 + i * POLL);
  CHECK(last == TEV_UP);
  Gesture g = gestOf(t);
  CHECK(g.kind == GEST_SWIPE_H);
  CHECK_EQ(g.dir, 1);
  CHECK_EQ(t.tl - t.t0, 80u);  // la duracion acaba en la ultima lectura con dedo, no en la suelta confirmada
}

TEST(gesture, el_hueco_mayor_entre_lecturas_se_apunta) {
  TouchTrack t;
  touchStep(t, true, 0, 0, 0);
  touchStep(t, true, 0, 0, 20);
  touchStep(t, true, 0, 0, 95);  // un frame entero sin leer
  touchStep(t, true, 0, 0, 115);
  CHECK_EQ(t.maxGap, 75);
  CHECK_EQ(t.reads, 4);
}

TEST(gesture, reset_olvida_el_gesto) {
  TouchTrack t;
  touchStep(t, true, 50, 50, 0);
  touchReset(t);
  CHECK(!t.down);
  CHECK(touchStep(t, true, 300, 300, 40) == TEV_DOWN);  // el dedo que sigue ahi empieza otro gesto
  CHECK_EQ(t.x0, 300);
}

TEST(gesture, tocar) {
  TouchTrack t;
  Gesture g = runStroke(t, 233, 233, 233 + TAP_SLOP_PX - 1, 233 - (TAP_SLOP_PX - 1), 5);
  CHECK(g.kind == GEST_TAP);
  CHECK(gestClassify(TAP_SLOP_PX, 0, 100).kind == GEST_NONE);  // ni toque ni deslizar: el hueco de en medio
  CHECK(gestClassify(0, 0, TAP_MAX_MS - 1).kind == GEST_TAP);
  CHECK(gestClassify(0, 0, TAP_MAX_MS).kind == GEST_NONE);    // apoyado demasiado rato
}

TEST(gesture, deslizar_en_las_cuatro_direcciones) {
  Gesture g = gestClassify(SWIPE_MIN_PX, 0, 200);
  CHECK(g.kind == GEST_SWIPE_H && g.dir == 1);
  g = gestClassify(-SWIPE_MIN_PX, 0, 200);
  CHECK(g.kind == GEST_SWIPE_H && g.dir == -1);
  g = gestClassify(0, SWIPE_MIN_PX, 200);
  CHECK(g.kind == GEST_SWIPE_V && g.dir == 1);
  g = gestClassify(0, -SWIPE_MIN_PX, 200);
  CHECK(g.kind == GEST_SWIPE_V && g.dir == -1);
  CHECK(gestClassify(SWIPE_MIN_PX - 1, 0, 200).kind == GEST_NONE);  // corto: ni toque ni deslizar
  CHECK(gestClassify(SWIPE_MIN_PX, 0, SWIPE_MAX_MS).kind == GEST_NONE);  // demasiado lento
}

// el pulgar hace arco: un deslizar largo con bastante del otro eje sigue contando por su eje principal (la regla de
// antes, |dy| < 70, lo dejaba en nada)
TEST(gesture, un_deslizar_con_arco_cuenta_por_su_eje) {
  Gesture g = gestClassify(-200, 80, 250);
  CHECK(g.kind == GEST_SWIPE_H && g.dir == -1);
  g = gestClassify(90, -220, 250);
  CHECK(g.kind == GEST_SWIPE_V && g.dir == -1);
  // en diagonal no se adivina: nada
  CHECK(gestClassify(150, 150, 250).kind == GEST_NONE);
  CHECK(gestClassify(-150, 140, 250).kind == GEST_NONE);
  // el margen exacto: el principal SWIPE_AXIS_X10 / 10 veces el otro
  int other = 100, main = other * SWIPE_AXIS_X10 / 10;
  CHECK(gestClassify(main, other, 250).kind == GEST_SWIPE_H);
  CHECK(gestClassify(main - 1, other, 250).kind == GEST_NONE);
}

// diseño: deslizares de verdad medidos en la placa con TOUCHLOG (v4.25) siguen siendolo, y los toques que resbalan
// (60-83 px por su eje) no. Valores fijos a proposito: son lo que hace un dedo, no lo que diga tuning.h
TEST(gesture, medido_en_la_placa) {
  const int swipes[][3] = { { 109, -37, 119 }, { 133, 10, 100 }, { 13, 134, 200 }, { -166, 29, 140 },
                            { -183, 22, 160 }, { -265, 60, 200 }, { 303, -67, 119 }, { -58, 258, 201 } };
  for (auto &d : swipes) CHECK(gestClassify(d[0], d[1], d[2]).kind != GEST_NONE && gestClassify(d[0], d[1], d[2]).kind != GEST_TAP);
  const int slips[][3] = { { -83, 8, 140 }, { -11, 60, 139 }, { 7, 82, 100 } };
  for (auto &d : slips) CHECK(gestClassify(d[0], d[1], d[2]).kind == GEST_NONE);
  CHECK(gestClassify(-37, 7, 140).kind == GEST_TAP);  // un toque que resbalo poco sigue siendo toque
}

TEST(gesture, nombres_para_el_registro) {
  CHECK(strcmp(gestName(Gesture{ GEST_TAP, 0 }), "tap") == 0);
  CHECK(strcmp(gestName(Gesture{ GEST_SWIPE_H, -1 }), "swipe-left") == 0);
  CHECK(strcmp(gestName(Gesture{ GEST_SWIPE_V, 1 }), "swipe-down") == 0);
  CHECK(strcmp(gestName(Gesture{ GEST_NONE, 0 }), "none") == 0);
}
