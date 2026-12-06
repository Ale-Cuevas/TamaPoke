#pragma once
// El patio (v2.0, fase Y2; v3.3): el panel Jugar del dock, el menu de un bicho (a la derecha del patio), su
// lista de comida y el selector de bicho (los minijuegos y los objetos de la mochila). Aqui solo la geometria
// y las pruebas de toque (logica pura, comprobada en el test del host); el dibujo y las acciones estan en
// TamaPoke.ino.
//
// Jugar: pelota | fases | saco | combos arriba, carrera | cascada | bloqueo | viajes debajo (v3.29: 4 + 3, eran 3 + 3;
// v4.11: 4 + 4, el bloqueo), cada uno con la estadistica que entrena (o "Fases") en gris bajo el icono.
// v3.3: el panel Cuidar ya no existe: dormir, comer, el mimo y la ficha estan en el menu de cada bicho.
#include "yard_ui.h"

// PANEL_TRAVEL (Y5b): la pantalla de los viajes, un nivel por encima de Jugar (no usa las tarjetas de aqui)
// PANEL_BATTLE (backlog #4): el panel Combate, un nivel por encima de Jugar: Gimnasio (las fases) y Multijugador (apagado)
enum : uint8_t { PANEL_NONE = 0, PANEL_PLAY, PANEL_TRAVEL, PANEL_BATTLE };

// ---- Jugar ----
// v4.13: orden de lectura = el de las tarjetas (fila de arriba, luego la de abajo): ATK | DEF | SPD | Combate / ATK | DEF | SPD | Viajes
enum : uint8_t { PP_SACK = 0, PP_ZEN, PP_BALL, PP_BATTLE, PP_COMBO, PP_GUARD, PP_DASH, PP_TRAVEL, PP_COUNT };
#define PP_W 88   // icono a 3x arriba y la etiqueta debajo, dentro de la tarjeta (v3.29: 88, eran 100, para 4 en fila)
#define PP_H 100
#define PP_GAP 8
#define PP_ROW1_N 4  // tarjetas de la fila de arriba
#define PP_ROW1_Y 124
#define PP_ROW2_Y 236

inline void playPanelCard(uint8_t i, int &x, int &y, int &w, int &h) {
  w = PP_W;
  h = PP_H;
  // dos filas: cuatro arriba y cuatro debajo (v4.11; la ultima, el viaje, Y5b), cada una centrada
  bool top = i < PP_ROW1_N;
  int n = top ? PP_ROW1_N : PP_COUNT - PP_ROW1_N, k = top ? i : i - PP_ROW1_N;
  x = Y_CX - (n * PP_W + (n - 1) * PP_GAP) / 2 + k * (PP_W + PP_GAP);
  y = top ? PP_ROW1_Y : PP_ROW2_Y;
}

// ---- Combate (backlog #4): dos tarjetas centradas en la fila de arriba ----
enum : uint8_t { PB_GYM = 0, PB_MULTI, PB_COUNT };

inline void battlePanelCard(uint8_t i, int &x, int &y, int &w, int &h) {
  w = PP_W;
  h = PP_H;
  x = Y_CX - (PB_COUNT * PP_W + (PB_COUNT - 1) * PP_GAP) / 2 + i * (PP_W + PP_GAP);
  y = PP_ROW1_Y;
}

// tarjeta i del panel kind, o false si no existe
inline bool panelCard(uint8_t kind, uint8_t i, int &x, int &y, int &w, int &h) {
  if (kind == PANEL_PLAY && i < PP_COUNT) { playPanelCard(i, x, y, w, h); return true; }
  if (kind == PANEL_BATTLE && i < PB_COUNT) { battlePanelCard(i, x, y, w, h); return true; }
  return false;
}

inline uint8_t panelCount(uint8_t kind) { return kind == PANEL_PLAY ? PP_COUNT : kind == PANEL_BATTLE ? PB_COUNT : 0; }

// tarjeta tocada (0..n-1) o -1
inline int panelHit(uint8_t kind, int px, int py) {
  for (uint8_t i = 0; i < panelCount(kind); i++) {
    int x, y, w, h;
    panelCard(kind, i, x, y, w, h);
    if (yInRect(px, py, x, y, w, h)) return i;
  }
  return -1;
}

