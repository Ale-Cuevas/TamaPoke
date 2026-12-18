// Kit de interfaz del patio (yard_ui.h, v2.0 fase Y0): todo lo tocable mide al
// menos 48 px y lo dibujado cae dentro del circulo util.
#include "framework.h"
#include "../yard_ui.h"

TEST(yard_ui, la_paleta_en_rgb565) {
  CHECK_EQ(yRgb(0xFFFFFF), (uint16_t)0xFFFF);
  CHECK_EQ(yRgb(0x000000), (uint16_t)0x0000);
  CHECK_EQ(yRgb(0xFF0000), (uint16_t)0xF800);
  CHECK_EQ(yRgb(0x00FF00), (uint16_t)0x07E0);
  CHECK_EQ(yRgb(0x0000FF), (uint16_t)0x001F);
}

TEST(yard_ui, las_zonas_de_toque_miden_al_menos_48) {
  CHECK(2 * Y_BACK_HIT_R >= Y_HIT_MIN);
  CHECK(2 * Y_DOCK_HIT_R >= Y_HIT_MIN);
  CHECK(Y_CHEV_HIT_W >= Y_HIT_MIN && Y_CHEV_HIT_H >= Y_HIT_MIN);
  CHECK(yPillW(0) >= Y_HIT_MIN);
  // la pastilla, de 28 dibujada, se toca 10 px por encima y por debajo
  CHECK(yPillHit(100, 90, 100, 100, 64));
  CHECK(yPillHit(100, 137, 100, 100, 64));
  CHECK(!yPillHit(100, 89, 100, 100, 64));
  CHECK(!yPillHit(100, 138, 100, 100, 64));
}

TEST(yard_ui, lo_tocable_cae_dentro_del_circulo) {
  CHECK(yInsideSafe(Y_BACK_X, Y_BACK_Y, Y_BACK_HIT_R));
  for (int i = 0; i < Y_DOCK_N; i++) {
    CHECK(yInsideSafe(yDockX(i), yDockY(i), Y_DOCK_HIT_R));
  }
  CHECK(yInsideSafe(Y_CHEV_LX, Y_CY, Y_CHEV_HALF));
  CHECK(yInsideSafe(Y_CHEV_RX, Y_CY, Y_CHEV_HALF));
}

TEST(yard_ui, el_dock_y_el_volver_no_se_pisan) {
  // los circulos de toque vecinos del dock no se solapan, con 16 px muertos entre ellos
  for (int i = 0; i + 1 < Y_DOCK_N; i++) {
    int dx = yDockX(i + 1) - yDockX(i), dy = yDockY(i + 1) - yDockY(i);
    CHECK(dx * dx + dy * dy >= (2 * Y_DOCK_HIT_R + 16) * (2 * Y_DOCK_HIT_R + 16));
  }
  for (int i = 0; i < Y_DOCK_N; i++) CHECK_EQ(yDockHit(yDockX(i), yDockY(i)), i);
  CHECK_EQ(yDockHit(Y_CX, 233), -1);
  // el dock sigue un arco de 4 botones: los dos interiores son los mas bajos y simetricos, los exteriores mas arriba
  CHECK(yDockY(1) > yDockY(0) && yDockY(1) == yDockY(2) && yDockY(0) == yDockY(3));
  CHECK_EQ(yDockX(0) + yDockX(3), 2 * Y_CX);
  CHECK_EQ(yDockX(1) + yDockX(2), 2 * Y_CX);
  // ... sobre la circunferencia de radio Y_DOCK_ARC_R (1 px de redondeo)
  for (int i = 0; i < Y_DOCK_N; i++) {
    int dx = yDockX(i) - Y_CX, dy = yDockY(i) - Y_CY;
    int d2 = dx * dx + dy * dy, r2 = Y_DOCK_ARC_R * Y_DOCK_ARC_R;
    CHECK(d2 >= r2 - 2 * Y_DOCK_ARC_R && d2 <= r2 + 2 * Y_DOCK_ARC_R);
    CHECK(yDockY(i) + Y_DOCK_R <= 444);
  }
  // la etiqueta (tamano 2, hasta 84 px) cae dentro del circulo util y no pisa a la del vecino
  for (int i = 0; i < Y_DOCK_N; i++) {
    CHECK(yInsideSafe(yDockLabelX(i) - 42, yDockLabelY(i), 0));
    CHECK(yInsideSafe(yDockLabelX(i) + 42, yDockLabelY(i) + Y_DOCK_LABEL_H, 0));
    CHECK(yDockLabelY(i) + Y_DOCK_LABEL_H + 2 <= yDockY(i) - Y_DOCK_R);
  }
  // Mochila (1, 84 px) y Tienda (2, 72 px) en los dos botones interiores: bien separadas entre si y de los lados
  CHECK(yDockLabelX(2) - yDockLabelX(1) >= 42 + 36 + 16);
  CHECK(yDockLabelY(1) - yDockLabelY(0) >= Y_DOCK_LABEL_H + 2);
  CHECK(yDockLabelX(1) - 42 >= yDockX(0) + Y_DOCK_R + 8);
  CHECK(yDockLabelX(2) + 36 <= yDockX(3) - Y_DOCK_R - 8);
  CHECK(yBackHit(Y_BACK_X, Y_BACK_Y));
  CHECK(!yBackHit(Y_BACK_X, Y_BACK_Y - Y_BACK_HIT_R - 1));
}

TEST(yard_ui, las_flechas) {
  CHECK_EQ(yChevronHit(Y_CHEV_LX, Y_CY), -1);
  CHECK_EQ(yChevronHit(Y_CHEV_RX, Y_CY), 1);
  CHECK_EQ(yChevronHit(Y_CX, Y_CY), 0);
  CHECK_EQ(yChevronHit(Y_CHEV_LX, Y_CY - Y_CHEV_HIT_H / 2 - 1), 0);
}
