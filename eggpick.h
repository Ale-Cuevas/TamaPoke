#pragma once
#include <stdint.h>
#include "yard_ui.h"

// El selector de huevos (v4.14, docs/EGGS_V2.md §4.3). Logica pura (probada en el PC, test/test_eggs2.cpp):
// las paginas son los huevos conocidos de la mochila en su orden (captura y herederos) y, si hay huevos sin
// conocer, una ultima pagina "Huevo misterioso xN". Cada pagina dice que huevo sale (el "pick" de
// Pet::bagEggOut / hatchFromBag). Con una sola pagina no hay nada que elegir: la UI lo hace sin preguntar.

// bagEggOut / hatchFromBag / eggToHome: cual de la mochila. Un indice de la lista de conocidos, o uno de estos
#define EGG_PICK_FIRST ((int8_t)-1)    // el primero conocido, si no uno misterioso (freeHome; lo de siempre)
#define EGG_PICK_MYSTERY ((int8_t)-2)  // uno misterioso (se sortea al salir)
#define EGG_PICK_NONE ((int8_t)-3)     // esa pagina no existe

// que hace el selector: abrir el huevo en un hueco de casa vacio (v4.14); v4.16: meterlo en un hueco vacio de la caja
// (EGGPK_BOX, desde la caja) o solo mirarlos desde la mochila (EGGPK_VIEW: sus pastillas, Abrir y A la Caja, solo
// cuando se puede; con una sola pagina tambien se ensena)
enum : uint8_t { EGGPK_HATCH = 0, EGGPK_BOX, EGGPK_VIEW };

// las pastillas de una pagina: cuales se ven (canHatch / canBox) y en que modo
struct EggPickPills {
  bool hatch, box;
};
inline EggPickPills eggPickPills(uint8_t mode, bool canHatch, bool canBox) {
  if (mode == EGGPK_HATCH) return { true, false };
  if (mode == EGGPK_BOX) return { false, true };
  return { canHatch, canBox };
}

inline uint8_t eggPickPages(uint8_t known, uint8_t mystery) { return (uint8_t)(known + (mystery ? 1 : 0)); }

// el huevo de la pagina page (0..pages-1)
inline int8_t eggPickOf(uint8_t page, uint8_t known, uint8_t mystery) {
  if (page < known) return (int8_t)page;
  if (page == known && mystery) return EGG_PICK_MYSTERY;
  return EGG_PICK_NONE;
}

// la pagina tras tocar una flecha (dir -1 / +1): sin dar la vuelta, como el selector de fondos
inline uint8_t eggPickStep(uint8_t page, int dir, uint8_t pages) {
  if (dir < 0) return page ? (uint8_t)(page - 1) : page;
  return (uint8_t)(page + 1) < pages ? (uint8_t)(page + 1) : page;
}

// v4.46: el selector desde la mochila lleva arriba, en vez del titulo, la pastilla roja "Borrar" (mantenida,
// card_release.h); "Tus huevos (n/N)" va en la linea de la pagina
#define EGGDEL_W 180
#define EGGDEL_H 34
#define EGGDEL_X (Y_CX - EGGDEL_W / 2)
#define EGGDEL_Y 48

inline bool eggDelHit(int x, int y) { return yInRect(x, y, EGGDEL_X, EGGDEL_Y, EGGDEL_W, EGGDEL_H); }

// v4.47: las pastillas Abrir / A la Caja del selector, grandes (una sola va centrada)
#define EGGPK_BTN_W 148
#define EGGPK_BTN_H 46
#define EGGPK_BTN_Y 344
#define EGGPK_BTN_GAP 16

inline bool eggBtnHit(int x, int y, int bx) { return yInRect(x, y, bx, EGGPK_BTN_Y, EGGPK_BTN_W, EGGPK_BTN_H); }
