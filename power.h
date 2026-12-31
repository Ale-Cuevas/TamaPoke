#pragma once
#include <stdint.h>
#include "tuning.h"  // GAME_FRAME_MS

// Politica de consumo. Todo lo que decide cuanto trabaja la placa vive aqui como
// funciones puras (sin hardware), para poder probarlas en el PC (test/test_power.cpp).
//
// Donde se gasta la bateria: la pantalla AMOLED (brillo y contenido), la CPU mientras
// dibuja y vuelca el lienzo por QSPI (~70 ms de cada 100 a 10 fps), el amplificador del
// altavoz si esta encendido sin sonar, y los despertares del bucle principal.

// Escalones de inactividad (ms desde el ultimo toque o evento visible)
#define POWER_CALM_MS 60000UL   // pasado este tiempo, se dibuja algo menos
// POWER_DIM1_MS y POWER_DIM2_MS (atenuada y salvapantallas) estan en tuning.h

enum DimStage : uint8_t { DIM_AWAKE = 0, DIM_LOW = 1, DIM_OFF = 2 };

// Niveles de brillo que elige el jugador (tecla USER o la pildora del reloj), v1.23.
// El nivel fija el brillo despierto; los escalones de atenuacion nunca lo superan.
// Hasta la v1.22 era fijo: 145 con bateria y 180 con USB.
#define BRIGHT_LEVELS 4
#define BRIGHT_DEFAULT 2
static const uint8_t BRIGHT_VALUE[BRIGHT_LEVELS] = { 50, 100, 150, 220 };
inline uint8_t brightLevelValue(uint8_t level) {
  return BRIGHT_VALUE[level < BRIGHT_LEVELS ? level : BRIGHT_DEFAULT];
}
inline uint8_t nextBrightLevel(uint8_t level) {
  return level + 1 < BRIGHT_LEVELS ? level + 1 : 0;  // cicla: el maximo vuelve al minimo
}

struct PowerCtx {
  uint32_t idleMs;    // ms sin interaccion
  bool screenOff;     // apagada con el boton PWR
  bool sleeping;      // el bicho duerme
  bool gameOpen;      // minijuego o saco: la fisica va por tiempo real; el ritmo es GAME_FRAME_MS
  bool usb;           // alimentacion externa
  bool charging;
  int batPct;         // 0-100, -1 si no hay bateria
  uint8_t brightLevel;  // nivel elegido, 0..BRIGHT_LEVELS-1
  bool faceDown;      // boca abajo: nadie mira, la pantalla casi apagada como antes
  bool linkOpen;      // radio ESP-NOW encendida: no se atenua, no entra en light sleep y refresca activo
  bool saver;         // placa con el ahorro extra (BOARD_BATTERY_SAVER: la 1.75C desde la v4.38, la 2.16 desde la v4.44): pantalla que se
                      // apaga sola, light sleep y amplificador apagado al minuto, CPU a 80 MHz
};

// ms desde `last`, sin desbordar si `last` es posterior a `now` (un toque atendido despues de
// leer el reloj al principio del bucle): se tomaba como 49 dias de inactividad y el panel
// pasaba un instante a brillo 8 en cada toque
inline uint32_t idleSince(uint32_t now, uint32_t last) {
  int32_t d = (int32_t)(now - last);
  return d < 0 && d > -1000 ? 0 : now - last;  // solo un adelanto de unos ms cuenta como "ahora"; 25 dias sin tocar siguen siendo 25 dias
}

inline uint8_t dimStageFor(uint32_t idleMs) {
  return idleMs > POWER_DIM2_MS ? DIM_OFF : idleMs > POWER_DIM1_MS ? DIM_LOW : DIM_AWAKE;
}

// v4.38: sin USB la pantalla se apaga sola tras un rato de salvapantallas (antes se quedaba encendida
// hasta que se pulsaba PWR). A diferencia de apagarla con PWR (screenOff), el tactil, BOOT y una
// sacudida la encienden. Los juegos que se juegan sin tocar renuevan la inactividad ellos solos.
inline bool autoOffActive(const PowerCtx &c) {
  if (!c.saver || c.screenOff || c.usb || c.linkOpen) return false;
  return c.idleMs > (c.sleeping ? POWER_OFF_ASLEEP_MS : POWER_OFF_MS);
}
// pantalla a oscuras, por PWR o sola
inline bool screenDark(const PowerCtx &c) { return c.screenOff || autoOffActive(c); }

// bateria baja: se ahorra mas (solo si de verdad depende de la bateria)
// Salvapantallas (v1.28, burnin.h): a los 5 min sin tocar (DIM_OFF, POWER_DIM2_MS; 2 min de la v1.50 a la v4.0) la
// pantalla ya no es la escena entera a brillo 8 sino un fondo negro con el bicho y la hora.
// Su brillo es el del nivel elegido (antes fijo a 40), con los topes de bateria baja. Casi todo
// es negro (pixeles apagados), asi que gasta poco igualmente.
// v1.31: el mismo brillo con el bicho dormido (antes 16, y no se veia bien).
inline bool saverActive(const PowerCtx &c) {
  return !screenDark(c) && !c.faceDown && !c.linkOpen && dimStageFor(c.idleMs) == DIM_OFF;
}

