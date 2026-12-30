// La tienda de la mochila y el selector de fondos (v2.0, Y4b; shop.h).
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../shop.h"

TEST(shop, la_lista_cubre_todo_lo_que_se_vende) {
  CHECK_EQ(SHOP_ITEMS, shopSellableCount());
  for (int k = 0; k < SHOP_ITEMS; k++) {
    CHECK(priceOfItem(SHOP_ORDER[k]) > 0);
    for (int j = k + 1; j < SHOP_ITEMS; j++) CHECK(SHOP_ORDER[k] != SHOP_ORDER[j]);
  }
  CHECK_EQ(SHOP_ORDER[0], (uint8_t)IT_GOLDEN);  // los ids de aqui son los de pet.h
  CHECK_EQ(SHOP_ORDER[1], (uint8_t)IT_CAKE);
  CHECK_EQ(SHOP_ORDER[2], (uint8_t)IT_RARECANDY);
  CHECK_EQ(SHOP_ORDER[6], (uint8_t)IT_REVIVE);
  CHECK_EQ(SHOP_ORDER[SHOP_PAGE0 - 1], (uint8_t)IT_EDRINK);  // v3.33: la ultima de la 1.a pagina
  CHECK_EQ(priceOfItem(IT_EGG), (uint16_t)0);
  CHECK_EQ(priceOfItem(IT_CHARM), (uint16_t)0);
  // v3.2: las bayas de colores, en la 2.a pagina, cada una a PRICE_BERRY; v4.9: las cinco que salen, sin la amarilla
  CHECK_EQ(SHOP_ITEMS, SHOP_PAGE0 + BERRY_OFFERED);
  for (int i = 0; i < BERRY_OFFERED; i++) {
    uint8_t id = (uint8_t)(IT_BERRY_R + berryOffered(i));
    CHECK_EQ(SHOP_ORDER[SHOP_PAGE0 + i], id);
    CHECK_EQ(shopCheckItem(id, PRICE_BERRY, 0, itemCap(id)), SB_OK);
    CHECK_EQ(shopCheckItem(id, PRICE_BERRY - 1, 0, itemCap(id)), SB_BROKE);
  }
  CHECK_EQ(priceOfItem(IT_BERRY_Y), (uint16_t)0);
  CHECK_EQ(shopCheckItem(IT_BERRY_Y, 999, 0, itemCap(IT_BERRY_Y)), SB_NOT_SOLD);
}

TEST(shop, comprobar_una_compra) {
  CHECK_EQ(shopCheckItem(IT_GOLDEN, 30, 0, GOLDEN_MAX), SB_OK);
  CHECK_EQ(shopCheckItem(IT_GOLDEN, 29, 0, GOLDEN_MAX), SB_BROKE);
  CHECK_EQ(shopCheckItem(IT_GOLDEN, 999, GOLDEN_MAX, GOLDEN_MAX), SB_FULL);
  CHECK_EQ(shopCheckItem(IT_GOLDEN, 5, GOLDEN_MAX, GOLDEN_MAX), SB_FULL);  // lo lleno gana a lo pobre
  CHECK_EQ(shopCheckItem(IT_EGG, 999, 0, ITEM_MAX), SB_NOT_SOLD);
  CHECK_EQ(shopCheckItem(IT_CHARM, 999, 0, ITEM_MAX), SB_NOT_SOLD);
}

TEST(shop, la_pastilla_del_selector) {
  // mapa en uso, suyo, comprable, sin monedas, inexistente
  CHECK_EQ(pickerPill(2, 2, true, 0), PK_USING);
  CHECK_EQ(pickerPill(1, 2, true, 0), PK_USE);
  CHECK_EQ(pickerPill(3, 2, false, priceOfMap(3)), PK_BUY);
  CHECK_EQ(pickerPill(3, 2, false, priceOfMap(3) - 1), PK_BROKE);
  CHECK_EQ(pickerPill(0, 2, false, 999), PK_NONE);
  CHECK_EQ(pickerPill(YARD_MAPS + 1, 2, false, 999), PK_NONE);
}

TEST(shop, navegar_los_mapas) {
  CHECK_EQ(pickerStep(1, -1), (uint8_t)0);
  CHECK_EQ(pickerStep(1, 1), (uint8_t)2);
  CHECK_EQ(pickerStep(YARD_MAPS, 1), (uint8_t)0);
  CHECK_EQ(pickerStep(YARD_MAPS, -1), (uint8_t)(YARD_MAPS - 1));
}

TEST(shop, comprar_y_usar_un_mapa_con_el_pet) {
  mockClearForcedRandom();
  mockNvsReset();
  mockSetMillis(1000);
  Pet p;
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.setCoins(500);
  uint8_t start = YARD_MAP_START, other = 3;
  CHECK_EQ(pickerPill(start, p.yardMapWanted(), p.ownsMap(start), p.coins), PK_USING);
  CHECK_EQ(pickerPill(other, p.yardMapWanted(), p.ownsMap(other), p.coins), PK_BUY);
  CHECK(p.buyMap(other));
  p.chooseMap(other);
  CHECK_EQ(p.yardMapWanted(), other);
  CHECK_EQ(pickerPill(other, p.yardMapWanted(), p.ownsMap(other), p.coins), PK_USING);
  CHECK_EQ(pickerPill(start, p.yardMapWanted(), p.ownsMap(start), p.coins), PK_USE);
  p.chooseMap(start);  // de vuelta al prado
  CHECK_EQ(p.yardMapWanted(), start);
}

