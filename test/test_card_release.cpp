// Soltar desde la ultima pagina de la ficha (card_release.h): el boton que hay que mantener RELEASE_HOLD_MS. Cuanto
// se llena, que salirse, moverse (un deslizar) o levantar el dedo lo deja a cero, que solo se completa una vez y que
// en gris (huevo, despedida) no empieza.
#include "framework.h"
#include "../card_release.h"

namespace {
const int BX = Y_CX, BY = REL_BTN_Y + REL_BTN_H / 2;  // el centro del boton
}

TEST(card_release, el_boton_se_toca_dentro_y_un_poco_fuera) {
  CHECK(relBtnHit(BX, BY));
  CHECK(relBtnHit(REL_BTN_X - REL_HIT_PAD, REL_BTN_Y - REL_HIT_PAD));
  CHECK(!relBtnHit(REL_BTN_X - REL_HIT_PAD - 1, BY));
  CHECK(!relBtnHit(BX, REL_BTN_Y + REL_BTN_H + REL_HIT_PAD));
  CHECK(!relBtnHit(BX, Y_BACK_Y));  // el boton de volver queda aparte
  CHECK(yInsideSafe(REL_BTN_X, REL_BTN_Y, 0));  // dentro del disco util
  CHECK(yInsideSafe(REL_BTN_X + REL_BTN_W, REL_BTN_Y + REL_BTN_H, 0));
}

TEST(card_release, se_llena_mientras_se_mantiene) {
  ReleaseHold h;
  CHECK(relHoldDown(h, BX, BY, 1000, true));
  CHECK(h.active);
  CHECK(relHoldFrac(h, 1000) == 0.0f);
  CHECK(!relHoldMove(h, BX + 3, BY - 2, 1000 + RELEASE_HOLD_MS / 2));  // un temblor del dedo no cuenta
  float f = relHoldFrac(h, 1000 + RELEASE_HOLD_MS / 2);
  CHECK(f > 0.49f && f < 0.51f);
  CHECK_EQ(relHoldFillW(f), REL_BTN_W / 2);
  CHECK(!relHoldMove(h, BX, BY, 1000 + RELEASE_HOLD_MS - 1));
  CHECK(relHoldMove(h, BX, BY, 1000 + RELEASE_HOLD_MS));  // lleno: una vez
  CHECK(!h.active);
  CHECK(!relHoldMove(h, BX, BY, 1000 + RELEASE_HOLD_MS + 500));  // y no otra en el mismo gesto
  CHECK(relHoldFrac(h, 1000 + RELEASE_HOLD_MS + 500) == 0.0f);
}

TEST(card_release, salirse_o_levantar_lo_deja_a_cero) {
  ReleaseHold h;
  relHoldDown(h, BX, BY, 0, true);
  relHoldMove(h, BX, BY, RELEASE_HOLD_MS - 100);
  CHECK(!relHoldMove(h, BX, REL_BTN_Y - REL_HIT_PAD - 5, RELEASE_HOLD_MS - 50));  // fuera del boton
  CHECK(!h.active);
  CHECK(!relHoldMove(h, BX, BY, RELEASE_HOLD_MS + 10));  // volver a entrar no lo sigue: hay que apoyar otra vez
  CHECK(relHoldFrac(h, RELEASE_HOLD_MS + 10) == 0.0f);
  relHoldDown(h, BX, BY, 5000, true);
  relHoldMove(h, BX, BY, 5000 + RELEASE_HOLD_MS / 2);
  relHoldUp(h);  // levanta el dedo
  CHECK(!h.active);
  CHECK(relHoldFrac(h, 5000 + RELEASE_HOLD_MS / 2) == 0.0f);
}

// un deslizar empieza en el boton pero se mueve: no se llena ni se completa aunque tarde lo suyo
TEST(card_release, un_deslizar_no_lo_completa) {
  ReleaseHold h;
  relHoldDown(h, REL_BTN_X + 40, BY, 0, true);
  bool fired = false;
  for (int k = 1; k <= 20; k++) fired |= relHoldMove(h, REL_BTN_X + 40 + k * 10, BY, (uint32_t)k * (RELEASE_HOLD_MS / 10));
  CHECK(!fired);
  CHECK(!h.active);
  // y uno que empieza fuera y entra, tampoco
  relHoldDown(h, BX, REL_BTN_Y - 60, 0, true);
  CHECK(!h.active);
  for (int k = 1; k <= 20; k++) fired |= relHoldMove(h, BX, BY, (uint32_t)k * (RELEASE_HOLD_MS / 5));
  CHECK(!fired);
}

TEST(card_release, en_gris_no_empieza) {
  ReleaseHold h;
  CHECK(!relHoldDown(h, BX, BY, 0, false));
  CHECK(!h.active);
  CHECK(!relHoldMove(h, BX, BY, RELEASE_HOLD_MS * 2));
  CHECK(relHoldFrac(h, RELEASE_HOLD_MS) == 0.0f);
}