// ---- el menu de un bicho (v3.3) ----
// Tocar a un bicho del patio abre, encima del patio y a la derecha, una columna de filas: Dormir (o
// Despertar), Comida, Mimar, Estado y, cuando toca, Evolucionar o Despedirse (resaltada). Filas de 48 px
// (lo minimo tocable), PM_W de ancho, la columna centrada en Y_CY; su borde derecho, lo mas a la derecha que
// deja el circulo util a la altura de su esquina mas alejada del centro (menos PM_EDGE). Va entre la cartera
// del HUD y su cabecera (arriba) y las zonas de toque del dock (abajo): con 5 filas (v3.9) la columna baja
// hasta PM_TOP y el hueco entre filas se encoge (la interfaz usa 5 como mucho: el menu con Evolucionar, o la
// comida con su fila de volver).
// PM_GYMSTOP (muebles a mano, furn_use.h): con una sesion de gimnasio, la primera fila (en lugar de Dormir) la para y
// dice los minutos que faltan
enum : uint8_t { PM_SLEEP = 0, PM_FOOD, PM_CARE, PM_STATUS, PM_EVOLVE, PM_FAREWELL /* sin uso desde v3.27: la despedida es soltar */, PM_GYMSTOP, PM_KINDS };
#define PM_ROW_H Y_HIT_MIN  // 48
#define PM_GAP 6
#define PM_W 150
#define PM_EDGE 4    // px por dentro del circulo util
#define PM_MAX 5     // v3.9: la interfaz nunca pasa de 5 (Evolucionar o Despedirse; la comida, v3.10, 4 como mucho)
#define PM_HUD_BOTTOM 58  // la cartera del HUD (y 40: 14 px de texto, la moneda de r 9 y su sombra) acaba aqui
// la cabecera de la columna: el nombre y, debajo, la caja de necesidades (v3.8 barritas, v3.9 en una caja, v3.10
// con las etiquetas a tamano 2). Con 5 filas no cabe todo encima: el nombre va a la izquierda de la caja, a la
// altura de su centro.
#define PM_NAME_H 18       // el nombre a tamano 2 y su sombra
#define PM_NEED_PAD 5      // margen de la caja
#define PM_NEED_TXT 14     // la etiqueta a tamano 2 (5x7 doble)
#define PM_NEED_PITCH 17   // de una fila a la siguiente (14 px de texto y 3 de aire)
#define PM_NEED_BAR_H 5
#define PM_NEED_BAR_W 64
#define PM_NEED_LABEL_W 48  // 4 letras a tamano 2 (FOOD, COM, ENE...)
#define PM_NEED_BOX_W (2 * PM_NEED_PAD + PM_NEED_LABEL_W + 6 + PM_NEED_BAR_W)  // 128
#define PM_NEED_BOX_H (2 * PM_NEED_PAD + 2 * PM_NEED_PITCH + PM_NEED_TXT)      // 58
#define PM_NEED_H (PM_NEED_BOX_H + 6)  // la caja, su sombra y aire hasta la columna
#define PM_NAME_GAP 6      // del nombre (al lado) a la caja
#define PM_NEED_RAD 6      // esquinas de la caja
// el nombre va al lado de la caja (no encima) con 5 filas
inline bool petMenuNameBeside(uint8_t n) { return n >= 5; }
// lo mas alto que empieza la columna: la cabecera entera queda bajo la cartera. Hasta 3 filas sigue centrada;
// con 4 baja un poco; con 5 (el nombre al lado) el hueco entre filas se encoge
#define PM_TOP (PM_HUD_BOTTOM + PM_NEED_H)               // 122: con el nombre al lado
#define PM_TOP_NAMED (PM_TOP + PM_NAME_H)                 // 140: con el nombre encima
inline int petMenuMinTop(uint8_t n) { return petMenuNameBeside(n) ? PM_TOP : PM_TOP_NAMED; }
#define PM_BOTTOM (yDockY(0) - Y_DOCK_R - 1)  // 363: encima de los circulos dibujados de los lados del dock (con el menu abierto el dock no responde, basta con no pisarlos)

