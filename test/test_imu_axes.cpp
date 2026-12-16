// Los ejes del chip IMU de cada placa llevados a los de la pantalla (BOARD_IMU_SCREEN_X/Y, imu.cpp), que son los
// que leen los detectores de motion.h. Se compila en las dos builds (test/Makefile): cada una fija las posturas
// medidas en su placa.
#include "framework.h"
#include "../board.h"
#include "../motion.h"

// postura sostenida, en ejes del chip, pasada por el mapeo de la placa
static TiltEstimator holdChip(float cx, float cy, float cz) {
  TiltEstimator t;
  float x = BOARD_IMU_SCREEN_X(cx, cy), y = BOARD_IMU_SCREEN_Y(cx, cy);
  for (uint32_t ms = 0; ms <= 2000; ms += 17) t.feed(ms, x, y, cz);
  return t;
}

#ifdef BOARD_AMOLED_175C
// Medido en la 1.75C (2026-12-15, comando IMU, juego derecho): el lado derecho abajo unos 45 grados leia el chip
// (-0.05, +0.77, +0.71) g y el canto de arriba abajo (-0.76, +0.07, +0.64) g. Antes del mapeo lo segundo salia
// "inclinada a la derecha, resbala" y lo primero, a nivel.
TEST(imu_axes, la_175c_lee_la_inclinacion_lateral_en_el_eje_y_del_chip) {
  TiltEstimator right = holdChip(-0.05f, 0.77f, 0.71f);
  CHECK_EQ(right.side, TILT_RIGHT);
  CHECK_RANGE(right.deg, 40.0f, 55.0f);
  TiltEstimator left = holdChip(-0.05f, -0.77f, 0.71f);
  CHECK_EQ(left.side, TILT_LEFT);
  TiltEstimator forward = holdChip(-0.76f, 0.07f, 0.64f);  // cabeceo: no es inclinacion lateral
  CHECK_EQ(forward.side, TILT_LEVEL);
  CHECK_RANGE(forward.deg, -10.0f, 10.0f);
}
#else
// La 2.16 es la referencia: sus ejes son los de la pantalla, el mapeo no cambia nada.
TEST(imu_axes, la_216_usa_los_ejes_del_chip_tal_cual) {
  CHECK_EQ(BOARD_IMU_SCREEN_X(0.3f, -0.6f), 0.3f);
  CHECK_EQ(BOARD_IMU_SCREEN_Y(0.3f, -0.6f), -0.6f);
  CHECK_EQ(holdChip(-0.7f, 0.0f, 0.7f).side, TILT_RIGHT);  // X negativa = lado derecho abajo
}
#endif