// v3.11: las bayas de colores se venden en paquetes de BERRY_PACK y caben hasta BERRY_MAX; el resto, de una en una hasta ITEM_MAX
TEST(shop, paquetes_de_bayas_y_topes) {
  CHECK_EQ(shopPackOf(IT_BERRY_R), (uint8_t)BERRY_PACK);
  CHECK_EQ(shopPackOf(IT_BERRY_O), (uint8_t)BERRY_PACK);
  CHECK_EQ(shopPackOf(IT_GOLDEN), (uint8_t)1);
  CHECK_EQ(shopPackOf(IT_BALL), (uint8_t)1);
  CHECK_EQ(itemCap(IT_BERRY_G), (uint8_t)BERRY_MAX);
  CHECK_EQ(itemCap(IT_GOLDEN), (uint8_t)GOLDEN_MAX);
  CHECK_EQ(itemCap(IT_CHARM), (uint8_t)1);
  uint8_t cap = itemCap(IT_BERRY_G);
  CHECK_EQ(shopCheckItem(IT_BERRY_G, 999, BERRY_MAX - BERRY_PACK, cap), SB_OK);      // cabe justo el paquete
  CHECK_EQ(shopCheckItem(IT_BERRY_G, 999, BERRY_MAX - BERRY_PACK + 1, cap), SB_FULL);  // el paquete no cabe entero
  CHECK_EQ(shopCheckItem(IT_BERRY_G, PRICE_BERRY - 1, 0, cap), SB_BROKE);
  CHECK_EQ(shopCheckItem(IT_BERRY_G, 0, BERRY_MAX, cap), SB_FULL);
  CHECK_EQ(shopCheckItem(IT_GOLDEN, 999, GOLDEN_MAX - 1, itemCap(IT_GOLDEN)), SB_OK);
  CHECK_EQ(shopCheckItem(IT_GOLDEN, 999, GOLDEN_MAX, itemCap(IT_GOLDEN)), SB_FULL);
}

// v3.20 HOME: la pagina Casa de la tienda
TEST(shop, casa_es_la_ultima_pagina) {
  CHECK_EQ(SHOP_PAGES, SHOP_ITEM_PAGES + 1);
  CHECK(!shopPageIsHome(0));
  CHECK(!shopPageIsHome(SHOP_ITEM_PAGES - 1));
  CHECK(shopPageIsHome(SHOP_PAGES - 1));
}

TEST(shop, tarjeta_de_casa_segun_nivel_y_monedas) {
  for (uint8_t l = 0; l < UPG_LINES; l++) {
    CHECK_EQ(upgCardKind(l, 0, UPG_PRICE[l][0]), UC_BUY);
    CHECK_EQ(upgCardKind(l, 0, UPG_PRICE[l][0] - 1), UC_BROKE);
    CHECK_EQ(upgCardKind(l, UPG_TIERS - 1, 0xFFFF), UC_BUY);
    // el nivel 3 es MAX: nunca pregunta, ni con todo el dinero
    CHECK_EQ(upgCardKind(l, UPG_TIERS, 0xFFFF), UC_MAX);
    CHECK(!upgCardAsks(l, UPG_TIERS));
    CHECK(upgCardAsks(l, 0));
    CHECK_EQ(upgShownTier(UPG_TIERS), (uint8_t)(UPG_TIERS - 1));  // al maximo se dibuja el icono del nivel 3
    CHECK_EQ(upgShownTier(0), (uint8_t)0);
  }
}

TEST(shop, efecto_de_la_tarjeta_sale_de_tuning) {
  for (uint8_t t = 0; t < UPG_TIERS; t++) {
    CHECK_EQ(upgEffectNum(UPG_BED, t), BED_ENE_GAIN[t + 1]);
    CHECK_EQ(upgEffectNum(UPG_GYM, t), GYM_CAP[t + 1]);
    CHECK_EQ(upgEffectNum(UPG_TOY, t), TOY_JOY[t + 1]);
  }
}

TEST(shop, tarjeta_de_espacio_de_caja) {
  CHECK_EQ(boxCardKind(4, 0, 0, 400), BC_BUY);
  CHECK_EQ(boxCardKind(4, 0, 0, 399), BC_BROKE);
  CHECK(boxCardAsks(4, 0, 0));
  CHECK_EQ(boxCardKind(6, 0, 0, 9999), BC_LOCKED);
  CHECK(!boxCardAsks(6, 0, 0));
  CHECK_EQ(boxCardKind(6, 1u << 3, 0, 600), BC_BUY);
  CHECK(boxCardAsks(6, 1u << 3, 0));
  CHECK_EQ(boxCardKind(BOX_SLOTS, 0xFF, 0xFF, 9999), BC_MAX);
  CHECK(!boxCardAsks(BOX_SLOTS, 0xFF, 0xFF));
}