// el hueco entre filas: PM_GAP, o menos si n filas no caben entre PM_TOP y PM_BOTTOM
inline int petMenuGap(uint8_t n) {
  if (n < 2) return PM_GAP;
  int g = (PM_BOTTOM - petMenuMinTop(n) - n * PM_ROW_H) / (n - 1);
  return g < 0 ? 0 : g > PM_GAP ? PM_GAP : g;
}
inline int petMenuHeight(uint8_t n) { return n ? n * PM_ROW_H + (n - 1) * petMenuGap(n) : 0; }
// borde de arriba de la columna: centrada en Y_CY, subida si pisaria el dock
inline int petMenuTop(uint8_t n) {
  int h = petMenuHeight(n), t = Y_CY - h / 2;
  if (t + h > PM_BOTTOM) t = PM_BOTTOM - h;
  if (t < petMenuMinTop(n)) t = petMenuMinTop(n);
  return t;
}
// x de la columna: el borde derecho en el circulo util a la altura de la esquina mas lejana (menos PM_EDGE)
inline int petMenuX(uint8_t n) {
  int t = petMenuTop(n), b = t + petMenuHeight(n);
  int d = Y_CY - t > b - Y_CY ? Y_CY - t : b - Y_CY;
  int half = 0;
  while ((half + 1) * (half + 1) + d * d <= Y_SAFE_R * Y_SAFE_R) half++;
  return Y_CX + half - PM_EDGE - PM_W;
}

// la cabecera de la columna: el nombre y, debajo, la caja con las 3 necesidades (COM, FEL, ENE, como la ficha),
// alineados a la derecha con la columna o, si el circulo util se estrecha a esa altura, con lo que deje el
// circulo (menos PM_EDGE).
// lo mas a la derecha que deja el circulo util en la franja [y, y + h) (menos PM_EDGE)
inline int petMenuSafeRight(int y, int h) {
  int d = Y_CY - y > y + h - Y_CY ? Y_CY - y : y + h - Y_CY;
  if (d < 0) d = 0;
  int half = 0;
  while ((half + 1) * (half + 1) + d * d <= Y_SAFE_R * Y_SAFE_R) half++;
  return Y_CX + half - PM_EDGE;
}
inline int petMenuNeedsY(uint8_t n) { return petMenuTop(n) - PM_NEED_H; }
// al lado (5 filas) el nombre va centrado en el alto de la caja, lejos de la cartera
inline int petMenuNameY(uint8_t n) {
  return petMenuNameBeside(n) ? petMenuNeedsY(n) + (PM_NEED_BOX_H - PM_NAME_H) / 2 : petMenuNeedsY(n) - PM_NAME_H;
}
// el borde derecho de la cabecera en la franja [y, y + h)
inline int petMenuHeadRight(uint8_t n, int y, int h) {
  int r = petMenuX(n) + PM_W, c = petMenuSafeRight(y, h);
  return c < r ? c : r;
}
// x de la caja de necesidades
inline int petMenuBoxX(uint8_t n) { return petMenuHeadRight(n, petMenuNeedsY(n), PM_NEED_BOX_H) - PM_NEED_BOX_W; }
// borde derecho del nombre: el de la cabecera o, al lado, PM_NAME_GAP antes de la caja
inline int petMenuNameRight(uint8_t n) {
  return petMenuNameBeside(n) ? petMenuBoxX(n) - PM_NAME_GAP : petMenuHeadRight(n, petMenuNameY(n), PM_NAME_H);
}

// la fila i de un menu de n filas; false si no existe
inline bool petMenuRow(uint8_t i, uint8_t n, int &x, int &y, int &w, int &h) {
  if (n == 0 || n > PM_MAX || i >= n) return false;
  w = PM_W;
  h = PM_ROW_H;
  x = petMenuX(n);
  y = petMenuTop(n) + i * (PM_ROW_H + petMenuGap(n));
  return true;
}

// fila tocada (0..n-1) o -1
inline int petMenuHit(uint8_t n, int px, int py) {
  for (uint8_t i = 0; i < n; i++) {
    int x, y, w, h;
    if (petMenuRow(i, n, x, y, w, h) && yInRect(px, py, x, y, w, h)) return i;
  }
  return -1;
}

