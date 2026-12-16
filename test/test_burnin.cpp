// Proteccion contra el quemado del AMOLED (burnin.h, v1.28).
#include "framework.h"
#include "../ui_frame.h"
#include "../burnin.h"
#include <cmath>
#include <set>

TEST(burnin, la_orbita_tiene_9_posiciones_pares_dentro_del_panel) {
  std::set<int> seen;
  for (uint32_t s = 0; s < ORBIT_POSITIONS; s++) {
    OrbitShift o = orbitShift(s);
    CHECK(o.dx % 2 == 0 && o.dy % 2 == 0);  // el CO5300 solo acepta ventanas en pixel par
    CHECK(o.dx >= -ORBIT_MAX_PX && o.dx <= ORBIT_MAX_PX);
    CHECK(o.dy >= -ORBIT_MAX_PX && o.dy <= ORBIT_MAX_PX);
    int ox = UI_ORIGIN + o.dx, oy = UI_ORIGIN + o.dy;
#if UI_ORIGIN > 0
    // 2.16: el lienzo movido sigue entero dentro del panel de 480
    CHECK(ox >= 0 && ox + UI_SIZE <= BOARD_LCD_WIDTH);
    CHECK(oy >= 0 && oy + UI_SIZE <= BOARD_LCD_HEIGHT);
#else
    // 1.75C (sin margen): asoma como mucho ORBIT_MAX_PX por un lado; round_display.h manda solo la parte del
    // panel, una ventana que sigue empezando en pixel par y con un ancho par
    CHECK(ox >= -ORBIT_MAX_PX && ox + UI_SIZE <= BOARD_LCD_WIDTH + ORBIT_MAX_PX);
    CHECK(oy >= -ORBIT_MAX_PX && oy + UI_SIZE <= BOARD_LCD_HEIGHT + ORBIT_MAX_PX);
    int vx0 = ox > 0 ? ox : 0, vx1 = ox + UI_SIZE < BOARD_LCD_WIDTH ? ox + UI_SIZE : BOARD_LCD_WIDTH;
    CHECK(vx0 % 2 == 0 && (vx1 - vx0) % 2 == 0);
#endif
    seen.insert(o.dx * 100 + o.dy);
  }
  CHECK_EQ((int)seen.size(), ORBIT_POSITIONS);
  CHECK_EQ(orbitShift(0).dx, (int8_t)0);  // empieza donde siempre
  CHECK_EQ(orbitShift(0).dy, (int8_t)0);
  CHECK_EQ(orbitShift(ORBIT_POSITIONS).dx, orbitShift(0).dx);  // y vuelve a empezar
}

TEST(burnin, cada_paso_de_la_orbita_es_pequeno) {
  for (uint32_t s = 1; s < 2 * ORBIT_POSITIONS; s++) {
    OrbitShift a = orbitShift(s - 1), b = orbitShift(s);
    int d = abs(a.dx - b.dx) + abs(a.dy - b.dy);
    CHECK(d >= 1 && d <= 2 * ORBIT_STEP_PX);  // se mueve siempre, nunca de un lado al otro
  }
  CHECK_EQ(orbitStepAt(ORBIT_STEP_MS - 1), 0u);
  CHECK_EQ(orbitStepAt(ORBIT_STEP_MS), 1u);
}

// las esquinas del bicho y de la hora caen siempre dentro del marco redondo
TEST(burnin, el_salvapantallas_no_se_sale_del_circulo) {
  auto inside = [](int px, int py) {
    double dx = px - SAVER_CX, dy = py - SAVER_CY;
    return std::sqrt(dx * dx + dy * dy) <= SAVER_INNER_R;
  };
  for (uint32_t t = 0; t < 2 * SAVER_PERIOD_Y_MS; t += 997) {
    int x, y;
    saverPos(t, &x, &y);
    for (int sx : { -1, 1 }) {
      CHECK(inside(x + sx * SAVER_CLOCK_HALF_W, y));                  // hora: arriba
      CHECK(inside(x + sx * SAVER_CLOCK_HALF_W, y + SAVER_CLOCK_H));  // y abajo
      CHECK(inside(x + sx * SAVER_PET_HALF_W, y - SAVER_PET_GAP - SAVER_PET_H));  // cabeza de un bicho solo
      // v4.1: la pareja, lado a lado, y los pasos debajo de la hora
      CHECK(inside(x + sx * SAVER_PAIR_HALF_W, y - SAVER_PET_GAP - SAVER_PET_H));  // cabezas
      CHECK(inside(x + sx * SAVER_PAIR_HALF_W, y - SAVER_PET_GAP));                // pies
      CHECK(inside(x + sx * SAVER_STEPS_HALF_W, y + SAVER_STEPS_Y + SAVER_STEPS_H));
      // v4.10: y el saldo de monedas, la linea mas baja del bloque (v4.12: moneda + numero, SAVER_COINS_HALF_W)
      CHECK(inside(x + sx * SAVER_COINS_HALF_W, y + SAVER_COINS_Y));
      CHECK(inside(x + sx * SAVER_COINS_HALF_W, y + SAVER_COINS_Y + SAVER_COINS_H));
    }
  }
}

// el par se coloca con los anchos reales: nunca se pisan ni se salen de +-SAVER_PAIR_HALF_W (que el test de arriba
// ya mete dentro del circulo), con cualquier mezcla de anchos, desde el mas estrecho hasta el Onix (96)
TEST(burnin, el_par_del_salvapantallas_no_se_pisa_ni_se_sale_con_cualquier_ancho) {
  const int ws[] = { 16, 32, 60, 72, 88, 96 };
  for (int wa : ws)
    for (int wb : ws)
      for (bool fa : { false, true })
        for (bool fb : { false, true }) {
          SaverBody a = { wa, fa }, b = { wb, fb };
          int sc = saverPairScale(a, b);
          CHECK(sc == 1 || sc == 2);
          int xa, xb;
          saverPairX(1000, a, b, sc, &xa, &xb);
          int wA = saverBodyW(a, sc), wB = saverBodyW(b, sc);
          CHECK(xa + wA / 2 + SAVER_PAIR_GAP <= xb - wB / 2 + 1);  // sin solaparse (1 px por el redondeo)
          CHECK(1000 - (xa - wA / 2) <= SAVER_PAIR_HALF_W);
          CHECK((xb + wB / 2) - 1000 <= SAVER_PAIR_HALF_W + 1);
        }
  // el peor caso, dos Onix: no cabe a x2 y baja a x1; dos estrechos siguen a x2
  CHECK_EQ(saverPairScale({ 96, false }, { 96, false }), 1);
  CHECK_EQ(saverPairScale({ 32, false }, { 32, false }), 2);
}

TEST(burnin, el_salvapantallas_va_despacio_y_recorre_la_pantalla) {
  int minX = 999, maxX = -999, minY = 999, maxY = -999;
  int px, py;
  saverPos(0, &px, &py);
  for (uint32_t t = 1000; t < SAVER_PERIOD_Y_MS; t += 1000) {  // un frame por segundo, como a oscuras
    int x, y;
    saverPos(t, &x, &y);
    CHECK(abs(x - px) <= 4 && abs(y - py) <= 4);  // sin saltos de un frame a otro
    px = x;
    py = y;
    if (x < minX) minX = x;
    if (x > maxX) maxX = x;
    if (y < minY) minY = y;
    if (y > maxY) maxY = y;
  }
  CHECK(maxX - minX > SAVER_RX && maxY - minY > SAVER_RY);  // y llega lejos en los dos ejes
}