// Boton PWR, pulsacion corta (v1.32): recorre tres vistas, juego -> salvapantallas -> apagada
// -> juego. Hasta la v1.31 solo encendia y apagaba. La vista sale del estado de siempre: apagada
// con PWR, salvapantallas (el de los 5 min o el puesto con PWR) o el juego (tambien atenuado a
// los 4,5 min o boca abajo, que no son el salvapantallas).
enum PwrView : uint8_t { VIEW_ON = 0, VIEW_SAVER, VIEW_OFF };
inline PwrView pwrViewOf(const PowerCtx &c) {
  return screenDark(c) ? VIEW_OFF : saverActive(c) ? VIEW_SAVER : VIEW_ON;
}
inline PwrView pwrNext(PwrView v) {
  return v == VIEW_ON ? VIEW_SAVER : v == VIEW_SAVER ? VIEW_OFF : VIEW_ON;
}
// inactividad que pone el salvapantallas en el acto (como tras 5 min sin tocar)
#define POWER_SAVER_IDLE_MS (POWER_DIM2_MS + 1)

inline bool batteryLow(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 20 && !c.charging && !c.usb; }
inline bool batteryCritical(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 10 && !c.charging && !c.usb; }

// brillo del panel (0-255): el del nivel elegido, menos al atenuarse (sin pasar nunca del
// nivel), y con un tope cuando queda poca bateria. v1.31: dormido o despierto da igual; antes
// el bicho dormido bajaba la pantalla a 25 (10 atenuada, 16 el salvapantallas) y costaba verla.
inline uint8_t brightnessFor(const PowerCtx &c) {
  if (screenDark(c)) return 0;
  uint8_t stage = c.linkOpen ? (uint8_t)DIM_AWAKE : dimStageFor(c.idleMs);
  uint8_t lv = brightLevelValue(c.brightLevel);
  uint8_t t = lv;
  if (stage == DIM_LOW) t = 60;
  else if (stage == DIM_OFF && !saverActive(c)) t = 8;  // boca abajo: casi apagada
  // salvapantallas: el nivel elegido tal cual (solo los topes de bateria de abajo)
  if (t > lv) t = lv;
  if (batteryCritical(c) && t > 60) t = 60;
  else if (batteryLow(c) && t > 100) t = 100;
  return t;
}

// ms entre frames; 0 = no se dibuja (pantalla apagada). Cada frame cuesta un render
// completo y el volcado del lienzo por QSPI, y el panel solo cambia si se redibuja.
inline uint32_t frameIntervalMs(const PowerCtx &c) {
  if (screenDark(c)) return 0;
  if (c.gameOpen || c.linkOpen) return GAME_FRAME_MS;  // el juego o el enlace mandan; la fisica va por tiempo real
  uint32_t ms;
  uint8_t stage = dimStageFor(c.idleMs);
  if (stage == DIM_OFF) ms = 1000;
  else if (c.sleeping && c.idleMs > POWER_CALM_MS) ms = 500;  // dormido y sin tocar: casi nada se mueve
  else if (stage == DIM_LOW) ms = 250;
  else ms = c.idleMs > POWER_CALM_MS ? 150 : 100;
  if (batteryLow(c)) ms *= 2;
  return ms;
}

// el amplificador del altavoz consume en reposo: solo se tiene encendido mientras
// alguien puede estar jugando (dormidos tambien suena: v4.6). v4.38: sin USB, solo el primer minuto
// sin tocar (despues la CPU duerme entre frames y los avisos lo encienden ellos solos)
inline bool amplifierWanted(const PowerCtx &c) {
  if (c.screenOff || dimStageFor(c.idleMs) != DIM_AWAKE) return false;
  return !c.saver || c.usb || c.gameOpen || c.linkOpen || c.idleMs <= POWER_CALM_MS;
}

// pausa del bucle principal en un pase que no dibuja
inline uint32_t idleDelayMs(const PowerCtx &c) { return c.screenOff ? 20 : 1; }

// sin USB se duerme la CPU (light sleep) entre frames y sondeos: apagada, o tras un minuto sin tocar
// (v4.38: antes solo a los 5 min); con un juego abierto, como antes, solo ya casi apagada. Con USB no:
// se perderia el puerto serie de la tarjeta SD
inline bool lightSleepAllowed(const PowerCtx &c) {
  if (c.usb || c.linkOpen) return false;
  if (c.screenOff || dimStageFor(c.idleMs) == DIM_OFF) return true;
  return c.saver && !c.gameOpen && c.idleMs > POWER_CALM_MS;
}
// duracion maxima de cada sueno; el toque y las teclas despiertan antes
inline uint32_t lightSleepMaxMs(const PowerCtx &c) { return c.saver && screenDark(c) ? POWER_SLEEP_DARK_MS : POWER_SLEEP_MS; }

// MHz de la CPU fuera del dibujo (dibujar va siempre a CPU_FAST_MHZ). APB sigue a 80 MHz en los dos,
// asi que QSPI, I2C, I2S y el USB no se enteran
inline uint32_t cpuIdleMhz(const PowerCtx &c) { return !c.saver || c.gameOpen || c.linkOpen ? CPU_FAST_MHZ : CPU_IDLE_MHZ; }

// cada cuanto se lee la bateria por I2C
inline uint32_t powerCacheMs(const PowerCtx &c) {
  return (c.screenOff || dimStageFor(c.idleMs) == DIM_OFF) ? 10000 : 2000;
}