// ---- la lista de comida del menu (v3.3) ----
// En la misma columna: FOOD_PER_PAGE comidas por pagina (la baya normal, las bayas de colores que se tienen,
// la tarta y la dorada) y debajo una fila para volver al menu; con mas de una pagina esa fila se parte en dos:
// volver (izquierda) y "mas" (derecha, pasa de pagina). Asi nunca hay mas de 5 filas: la columna del menu.
#define FOOD_PER_PAGE 3  // v3.10: 3 y volver, 4 filas como mucho: deja sitio a la cabecera
#define FL_NAV_GAP 6
enum { FL_BACK = -2, FL_MORE = -3 };

inline uint8_t foodPages(uint8_t foods) { return foods ? (uint8_t)((foods + FOOD_PER_PAGE - 1) / FOOD_PER_PAGE) : 1; }
// cuantas comidas hay en la pagina page
inline uint8_t foodOnPage(uint8_t foods, uint8_t page) {
  int left = (int)foods - (int)page * FOOD_PER_PAGE;
  return (uint8_t)(left <= 0 ? 0 : left > FOOD_PER_PAGE ? FOOD_PER_PAGE : left);
}
// filas de la lista en esa pagina: sus comidas y la de volver
inline uint8_t foodListRows(uint8_t foods, uint8_t page) { return (uint8_t)(foodOnPage(foods, page) + 1); }

// la fila de abajo (n filas): which 0 = volver, 1 = "mas" (solo con more). false si no existe
inline bool foodNavCell(uint8_t n, bool more, uint8_t which, int &x, int &y, int &w, int &h) {
  if (n == 0 || !petMenuRow((uint8_t)(n - 1), n, x, y, w, h)) return false;
  if (!more) return which == 0;
  if (which > 1) return false;
  int half = (w - FL_NAV_GAP) / 2;
  if (which == 1) x += w - half;
  w = half;
  return true;
}

// lo tocado en una lista de n filas: la comida 0..n-2 de la pagina, FL_BACK, FL_MORE o -1
inline int foodListHit(uint8_t n, bool more, int px, int py) {
  int r = petMenuHit(n, px, py);
  if (r < 0) return -1;
  if (r < n - 1) return r;
  int x, y, w, h;
  if (foodNavCell(n, more, 0, x, y, w, h) && yInRect(px, py, x, y, w, h)) return FL_BACK;
  if (more && foodNavCell(n, more, 1, x, y, w, h) && yInRect(px, py, x, y, w, h)) return FL_MORE;
  return -1;
}

// ---- el selector de bicho (v3.3) ----
// Un panel con dos tarjetas, una por bicho de casa (su miniatura, nombre y nivel): elige quien juega un
// minijuego o a quien se le da un objeto de la mochila, cuando los dos pueden.
#define PK_W 150
#define PK_H 180
#define PK_GAP 16
#define PK_Y 118

inline void petPickCard(uint8_t i, int &x, int &y, int &w, int &h) {
  w = PK_W;
  h = PK_H;
  x = Y_CX - (2 * PK_W + PK_GAP) / 2 + (i & 1) * (PK_W + PK_GAP);
  y = PK_Y;
}

// tarjeta tocada (0 o 1) o -1
inline int petPickHit(int px, int py) {
  for (uint8_t i = 0; i < 2; i++) {
    int x, y, w, h;
    petPickCard(i, x, y, w, h);
    if (yInRect(px, py, x, y, w, h)) return i;
  }
  return -1;
}

// ---- cuanto entrena (muebles a mano, furn_use.h) ----
// Tras elegir quien entrena en el gimnasio, una tarjeta por cada duracion de GYM_SESSION_HOURS (1 / 2 / 3 h), en
// fila, con las horas grandes y lo que cuesta de energia debajo.
#define GH_N 3
#define GH_W 110
#define GH_H 120
#define GH_GAP 12
#define GH_Y 140

inline void gymHourCard(uint8_t i, int &x, int &y, int &w, int &h) {
  w = GH_W;
  h = GH_H;
  x = Y_CX - (GH_N * GH_W + (GH_N - 1) * GH_GAP) / 2 + (i % GH_N) * (GH_W + GH_GAP);
  y = GH_Y;
}

// tarjeta tocada (0..GH_N-1) o -1
inline int gymHourHit(int px, int py) {
  for (uint8_t i = 0; i < GH_N; i++) {
    int x, y, w, h;
    gymHourCard(i, x, y, w, h);
    if (yInRect(px, py, x, y, w, h)) return i;
  }
  return -1;
}
