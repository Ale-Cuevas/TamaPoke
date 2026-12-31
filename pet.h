#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "growth.h"  // ritmo de los niveles (v1.35): cuanto cuesta cada uno
#include "box.h"     // la caja (v1.37): el registro de un bicho guardado
#include "economy.h" // las monedas del patio (Y4): lo que se gana y lo que cuesta
#include "eggtimer.h" // el huevo del patio (v2.0, Y3): 2 h de tiempo real, las sacudidas lo adelantan
#include "travel.h"  // los viajes y la coleccion (v2.0, Y5): lo que trae un viaje
#include "tuning.h"  // los numeros del equilibrio (necesidades, huevos, premios...): se afinan alli
#include "petlife.h" // v3.0: la vida de cada bicho de casa (dos huecos); Pet es el jugador + el del foco
#include "homerec.h" // v3.0: el segundo hueco de casa en la NVS ("hm1")
#include "eggpick.h" // v4.14: el selector de huevos (EGG_PICK_*, las paginas)
#include "medals.h"  // v3.4: las medallas del jugador ("pm")
#include "upgrade.h" // v3.20: las mejoras de casa (camas, gimnasio, juguete)
#include "pal_perks.h" // v3.22: los premios de los dos bichos juntos (contadores diarios, "pal")
#include "furn_use.h"  // usar los muebles a mano: el juguete tocado y la sesion de gimnasio ("gyms")
#include "drink.h"     // v3.33: la Bebida energetica (la ENE que no baja o baja lento, "edrk")
#include "playdate.h"  // v4.31: citas de juego 1v1 y tope diario de Enlace ("lnk")

// Los niveles ya no son las horas de edad (v1.35): ver growth.h. Con la curva nueva
// CHARMANDER llega al nivel 16 a las ~8 h de juego con cuidado perfecto.
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
// El abandono, la muerte y el Revivir (v1.60, v1.64), la noche (v1.63), las cacas, el peso y el vinculo:
// sus numeros estan en tuning.h.

// (timeLeft, CER_*, PetMood y EMOTE_* estan en petlife.h)

// --- pasos (docs/FEATURES.md, Tarea 1): metas, hallazgos y sus premios en tuning.h
#define FOUND_QUEUE (FINDS_PER_DAY + STEP_GOAL_TIERS)  // hallazgos que esperan a que se encienda la pantalla: los de un dia entero (8)
// huevos (v1.39): ya no son gratis. Solo se encuentran caminando, uno cada EGG_MIN..EGG_MAX pasos
// sorteados (media 11500): quien camina 5000 pasos al dia encuentra ~3 a la semana (35000 / 11500),
// nunca menos de 2 ni mas de 4-5. Cuentan TODOS los pasos (dormido, con un huevo, con la casa
// vacia), aparte de los hallazgos y su tope diario. Van a la mochila (IT_EGG, hasta EGG_MAX) y
// pasan a casa en cuanto queda libre: una despedida, escapada o liberacion, o guardar al bicho en la
// caja. Sin ninguno, la casa se queda vacia hasta encontrar uno (o despertar a alguien de la caja).
// regalos (v1.55): lo que se encuentra caminando ya no salta en un aviso ni va derecho a la mochila.
// Llega envuelto, como una cajita en el suelo de casa, y entra en la mochila al abrirlo (un toque con
// el bicho despierto, que se alegra). Se guardan en la NVS ("gifts"), hasta GIFT_MAX sin abrir; con
// la cola llena, lo nuevo va derecho a la mochila con el aviso de siempre (nada se pierde).
#define GIFT_MAX 8  // tamano del blob "gifts" en la NVS: no es un numero de equilibrio
// (los pasos entre dos huevos, EGG_MIN_STEPS..EGG_MAX_STEPS, estan en tuning.h)

// objetos de la mochila (del jugador). El amuleto no se usa a mano: se lleva.
// IT_RARECANDY, IT_EGG, IT_CAKE e IT_REVIVE van al final: la mochila se guarda por posicion ("bpack") y
// un guardado anterior trae solo las 5 (6, 7, 8) primeras. El huevo (v1.39) tampoco se usa a mano: va a
// casa solo. La tarta (v1.54) se come desde el menu de comida o desde la mochila. El Revivir (v1.59)
// tampoco se usa a mano: se ofrece cuando el bicho se muere de abandono. La Poke Ball (v2.2) tampoco: se
// lanza al ganar a un bicho salvaje (encounter.h). Las seis bayas de colores (v3.2: roja, azul, verde, amarilla,
// rosa, naranja) van detras de la Poke Ball: un guardado anterior trae menos huecos y el resto vale 0.
// El Cebo (v3.14) va detras de las bayas: usarlo desde la mochila hace salir ya un salvaje (useLure).
// La Bebida energetica (v3.33) va detras del Cebo (el 2.o hueco de "bpk3"): se usa en un bicho (drink.h).
enum : uint8_t { IT_GOLDEN = 0, IT_PROTEIN, IT_IRON, IT_CARBOS, IT_CHARM, IT_RARECANDY, IT_EGG, IT_CAKE, IT_REVIVE, IT_BALL,
       IT_BERRY_R, IT_BERRY_B, IT_BERRY_G, IT_BERRY_Y, IT_BERRY_P, IT_BERRY_O, IT_LURE, IT_EDRINK,
       IT_SHARD, IT_FOSSIL_LURE, IT_DRAGON_LURE, IT_LEGEND_LURE, IT_COUNT };
static inline bool itemIsLure(uint8_t it) {
  return it == IT_LURE || it == IT_FOSSIL_LURE || it == IT_DRAGON_LURE || it == IT_LEGEND_LURE;
}

// La mochila se guarda por posicion en tres blobs, que NUNCA se alargan: un firmware anterior lee cada uno en
// un buffer de su tamano y getBytes no lee nada de un blob mas largo (se quedaria sin esos objetos). No son
// numeros de equilibrio: cambiarlos es una migracion del guardado.
#define PACK_OLD 10    // "bpack": los objetos de antes (hasta IT_BALL)
#define PACK2_LEN 6    // "bpk2" (v3.2): las 6 bayas de colores
#define PACK3_FIRST 16 // "bpk3" (v3.14): desde IT_LURE, un byte por objeto...
#define PACK3_LEN 8    // ...con 8 huecos fijos: los objetos que vengan despues entran sin alargarlo (sin ese objeto = 0)

// --- trucos del IMU (Tarea 2): lo que restan el enfado y el mareo, en tuning.h

// --- combate: la felicidad del final de un estadio y el botin del jefe (v1.56), en tuning.h

// --- encuentros salvajes (v2.2, encounter.h). Ganar da al que peleo crecimiento, al de casa felicidad y a
// veces un objeto (nunca monedas ni Poke Balls): los numeros en tuning.h. Despues, una Poke Ball lo captura
// seguro: un huevo de su forma base a la mochila, que nace a nivel 1. Perder: se escapa.
#define CAP_EGG_MAX 4   // las entradas de los blobs "cegg2"/"cegg" de antes (v4.17: ya no es un tope de capturas)
// v4.0: "cegg2" = [n, (dex int16 LE, shiny) x CAP_EGG_MAX]; el "cegg" de antes llevaba el dex en un byte
#define CEGG2_LEN (1 + 3 * CAP_EGG_MAX)
#define CEGG_OLD_LEN (1 + 2 * CAP_EGG_MAX)
// v4.14 (huevos v2): los huevos conocidos de la mochila (de captura y los herederos de una muerte), con su especie,
// su tirada shiny y su origen, en el orden en que llegaron. v4.14-v4.16 los guardaban en "cegg3" = [n, (dex int16
// LE, shiny, origen) x CEGG3_N] (37 bytes). v4.17: la lista entera va en "cegg4" = [n, (dex int16 LE, shiny, origen)
// x KEGG_MAX] (121 bytes); "cegg3" (las CEGG3_N primeras) y "cegg2" (los de captura de esas, CAP_EGG_MAX como mucho)
// se siguen escribiendo como espejos para un firmware de antes, con CEGG_MIRROR en su n (saveKnownEggs). Fijan el
// tamano de lo guardado: no van en tuning.h
#define CEGG3_N 9
#define CEGG3_LEN (1 + 4 * CEGG3_N)
#define KEGG_MAX 30
#define CEGG4_LEN (1 + 4 * KEGG_MAX)
#define CEGG_MIRROR 0x80  // en el n de "cegg3"/"cegg2": lo escribio v4.17+ (espejo de "cegg4"); sin el, un firmware de antes
static_assert(KEGG_MAX >= EGG_MAX, "la lista de conocidos cubre la mochila entera");
static_assert(KEGG_MAX < CEGG_MIRROR, "el n de los espejos lleva la marca aparte");
static_assert(CAP_EGG_MAX <= CEGG3_N, "el espejo de captura sale del de la lista");
// EGO_CAP / EGO_HEIR (el origen de un huevo conocido): box.h (v4.16: tambien el de un huevo de la caja)
// cual sale de la mochila (EGG_PICK_*): eggpick.h
// v4.0: la Pokedex de criados (y la de shinies) es un bitmap de DEX_BYTES bytes ("dexr2" / "dexs2"); antes de
// v4.0 eran 19 bytes (151 bits) en "dexreg" / "dexsh". Fija el tamano de lo guardado: no va en tuning.h
#define DEX_BYTES ((DEX_COUNT + 8) / 8)
#define DEX_OLD_BYTES 19
// el estado del encuentro de hoy (flags de "enc")
enum : uint8_t { ENCF_SHINY = 1, ENCF_EXCL = 2, ENCF_WON = 4 };
// por que no se puede lanzar la Poke Ball
enum : uint8_t { CAP_OK = 0, CAP_NO_BALL, CAP_NO_ROOM, CAP_NONE };
// el Cebo (v3.14, useLure): se puede usar o por que no. LURE_BUSY = el inicial por elegir o una despedida o un
// Revivir en casa; LURE_ENC = ya hay un salvaje en el patio; LURE_LOCKED = grupo especial aun bloqueado (v4.19)
enum : uint8_t { LURE_OK = 0, LURE_NONE, LURE_BUSY, LURE_NO_CLOCK, LURE_NO_FIGHTER, LURE_ENC, LURE_LOCKED };
// la Bebida energetica (v3.33, drinkWhy): se puede tomar o por que no. DRW_NOPET = un huevo o el hueco vacio;
// DRW_BUSY = una despedida, el Revivir o la ceremonia
enum : uint8_t { DRW_OK = 0, DRW_NONE, DRW_NOPET, DRW_BUSY, DRW_ASLEEP, DRW_NO_CLOCK };

// lo que dio ganar (o perder) a un bicho salvaje (encounterDone)
struct EncReward {
  bool won;
  uint8_t item;      // el objeto que solto (a la mochila), o IT_COUNT
  bool itemLost;     // no cabia en la mochila
  uint16_t lvBefore, lvAfter;  // el nivel del que peleo
  uint8_t joy;       // felicidad del de casa
};

// --- estadios: 8 estadios tematicos, cada uno con su jefe, que combate un equipo ordenado de 1 a 4
// bichos (el de casa y/o los de la caja). stage.h define los mismos valores: de ahi los #ifndef.
// Vencer al jefe da la medalla del estadio (del jugador, para siempre) y, una vez al dia por estadio,
// el premio del jefe: a cada bicho del equipo STAGE_GROW_MIN minutos de crecimiento y STAGE_BOND de
// vinculo (fuera del tope diario), y un objeto de la tabla del botin, envuelto en casa (tuning.h)
#ifndef STAGE_COUNT
#define STAGE_COUNT 8
#endif
#ifndef HARD_COUNT
#define HARD_COUNT 8   // backlog #7: los gimnasios expertos (stage.h, HARD_STAGES)
#endif
#ifndef STAGE_ALL
#define STAGE_ALL (STAGE_COUNT + HARD_COUNT)  // un solo indice: 0-7 normales, 8-15 expertos
#endif
#define STAGE_LOOT_MAX 2  // objetos del jefe que caben en StageReward (HARD_LOOT_N, tuning.h, como mucho)
#ifndef TEAM_MAX
#define TEAM_MAX 4
#endif
// teamSlotOf (v3.0): los de casa son TEAM_HOME0 + su hueco (0..BOX_SLOTS-1 = su hueco de la caja;
// -1 = nadie). TEAM_HOME (el de antes) es el hueco 0. No se guarda: "team" son uids
#define TEAM_HOME0 100
#define TEAM_HOME1 101
#define TEAM_HOME TEAM_HOME0
static inline bool teamIsHome(int8_t k) { return k >= TEAM_HOME0 && k < TEAM_HOME0 + HOME_SLOTS; }
static inline uint8_t teamHomeSlot(int8_t k) { return (uint8_t)(k - TEAM_HOME0); }
static_assert(STAGE_COUNT <= 8, "las medallas de estadio caben en un byte");
static_assert(HARD_COUNT <= 8, "las medallas expertas caben en un byte (\"bdg2\")");
static_assert(HARD_LOOT_N >= 1 && HARD_LOOT_N <= STAGE_LOOT_MAX, "StageReward guarda STAGE_LOOT_MAX objetos");
static_assert(TEAM_HOME0 >= BOX_SLOTS, "TEAM_HOME0 no es un hueco de la caja");
static_assert(PAL_SLOTS == HOME_SLOTS, "\"pal\" guarda un hueco por cada uno de casa");
static_assert(UPG_SLOTS == HOME_SLOTS, "\"upg\" guarda un hueco por cada uno de casa");
static_assert(GYMS_SLOTS == HOME_SLOTS, "\"gyms\" guarda una sesion por cada hueco de casa");
static_assert(DRINK_SLOTS == HOME_SLOTS, "\"edrk\" guarda una bebida por cada hueco de casa");
static_assert(BED_MORNING_MIN_SLEEP <= 0xFFFF, "UpgSlot::sleptMin es de 16 bits");

// lo que dio el final de un estadio (stageDone)
struct StageReward {
  bool paid;      // se pago el premio del jefe (vencido y aun no pagado hoy)
  bool newBadge;  // la medalla del estadio es nueva
  uint8_t item;   // el objeto del jefe (envuelto en casa), o IT_COUNT
  uint8_t item2;  // backlog #7: el segundo objeto de un jefe experto (HARD_LOOT_N), o IT_COUNT
  uint8_t joy;    // felicidad dada al bicho de casa (la del combate de practica: una vez por hora)
  uint8_t pets;   // bichos del equipo que recibieron el premio
  uint16_t coins; // monedas que entraron (50 la primera vez, 10 las repeticiones del dia; 100 / 20 en una
                  // experta; 0 si no hubo)
};

// Pet (v3.0) = el jugador + el bicho de casa que tiene el FOCO. Lo heredado de PetLife (pet.fullness,
// pet.uid...) es siempre el hueco focusSlot; el otro hueco esta en `other`. focus(s) intercambia los dos
// bloques enteros. Reglas:
// - save() y load() no dependen del foco: el hueco 0 va a las claves de siempre y el 1 a "hm1".
// - Solo las entradas de arriba cambian el foco por dentro (tick, update, syncClock, addSteps, store,
//   wake, boxBoot, stageDone, encounterDone, shaken, wakeGrumpy, sleepDeferred), siempre con FocusGuard,
//   que lo deja como estaba. La UI lo cambia con focus() solo cuando no hay nada abierto (uiFocus).
// - Nada guarda una referencia a un campo de PetLife a traves de un cambio de foco.
class Pet : public PetLife {
public:
  // --- los dos huecos de casa
  PetLife other = vacantPetLife();  // el hueco que no tiene el foco (vacio hasta que se carga)
  uint8_t focusSlot = 0;      // el hueco de casa que es "pet" ahora (0 o 1)
  void focus(uint8_t s);      // intercambia el foco (no guarda nada)
  // los dos huecos sin mover el foco (el patio dibuja los dos asi)
  const PetLife &home(uint8_t s) const { return (s & 1) == focusSlot ? (const PetLife &)*this : other; }
  PetLife &slotRef(uint8_t s) { return (s & 1) == focusSlot ? (PetLife &)*this : other; }
  // f() con el foco en el hueco s, y despues el foco vuelve a donde estaba
  template <typename F> void onSlot(uint8_t s, F f) {
    FocusGuard g(*this, s);
    if (g.ok) f();  // (una reentrada a otro hueco no hace nada: nunca sobre el bicho equivocado)
  }
  // el foco en el hueco s mientras vive (RAII). Anidar uno con OTRO hueco es un error (las referencias
  // de la de fuera quedarian cambiadas): se avisa, no se cambia el foco y ok queda a false (quien lo usa
  // se salta lo suyo). En el PC, ademas, abort() (salvo focusStrict = false)
  struct FocusGuard {
    Pet &p;
    uint8_t prev;
    bool moved;
    bool ok;
    FocusGuard(Pet &pp, uint8_t s);
    ~FocusGuard();
    FocusGuard(const FocusGuard &) = delete;
    FocusGuard &operator=(const FocusGuard &) = delete;
  };
  uint8_t focusDepth = 0;     // FocusGuard activos (el aviso de reentrada)
  uint16_t focusErrors = 0;   // reentradas detectadas (pruebas y STATS)
  bool focusStrict = true;    // en el PC una reentrada para las pruebas (abort); la que lo prueba lo quita
  // cuantos huecos de casa tienen un bicho nacido / estan vacios
  uint8_t homeHatched() const { return (uint8_t)(home(0).hatched() + home(1).hatched()); }
  uint8_t homeVacant() const { return (uint8_t)(home(0).isVacant() + home(1).isVacant()); }
  int8_t vacantSlot() const { return home(0).isVacant() ? 0 : home(1).isVacant() ? 1 : -1; }  // el primero, o -1
  int8_t slotOfUid(uint32_t id) const;  // hueco de casa con ese uid (nacido), o -1
  // la casa duerme: algun bicho nacido y todo lo que no es un hueco vacio, dormido (el amplificador, el
  // autoguardado y el ritmo de dibujo; un huevo cuenta como despierto, como antes)
  bool homeAsleep() const;

  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  uint8_t dexReg[DEX_BYTES] = { 0 };       // pokedex de criados (bitmap de DEX_COUNT bits, "dexr2")
  uint8_t dexShinyReg[DEX_BYTES] = { 0 };  // criados en version shiny ("dexs2")
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  uint16_t lastMilestone = 0;  // hito de racha ya celebrado
  uint16_t gameHi = 0;     // record del minijuego (del jugador)
  uint16_t strHi = 0;      // record de golpes del saco de aporrear (hasta v3.28; ya no se usa, se guarda tal cual en "shi")
  uint16_t swingHi = 0;    // v3.29: record de puntos del saco que se balancea ("swh")
  uint16_t comboHi = 0;    // v3.29: record de golpes acertados de los combos ("cbh")
  uint16_t zenHi = 0;      // record de la cascada: decimas de segundo en la franja (v1.43)
  uint16_t guardHi = 0;    // v4.11: record de puntos del bloqueo ("gdh")
  uint16_t dashHi = 0;     // record de la carrera: filas esquivadas (v1.44)
  // pasos (del jugador: sobreviven a un huevo nuevo y a un reinicio)
  uint32_t stepsToday = 0;   // desde la medianoche local (el mismo dia que la racha)
  uint32_t stepsTotal = 0;   // de toda la vida
  uint32_t stepDay = 0;      // dia al que pertenecen stepsToday y los topes diarios
  uint8_t findsToday = 0;    // hallazgos de hoy, al azar y regalos de las metas
  uint8_t bonusFindsToday = 0;  // de ellos, regalos de las metas (fuera de FINDS_PER_DAY)
  uint8_t stepJoyToday = 0;  // felicidad ganada hoy caminando (STEP_JOY_DAY_CAP)
  uint32_t goalDay = 0;      // ultimo dia en que se alcanzo una meta
  uint8_t goalTier = 0;      // metas alcanzadas ese dia (0..STEP_GOAL_TIERS)
  uint8_t items[IT_COUNT] = { 0 };  // mochila; items[IT_CHARM] es 0 o 1

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles): el bicho del foco
  void feed();              // la baya normal (gratis)
  // v3.2: da de comer FOOD_* (food.h) y gasta su objeto solo si se aplica; false = no pudo comer (no gasta nada)
  bool canFeed(uint8_t food) const;
  bool feedFood(uint8_t food);
  bool eatCake();  // una tarta de la mochila (v1.54): false si no hay o no puede comer
  uint8_t playResult(uint8_t score);  // recompensa del minijuego (entrena VEL); devuelve lo que subio VEL
  // v3.29: los juegos de FUE (STR_SWING el saco que se balancea, STR_COMBO los combos) con sus puntos; devuelve
  // lo que subio FUE
  enum : uint8_t { STR_SWING = 0, STR_COMBO };
  uint8_t trainStrength(uint8_t game, uint16_t score);
  // cascada completa (entrena DEF y lava), v1.43; driftTenths: la parte con la franja moviendose,
  // que vale mas DEF (v1.47; v4.11: en la misma cifra, ZEN_DRIFT_WEIGHT)
  uint8_t zenResult(uint16_t focusTenths, uint16_t driftTenths = 0);
  uint8_t guardResult(uint16_t score);      // bloqueo (entrena DEF), v4.11; devuelve lo que subio DEF
  uint8_t dashResult(uint16_t dodged);      // carrera en trineo (entrena VEL), v1.44

  // dispara la transformacion del del foco (target = 0 elige automaticamente; >0 exige que sea una rama valida)
  void evolve(int16_t target = 0);
  // true si la ultima llamada a evolve() regalo un huevo de Shedinja (Nincada -> Ninjask con hueco en la mochila)
  bool lastEvolveGaveShedinja = false;
  void play();
  void toggleLight();  // dormir / despertar
  // --- la noche (v1.63). Hora local 0-23 de lastSeenEpoch, -1 sin reloj
  static int hourAt(uint32_t epoch) { return epoch ? (int)((epoch / 3600) % 24) : -1; }
  int localHour() const { return hourAt(lastSeenEpoch); }
  // de SLEEPY_HOUR a WAKE_HOUR: tiene sueño despierto, dormido baja lento, acostarlo da vinculo
  static bool nightHour(int h) { return h >= SLEEPY_HOUR || (h >= 0 && h < WAKE_HOUR); }
  // v4.37: lo que baja la comida en el minuto de vida `age` (FOOD_DRAIN puntos cada FOOD_DRAIN_EVERY min, repartidos)
  static uint8_t foodDrainAt(uint32_t age) {
    return (uint8_t)(age * FOOD_DRAIN / FOOD_DRAIN_EVERY - (age - 1) * FOOD_DRAIN / FOOD_DRAIN_EVERY);
  }
  // v4.37: dormido de BED_HOUR a WAKE_HOUR no se crece (ni en vivo ni apagado). Una siesta o sin reloj, si
  bool growsNow(int h) const { return !(sleeping && bedHour(h)); }
  static bool bedHour(int h) { return h >= BED_HOUR || (h >= 0 && h < WAKE_HOUR); }  // se duerme solo
  // despierto con sueño: la UI pone el globo con "zzz" y "Tiene sueño..."
  bool sleepyOf(const PetLife &l) const { return !l.sleeping && !l.isEgg() && !l.busyEnding() && !starterPick && nightHour(localHour()); }
  bool sleepy() const { return sleepyOf(*this); }
  // noche de una hora: de WAKE_HOUR a WAKE_HOUR del dia siguiente (0 sin reloj)
  static uint32_t nightId(uint32_t epoch) { return epoch > WAKE_HOUR * 3600UL ? (epoch - WAKE_HOUR * 3600UL) / 86400 + 1 : 0; }
  // la UI lo pone mientras hay un juego, combate, evolucion o movimiento de la caja: no se duerme solo
  // en mitad (lo hara al acabar)
  bool nightHold = false;
  // alguno se desperto solo por la mañana con la placa encendida: la UI lo lee una vez y suena (SFX_MORNING)
  bool morningWake = false;
  void clearPoops();  // v3.1: sin cacas (cascada entera)
  bool cleanPoop(uint8_t slot);  // tocar una caca: false si no hay o no se puede (ceremonia, huevo)
  void caress();  // tocar al bicho
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  // un huevo en el hueco del foco: el que esperaba en su incubadora, o uno nuevo (que se sortea ahora).
  // No mira la mochila: quien libera el hueco usa freeHome(). saveNow=false solo marca el guardado (pasos)
  // heir (v1.60): la especie del huevo que deja un bicho al morir (0 = la que salga en el sorteo)
  // shinyForce (v2.2): el huevo de una captura, con su especie (heir) y su tirada shiny (0/1; -1 = sortear)
  // origin (v4.14): EGO_CAP / EGO_HEIR marcan eggCap / eggHeir; 0 = como antes (shinyForce >= 0 es de captura,
  // si no heir > 0 es heredero)
  void newEgg(bool saveNow = true, int16_t heir = 0, int8_t shinyForce = -1, uint8_t origin = 0);
  void release();  // soltar (pulsacion larga + confirmar)
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado (a los dos huecos)
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  // muerte por abandono (v1.60). startDying: se esta muriendo (tambien serie DIE); el tiempo se
  // para y la UI pregunta. revive gasta un Revivir; letGo empieza la ceremonia del final
  void startDying();
  bool revive();
  void letGo();
  // Revivir a mano: los de la mochila y los que aun esperan envueltos (muriendose no se abren regalos)
  uint8_t revivesOwned() const;
  // huevos limitados (v1.40): los tuyos son los de la mochila mas los que esperan en las incubadoras
  uint8_t eggsOwned() const { return items[IT_EGG] + (home(0).eggHeldFlag ? 1 : 0) + (home(1).eggHeldFlag ? 1 : 0); }
  bool boxHasPets() const;  // algun hueco con un bicho (v4.16: los huevos de la caja no cuentan: alguien que pelee)
  bool boxHasAny() const;   // v4.16: algun hueco con un bicho o un huevo (la regla del huevo de regalo)
  // al soltar sin huevos: false = solo el hueco vacio, true = ademas un huevo de regalo a la mochila
  // (v1.55: un huevo envuelto tambien cuenta; v3.0: y solo si el otro hueco de casa esta vacio; v4.16: un huevo en
  // la caja tambien es un huevo tuyo)
  bool releaseGivesEgg() const { return !eggsOwned() && !giftEggs() && !boxHasAny() && other.isVacant(); }
  // regalos sin abrir (v1.55), el primero es el que se abre
  uint8_t giftCount() const { return giftN; }
  uint8_t giftItem(uint8_t i) const { return i < giftN ? gifts[i] : (uint8_t)IT_COUNT; }
  uint8_t giftEggs() const;
  bool canOpenGift() const { return giftN && !isEgg() && !sleeping && !busyEnding() && !starterPick; }
  // abre el primero: a la mochila, el bicho se alegra (corazon) y sale el aviso "REGALO!". Devuelve el
  // objeto (IT_COUNT si no se pudo abrir). *full: no cabia en la mochila y el regalo sigue ahi
  uint8_t openGift(bool *full = nullptr);
  bool addGift(uint8_t it);  // un regalo nuevo (serie GIFT y pruebas); false = cola llena
  // hueco vacio: el boton "Abrir un huevo" (uno de la mochila al hueco del foco). v4.14: pick = cual (el selector
  // de huevos): un indice de la lista de conocidos, EGG_PICK_MYSTERY o EGG_PICK_FIRST. Uno que no hay: false
  bool hatchFromBag(int8_t pick = EGG_PICK_FIRST);
  // v4.18: abrir un huevo de la mochila en el hueco s; si s esta ocupado pero la caja tiene hueco libre, guarda
  // primero al de casa s en el primer hueco vacio de la caja y pone el huevo en s
  bool canHatchFromBagTo(uint8_t s) const {
    if (s >= HOME_SLOTS || !items[IT_EGG] || starterPick || home(s).busyEnding()) return false;
    if (home(s).isVacant()) return true;
    int8_t k = boxFirstEmpty();
    return k >= 0 && canStore((uint8_t)k, s);
  }
  bool hatchFromBagTo(uint8_t s, int8_t pick = EGG_PICK_FIRST);
  uint8_t eggCracksOf(const PetLife &l) const { return yardEggOf(l) ? eggCracksFor(eggMinutesLeftOf(l), l.eggCap) : l.eggTaps; }
  uint8_t eggCracks() const { return eggCracksOf(*this); }
  // el huevo del patio (v2.0, Y3; eggtimer.h). La UI pone timedEggs antes de begin(): cada huevo
  // que llega a casa se pone en el patio y eclosiona solo a las 2 h reales (el de una captura, a los 30 min;
  // las sacudidas lo adelantan, hasta la mitad de su tiempo). El inicial y uno a medias del sistema de antes (sin "yegg") siguen con los 3 toques.
  bool timedEggs = false;
  bool yardEggOf(const PetLife &l) const { return timedEggs && l.isEgg() && !l.vacant && !starterPick && l.eggPlaced; }
  bool yardEgg() const { return yardEggOf(*this); }
  uint16_t eggMinutesLeftOf(const PetLife &l) const { return ::eggMinutesLeft(l.eggPlaced, lastSeenEpoch, l.eggSaved, l.eggCap); }
  uint16_t eggMinutesLeft() const { return eggMinutesLeft(lastSeenEpoch); }
  uint16_t eggMinutesLeft(uint32_t epoch) const { return ::eggMinutesLeft(eggPlaced, epoch, eggSaved, eggCap); }
  void dbgEggElapsed(uint32_t min);  // serie EGGT <min>: como si se hubiera puesto hace min minutos
  void hatchNow();                   // serie HATCH: el huevo de casa eclosiona ya (tambien el del patio)
  // serie EGGD <dex> y renderizador (v2.4): el huevo de casa lleva a dex (para ver su color); no guarda
  void dbgEggSpecies(int16_t dex);
  // primera partida: el jugador elige inicial (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex);
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void dbgSetAge(uint32_t m) { ageMinutes = m; save(); }  // serie AGE (pruebas)
  void dbgClearGifts() { giftN = 0; }  // renderizador: cada escena empieza sin regalos
  void dbgAddPoop() { addPoop(); }  // serie POOP y renderizador
  void dbgDyingMin(uint8_t m) {  // serie DYING <min> (v1.64): minutos ya pasados muriendose
    if (!dying) return;
    dyingMin = m > REVIVE_LIMIT_MIN ? REVIVE_LIMIT_MIN : m;
    save();
  }
  // serie NEGLECT <min>: adelanta la cuenta. Hasta BOND_FADE_MIN, el vinculo como si llevara m minutos
  // apagandose; por encima, vinculo 0 y m - BOND_FADE_MIN minutos hacia la muerte
  void dbgNeglect(uint16_t m);
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  int16_t pickEggSpecies();        // publica para poder simular tiradas (EGGS)

  // racha / vinculo / nombre
  void rename(const char *name);
  void setTrainerName(const char *name);
  void setTrainerAvatar(uint8_t avatar);
  char trainerName[12] = "";  // nombre del jugador para Enlace (NVS "tname", max 11 + NUL)
  uint8_t trainerAvatar = 0;  // 0 = chico, 1 = chica (NVS "tava")
  // celebraciones pendientes (v1.30, fx.h): las recoge la UI, que decide cuando se ven y
  // cuanto duran. takeMilestone = dias del hito; las medallas (v3.4), takeMedalNews
  uint16_t takeMilestone() { uint16_t d = milestoneNew; milestoneNew = 0; return d; }
  bool takeDiedNow(uint8_t s) { PetLife &l = slotRef(s); bool d = l.diedNow; l.diedNow = false; return d; }
  int careBonus() const;  // mejora del huevo por racha + vinculo
  int shinyOdds(bool charm) const;  // denominador de la tirada shiny del huevo

  // --- medallas del jugador (v3.4, medals.h). 19 medallas con Bronce / Plata / Oro; cada tramo paga sus
  // monedas (MEDAL_COINS) una vez, fuera del tope diario. Los bichos cuentan una vez cada uno (PetLife::counted).
  // Se miran en cada tick y al principio de cada save(), que escribe "pm" antes que "cn": un corte puede
  // perder un pago, nunca pagarlo dos veces
  uint32_t medalValue(uint8_t i) const;    // lo que mide la medalla i ahora (contador o estado)
  uint8_t medalTierPaid(uint8_t i) const { return i < MEDAL_COUNT ? pm.tier[i] : 0; }  // tramo pagado (0..3)
  uint16_t medalTiersTotal() const;        // tramos conseguidos entre todas (0..63)
  // los banners que esperan (uno por medalla, fundidos); la UI los recoge con la pantalla a la vista
  bool takeMedalNews(MedalNews *out);
  uint8_t medalNewsPending() const { return medalNewsN; }
  bool medalsReady() const { return pmReady; }
  bool medalsMigratedNow() const { return pmMigrated; }  // este arranque conto la partida de antes (serie)
  void dbgMedalCount(uint8_t i, uint16_t v);  // serie MEDAL i v: el contador de una de bicho o de evento
  void dbgRegister(int16_t dex, bool sh = false) { registerSpecies(dex, sh); }  // renderizador y pruebas
  void dbgClearMedalNews() { medalNewsN = 0; }  // renderizador: cada escena sin banners pendientes
  // pruebas y renderizador (v3.15): un tramo pagado a mano, como una partida vieja cobrada con umbrales mas bajos
  void dbgMedalTierSet(uint8_t i, uint8_t tier) { if (i < MEDAL_COUNT) pm.tier[i] = tier > MEDAL_TIERS ? MEDAL_TIERS : tier; }
  // renderizador: contadores a 0 y cada tramo ya alcanzado, ya pagado (una escena no cobra lo de la anterior)
  void dbgMedalsQuiet() {
    pmClear(pm);
    for (uint8_t i = 0; i < MEDAL_COUNT; i++) pm.tier[i] = medalTierOf(i, medalValue(i));
    medalNewsN = 0;
  }
  void medalsUpdate();                     // cuenta a los de casa y paga los tramos nuevos (sin escribir)
  uint8_t legacyBitsOf(uint32_t id) const { return pmLegacyBits(pm, id); }

  // --- monedas (v2.0, Y4; economy.h). Las claves de la NVS que faltan valen 0 (partidas de antes)
  uint16_t coins = 0;          // "cn": la cartera, 0..COIN_MAX
  uint32_t yardOwned = 0;      // "ybgO2" (u32; antes "ybgO", u16): bit n = mapa n comprado (del jugador, sirve para todos los bichos)
  uint8_t yardChosen = 0;      // "ybg": 0 = el inicial (YARD_MAP_START); si no, el mapa n (solo uno que se tenga)
  // suma n; capped = cuenta para el tope diario (ECO_DAILY_CAP; minijuegos y estadios repetidos), si no
  // (primeras veces, metas de pasos) entra entera. Devuelve lo que de verdad entro (tope diario y COIN_MAX)
  uint16_t addCoins(uint16_t n, bool capped);
  void setCoins(uint16_t n) { coins = n > COIN_MAX ? COIN_MAX : n; save(); }  // serie COINS (pruebas)
  bool spendCoins(uint16_t n);  // false si no hay tantas (no toca nada); guarda
  // comprar un objeto de la mochila: false si no se vende, no hay monedas o no cabe (itemCap); guarda
  bool buyItem(uint8_t itemId);
  bool ownsMap(uint8_t n) const;  // 1..YARD_MAPS: comprado, o el inicial (el prado)
  bool buyMap(uint8_t n);         // false si ya es suyo, no existe o no hay monedas; guarda
  // v3.20 mejoras de casa (upgrade.h, docs/HOME_AND_PALS.md): contrato que usan el patio y la tienda
  uint8_t upgTier(uint8_t line) const { return line < UPG_LINES ? upgTiers[line] : 0; }  // 0..UPG_TIERS
  bool buyUpgrade(uint8_t line);  // el siguiente nivel; false si upgCheck no da UB_OK (no toca nada); guarda
  // v3.22 los dos bichos juntos (docs/HOME_AND_PALS.md, PALS): el patio decide las escenas; aqui solo los premios,
  // con su tope diario por bicho (uid + dia). Devuelven el JOY dado (0 si ya cobro hoy, sin reloj, o el hueco no
  // es un bicho despierto).
  uint8_t palPlayPerk(uint8_t slot);   // tras una escena de juego: PAL_PLAY_JOY, PAL_PLAY_PAY_DAY al dia
  uint8_t palCheerPerk(uint8_t slot);  // al animado (el triste): PAL_CHEER_JOY, PAL_CHEER_DAY al dia
  void palSceneSeen();                 // una escena de juego o un animo vistos: cuenta para la medalla Companeros
  // v3.22, fuera del contrato: los contadores diarios de cada hueco (con el uid de su bicho, NVS "pal")
  PalSlot palSlots[HOME_SLOTS] = {};
  PalSave palSaved = {};  // lo ultimo escrito en "pal" (save() no lo repite)
  bool palHave = false;
  const PalSlot &palSlotOf(uint8_t s) const { return palSlots[s & 1]; }  // serie PALC y pruebas
  uint8_t palPerk(uint8_t slot, uint8_t joyGain, uint8_t dayMax, bool cheer);  // palPlayPerk / palCheerPerk
  bool savePal();                 // "pal" (si cambio); false si no se pudo escribir
  bool takeHomeEvt(HomeEvt &e);   // saca el siguiente evento de casa para la UI; false si no hay
  void dbgSetUpgTier(uint8_t line, uint8_t tier);  // serie UPG
  uint8_t upgTiers[UPG_LINES] = {};  // nivel de cada linea (NVS "upg")
  // v3.20, fuera del contrato: los contadores de cada hueco de casa (con el uid de su bicho, en "upg"), los minutos
  // de gimnasio hacia el siguiente punto (solo RAM) y la cola de eventos para la UI
  UpgSlot upgSlots[HOME_SLOTS] = {};
  uint8_t gymMin[HOME_SLOTS] = {};
  HomeEvtRing homeEvts;
  UpgSave upgSaved = {};             // lo ultimo escrito en "upg" (save() no lo repite)
  bool upgHave = false;
  const UpgSlot &upgSlotOf(uint8_t s) const { return upgSlots[s & 1]; }  // serie UPG y pruebas
  uint8_t gymMinutes(uint8_t s) const { return gymMin[s & 1]; }
  UpgSlot *upgSlotNow();             // los contadores del foco (de cero si cambio el uid); nullptr sin bicho
  void upgSleepReset();              // empieza (o se corta) un sueno: la cuenta de la noche, a 0
  void homeMinute(int h, uint32_t day, bool live, uint32_t epoch = 0);  // gimnasio y juguete: un minuto despierto del foco (epoch: el de ese minuto, para la bebida)
  bool saveUpg();                    // "upg" (si cambio); false si no se pudo escribir
  // --- usar los muebles a mano (furn_use.h): el patio toca el juguete o el gimnasio y elige al bicho del hueco s
  uint8_t furnPetWhy(uint8_t s) const;          // FU_OK si puede usar un mueble (nacido, despierto, sin final ni sesion)
  uint8_t toyTap(uint8_t s, uint32_t nowMs, uint8_t *joyOut);  // juega con el juguete: FU_*; joyOut = JOY dado
  uint8_t gymSessCan(uint8_t s) const;          // FU_OK si puede empezar una sesion (FU_CAP, FU_TIRED...)
  uint8_t gymSessStart(uint8_t s, uint8_t hours);  // empieza una sesion de hours h (GYM_SESSION_HOURS): FU_*
  bool gymSessStop(uint8_t s);                  // la para (con lo ganado); false si no corria
  bool gymSessOn(uint8_t s) const;              // corre una sesion para el bicho del hueco s (despierto)
  uint16_t gymSessMinLeft(uint8_t s) const;     // minutos que le faltan (0 sin sesion)
  bool takeGymSummary(uint8_t s, GymSess *out); // una sesion acabada con su resumen sin ver: lo da y lo olvida
  const GymSess &gymSessOf(uint8_t s) const { return gymSess[s & 1]; }  // serie GYMS y pruebas
  GymSess gymSess[HOME_SLOTS] = {};
  GymsSave gymsSaved = {};  // lo ultimo escrito en "gyms" (save() no lo repite)
  bool gymsHave = false;
  bool toyTapHave[HOME_SLOTS] = {};       // solo RAM: el ultimo juego tocado de cada hueco (uid y millis)
  uint32_t toyTapUid[HOME_SLOTS] = {};
  uint32_t toyTapMs[HOME_SLOTS] = {};
  void gymSessMinute(uint32_t epoch);  // la sesion del foco hasta epoch (tick y repaso apagado)
  void gymSessStepOf(uint8_t s, uint32_t epoch);  // la del hueco s, sobre su bicho (sin mover el foco)
  void gymSessSweep();                 // corta las sesiones de un bicho que ya no puede (dormido, final, otro uid)
  bool saveGyms();                     // "gyms" (si cambio); false si no se pudo escribir
  void gymSessRebase(uint32_t oldNow, uint32_t now);  // el reloj fue hacia atras: las sesiones siguen desde now
  bool homeCanFight(uint8_t s) const { return home(s).canBattle() && !gymSessOn(s); }  // (entrenando, no pelea)
  // --- la Bebida energetica (v3.33, drink.h). Una por hueco de casa (el uid de su bicho y la hora en que la tomo,
  // NVS "edrk"); el resto de las bajadas lentas, solo RAM. TODA bajada de ENE pasa por eneDrop / eneCut
  DrinkSlot drinkSlots[HOME_SLOTS] = {};
  uint8_t drinkAcc[HOME_SLOTS] = {};
  DrinkSave drinkSaved = {};  // lo ultimo escrito en "edrk" (save() no lo repite)
  LinkDaySave linkDay = {};   // v4.31: topes diarios de Enlace (NVS "lnk")
  bool drinkHave = false;
  uint8_t drinkWhy(uint8_t s) const;          // DRW_OK si el bicho del hueco s puede tomarla ahora (o por que no)
  uint8_t drinkPhaseOf(uint8_t s) const;      // DRK_NONE / DRK_FULL / DRK_SLOW del bicho del hueco s ahora
  uint16_t drinkMinLeftOf(uint8_t s) const;   // minutos que le quedan a su bebida (las dos fases), 0 sin ella
  uint16_t drinkPhaseMinLeftOf(uint8_t s) const;  // minutos que le quedan a la fase en curso
  void setDrinks(uint8_t n) { items[IT_EDRINK] = n > ENERGY_DRINK_MAX ? ENERGY_DRINK_MAX : n; save(); }  // serie DRINK <n>
  bool gymHourFits(uint8_t hours) const { return gymsHourFits(hours, gymsMinToBed(lastSeenEpoch)); }
  void chooseMap(uint8_t n);      // 0 = el inicial; un mapa que no es suyo se ignora; guarda
  // el mapa que toca de verdad: el elegido si es suyo, si no el del bioma
  uint8_t yardMapWanted() const { return yardChosen && ownsMap(yardChosen) ? yardChosen : YARD_MAP_START; }
  uint16_t coinsEarnedToday() const;  // lo contado hoy para el tope diario

  // --- viajes y coleccion (v2.0, Y5; travel.h). Viaja un bicho de la CAJA (los de casa nunca), de uno en
  // uno para toda la partida, a un mapa que se tenga, 1 / 3 / 8 h de tiempo real (tier 0..2). Mientras
  // esta fuera su hueco no se puede despertar, ni guardar encima, ni llevar al equipo. Al cumplirse (en
  // el tick, o al arrancar si paso con la placa apagada) vuelve solo: monedas, crecimiento, objeto,
  // recuerdo y un resultado sin ver (takeTravelResult). Sin hora (RTC sin poner) no se puede salir.
  bool canTravel(uint8_t slot, uint8_t dest, uint8_t tier) const;
  bool startTravel(uint8_t slot, uint8_t dest, uint8_t tier);  // guarda al momento (un toque)
  bool travelling() const { return trvSlot != TRV_NONE; }
  bool slotTravelling(uint8_t k) const { return trvSlot != TRV_NONE && trvSlot == k; }
  uint8_t travelSlot() const { return trvSlot; }  // TRV_NONE si no hay viaje
  uint8_t travelDest() const { return trvDest; }  // mapa 1..TRV_DESTS
  uint8_t travelTier() const { return trvTier; }  // 0..2
  uint32_t travelStartEpoch() const { return trvStart; }
  uint32_t travelSeed() const { return trvSeed; }
  uint32_t travelSecondsLeft() const { return travelling() ? travelTimeLeft(trvStart, trvTier, lastSeenEpoch) : 0; }
  uint16_t travelMinutesElapsed() const { return travelling() ? travelElapsedMin(trvStart, trvTier, lastSeenEpoch) : 0; }
  void travelCheck();  // lo llama el tick y syncClock: si ya paso el tiempo, termina el viaje
  // el resultado del ultimo viaje sin ver (sobrevive a un reinicio); lo recoge la UI y se olvida
  bool travelResultPending() const { return trvResPending; }
  bool takeTravelResult(TravelResult *out);
  bool peekTravelResult(TravelResult *out) const { if (out && trvResPending) *out = trvResult; return trvResPending; }  // sin olvidarlo
  // coleccion (del jugador): bit id = recuerdo id (0..SOUV_COUNT-1) conseguido
  uint64_t souvenirMask() const { return souvOwned; }  // v3.15: 45 recuerdos, 64 bits (NVS "souv2")
  bool hasSouvenir(uint8_t id) const { return id < SOUV_COUNT && (souvOwned & souvBit(id)); }
  uint8_t souvenirCount() const;
  uint32_t souvenirFoundEpoch(uint8_t id) const { return id < SOUV_COUNT && hasSouvenir(id) ? souvDate[id] : 0; }  // 0 = sin hora
  void setSouvenirMask(uint64_t mask);  // serie SOUV (pruebas): los nuevos se fechan ahora
  void dbgTravelElapsed(uint32_t min);  // serie TRAVELT: el viaje salio hace min minutos MAS
  void travelFinishNow();               // serie TRAVELEND
  uint16_t lastCoins = 0;        // lo ganado en el ultimo minijuego (la UI lo ensena; no se guarda)
  uint16_t goalBannerCoins = 0;  // monedas de las metas cruzadas desde el ultimo banner (takeGoalBanner)

  // --- pasos y mochila (Tarea 1). addSteps() nunca escribe en flash: marca el
  // guardado pendiente y el loop lo vuelca con la pantalla atenuada.
  // v3.0: lo de caminar (felicidad, peso, vinculo, niveles de las metas) llega a cada bicho de casa
  // nacido y despierto, con su propio tope de vinculo; hallazgos, huevos y monedas, una sola vez
  void addSteps(uint32_t n, uint32_t day);  // n pasos contados; day = dayNumber() (0 = sin reloj)
  uint32_t dayNumber() const { return today(); }
  uint32_t stepsOn(uint32_t day) const { return day == stepDay ? stepsToday : 0; }  // "hoy" visto desde day
  uint8_t goalTierOn(uint32_t day) const { return day && goalDay == day ? goalTier : 0; }
  bool goalDoneOn(uint32_t day) const { return goalTierOn(day) > 0; }  // la primera (3000)
  uint8_t randomFindsToday() const { return findsToday - bonusFindsToday; }
  // huevos (v1.39): pasos que faltan para el siguiente (0 = aun sin sortear) y el sorteo
  uint32_t eggStepsLeft() const { return eggAt > eggRem ? eggAt - eggRem : 0; }
  uint16_t eggStepsAt() const { return eggAt; }
  // EGG <n> por serie (pruebas): n huevos en la mochila; con la casa vacia, uno pasa a casa
  void setBagEggs(uint8_t n);
  void setRevives(uint8_t n) { items[IT_REVIVE] = n > ITEM_MAX ? ITEM_MAX : n; save(); }  // serie REVIVES (v1.59)
  // efecto de usar un objeto de la mochila (false = no se pudo: dormido, huevo, no hay)
  bool canUseItem(uint8_t it) const;
  bool useItem(uint8_t it);
  uint16_t itemCount() const;  // objetos en la mochila, amuleto incluido
  // hallazgos pendientes de mostrar (cola en RAM, se pierde al reiniciar; el
  // objeto ya esta en la mochila). full = la mochila estaba llena.
  bool hasFound() const { return foundN > 0; }
  // gift = un regalo (v1.40: el huevo de la despedida o el que llega sin huevos ni caja)
  uint8_t peekFound(bool *full = nullptr, bool *gift = nullptr) const {
    if (full) *full = foundN && foundFull[0];
    if (gift) *gift = foundN && foundGift[0];
    return foundN ? foundQ[0] : (uint8_t)IT_COUNT;
  }
  void popFound();
  // banner de la meta pendiente de mostrar (lo recoge la UI con la pantalla encendida)
  // devuelve la meta (1..STEP_GOAL_TIERS) del banner, la mas alta si se cruzaron varias; 0 = ninguno
  // levels (opcional): niveles que dieron las metas desde el ultimo banner (0 si se cruzaron
  // dormido; con dos bichos, los del que mas subio); el banner los ensena como "+N Lv"
  uint8_t takeGoalBanner(uint8_t *levels = nullptr, uint16_t *coinsOut = nullptr) {
    uint8_t g = goalBanner;
    if (levels) *levels = goalBannerLv;
    if (coinsOut) *coinsOut = goalBannerCoins;
    goalBannerCoins = 0;
    goalBanner = 0;
    goalBannerLv = 0;
    return g;
  }

  // --- combate
  // la felicidad del final de un estadio (+PRACTICE_JOY, como mucho una vez por hora) toca ya
  bool practiceRewardReady() const;
  uint8_t rollBattleItem();  // la tabla del botin: el objeto del jefe (publica para las pruebas)

  // --- estadios. Medallas, dia del premio y equipo son del jugador: sobreviven a eclosiones,
  // finales y movimientos de la caja (solo WIPE los borra)
  // s es el indice unico: 0-7 normales ("bdg"), 8-15 expertos ("bdg2", backlog #7)
  bool hasBadge(uint8_t s) const {
    return s < STAGE_COUNT ? (badges & (1u << s)) != 0 : s < STAGE_ALL && (badges2 & (1u << (s - STAGE_COUNT)));
  }
  uint8_t badgeMask() const { return badges; }    // las normales
  uint8_t badgeMask2() const { return badges2; }  // las expertas
  uint8_t badgeCount() const;                     // normales (la medalla Campeon)
  uint8_t hardBadgeCount() const;                 // expertas (la medalla Campeon experto)
  bool allBadges() const { return badges == (uint8_t)((1u << STAGE_COUNT) - 1); }
  // el 0 siempre; el s con la medalla del s - 1. El primer experto (8), con las 8 normales
  bool stageUnlocked(uint8_t s) const {
    if (s >= STAGE_ALL) return false;
    if (s == 0) return true;
    if (s == STAGE_COUNT) return allBadges();
    return hasBadge(s - 1);
  }
  // estadios cuyo premio del jefe ya se pago hoy (sin reloj, el dia 0 dura hasta tenerlo): normales y expertos
  uint8_t stageRewardMask() const { return stageDay == today() ? stageMask : 0; }
  uint8_t stageRewardMaskH() const { return stageDay == today() ? stageMaskH : 0; }
  bool stageRewardReady(uint8_t s) const {
    if (s < STAGE_COUNT) return !(stageRewardMask() & (1u << s));
    return s < STAGE_ALL && !(stageRewardMaskH() & (1u << (s - STAGE_COUNT)));
  }
  // el ultimo equipo, en orden (TEAM_MAX uids, 0 = vacio). setTeam no escribe en flash: marca el
  // guardado, como addSteps
  const uint32_t *teamUids() const { return team; }
  void setTeam(const uint32_t *uids, uint8_t n);
  // donde esta el bicho de ese uid: TEAM_HOME0/1 (en casa, ese hueco), su hueco de la caja (BOX_OK) o -1
  int8_t teamSlotOf(uint32_t id) const;
  // puede ir en el equipo: uno de casa si canBattle() (v3.12: dormido tambien); uno de la caja, si no esta de viaje
  bool teamCanFight(uint32_t id) const;
  // fin de un estadio (vencido o no), una vez al acabar: la felicidad del combate de practica a los de
  // casa (una vez por hora); vencido, la medalla y, si hoy no se pago, el premio del jefe a cada uid
  // que siga existiendo y un objeto envuelto. Guarda antes de volver. Corte de luz: la marca de
  // "pagado hoy" y la medalla se escriben antes que los premios (se puede perder parte del premio,
  // nunca cobrarlo dos veces)
  // --- Enlace (docs/LINK.md): nombre de entrenador ("tname") y topes diarios ("lnk") ---
  struct PlaydateReward {
    bool rewarded;         // false si ya se alcanzo el tope diario (PLAYDATE_REWARD_CAP_DAY)
    uint8_t joy;           // felicidad al bicho de casa (0 si fue de la caja)
    uint8_t bond;          // vinculo al bicho elegido
    uint16_t growMin;      // minutos de crecimiento al bicho elegido
    uint8_t giftItem;      // regalo gratis (IT_COUNT si sin premio)
    int16_t friendEggDex;  // especie del Huevo de amistad (0 si no salio o mochila llena)
    bool friendEggFull;    // salio Huevo de amistad pero la mochila de huevos estaba llena
  };
  struct PvpReward {
    bool rewarded;      // false si ya se alcanzo el tope diario (PVP_REWARD_CAP_DAY)
    uint8_t pets;       // bichos del equipo que recibieron crecimiento/vinculo
    uint8_t joy;        // felicidad a los bichos de casa del equipo (0 si solo caja)
    uint8_t bond;       // vinculo por bicho del equipo
    uint16_t growMin;   // minutos de crecimiento por bicho del equipo
    uint16_t coins;     // monedas ganadas
  };
  uint8_t playdatesLeftToday() const { return linkPlaydatesLeft(linkDay, today()); }
  uint8_t battlesLeftToday() const { return linkBattlesLeft(linkDay, today()); }
  PlaydateReward playdateDone(uint32_t petUid, int16_t friendDex, uint8_t friendBond, uint8_t friendFavBerry,
                              uint32_t rollSeed, bool deferSave = false);
  PvpReward pvpBattleDone(bool won, const uint32_t *uids, uint8_t n, bool deferSave = false);

  StageReward stageDone(uint8_t stage, bool cleared, const uint32_t *uids, uint8_t n);

  // --- encuentros salvajes (v2.2, encounter.h). Del jugador: sobreviven a eclosiones y finales. "enc" guarda
  // el dia, las tiradas hechas, el salvaje y cuando salio; "cegg" los huevos de captura de la mochila
  void encCheck();           // el tick, syncClock y los pasos: dia nuevo, tiradas, y se va a las 6 h
  bool encCanRoll() const;   // hay alguien con quien pelear (y la partida empezo): de casa o de la caja
  void encTravelRoll(uint16_t hours, uint8_t dest = 0);  // un viaje acaba de volver: su tirada (3 % por hora, usa dest)
  bool encActive() const;    // hay uno en el patio sin pelear (vivo)
  bool encWonPending() const { return encSpawnAt && (encFlags & ENCF_WON); }  // ganado: falta la Poke Ball
  bool encShown() const { return encActive() || encWonPending(); }  // se ve en el patio
  int16_t encDex() const { return encDexV; }
  uint8_t encLevel() const { return encLv; }
  bool encShiny() const { return encFlags & ENCF_SHINY; }
  bool encExclusive() const { return encFlags & ENCF_EXCL; }
  uint8_t encTraining(uint8_t i) const { return i < 3 ? encTr[i] : 0; }
  uint32_t encSpawnEpoch() const { return encSpawnAt; }
  uint16_t encMinutesLeft() const;
  uint8_t encRolledMask() const { return encDay == today() ? encRolled : 0; }  // serie ENC?
  // acaba de salir: la UI lo lee (despierto) y suena SFX_WILD / SFX_LEGEND una vez
  bool encSoundPending() const { return encSound && encShown(); }
  void takeEncSound() { encSound = false; }
  bool encSpawnNow(int16_t dex = 0);   // serie ENC [dex] y renderizador: sale ya (dex 0 = sorteo)
  void encClear();                     // serie ENCEND: se va sin mas
  // el Cebo (v3.14) y cebos especiales (v4.19): IT_LURE (100 % tipo del mapa), IT_FOSSIL_LURE, IT_DRAGON_LURE,
  // IT_LEGEND_LURE (prioridad a no registrados). Solo con hora, sin otro salvaje y con luchador disponible.
  uint8_t lureBlock(uint8_t it = IT_LURE) const;
  bool useLure(uint8_t it = IT_LURE);
  // v4.19: desbloqueos especiales ("unlk") y Fragmentos Fosil
  uint8_t unlockMask() const { return unlocks; }
  bool isUnlocked(uint8_t bit) const { return (unlocks & bit) != 0; }
  uint8_t takeUnlockNews() { uint8_t m = unlockNewsMask; unlockNewsMask = 0; return m; }
  bool takeShardForged() { bool f = shardForgedNews; shardForgedNews = false; return f; }
  bool addFossilShard(bool saveNow = false);  // suma 1 Fragmento Fosil; al llegar a SHARD_FORGE_N forja 1 Cebo Fosil
  void checkUnlocks();                        // comprueba Gimnasio Dragon y tramos de recuerdos+medallas
  int16_t pickTravelEggSpecies(uint8_t dest); // especie normal del tipo del destino (sesgo a lineas incompletas)
  void setUnlocks(uint8_t mask) { unlocks = mask; prefs.putUChar("unlk", unlocks); }
  void dbgEncSet(uint8_t lv, bool sh) {  // renderizador: el nivel y el shiny del que hay
    encLv = lv ? lv : encLv;
    encFlags = sh ? (encFlags | ENCF_SHINY) : (encFlags & ~ENCF_SHINY);
  }
  // fin del combate contra el salvaje (una vez; guarda). Perder: se escapa. Ganar: el premio a los luchadores
  // (1 normal, hasta 2 contra legendarios, v4.19) y queda pendiente de la Poke Ball (encWonPending)
  EncReward encounterDone(bool won, uint32_t fighter, uint32_t fighter2 = 0);
  uint8_t captureBlock() const;        // CAP_OK o por que no
  bool captureWild();                  // la Poke Ball: un huevo de captura a la mochila; guarda
  void releaseWild();                  // sin Poke Ball (o "no"): vuelve a la hierba; guarda
  uint8_t rollWildItem();              // lo que suelta (publica para las pruebas)
  // v4.14: la lista de huevos conocidos de la mochila (captura y herederos) y lo que queda: los misteriosos
  uint8_t knownEggs() const { return kegN; }
  int16_t knownEggSpecies(uint8_t i) const { return i < kegN ? kegDex[i] : 0; }
  bool knownEggShiny(uint8_t i) const { return i < kegN && kegShiny[i]; }
  uint8_t knownEggOrigin(uint8_t i) const { return i < kegN ? kegOrigin[i] : 0; }
  uint8_t mysteryEggs() const { return items[IT_EGG] > kegN ? items[IT_EGG] - kegN : 0; }
  // los de captura (EGO_CAP) de la lista, en su orden: el i-esimo de ellos
  uint8_t captureEggs() const;
  int16_t captureEggSpecies(uint8_t i) const;
  bool captureEggShiny(uint8_t i) const;
  bool addKnownEgg(int16_t dex, uint8_t origin);  // serie KEGG: un huevo conocido a la mochila (con los topes); guarda
  void setBalls(uint8_t n) { items[IT_BALL] = n > ITEM_MAX ? ITEM_MAX : n; save(); }  // serie BALLS
  void setLures(uint8_t n) { items[IT_LURE] = n > ITEM_MAX ? ITEM_MAX : n; save(); }  // serie LURE <n> (v3.14)
  void setBadges(uint8_t mask) { badges = mask; pendingSave = true; }    // serie y renderizador
  void setBadges2(uint8_t mask) { badges2 = mask; pendingSave = true; }  // las expertas (serie BADGES2)
  void clearStageDay() { stageDay = 0; stageMask = 0; stageMaskH = 0; pendingSave = true; }  // premios de hoy otra vez

  // --- trucos del IMU (Tarea 2): sin guardado inmediato. v3.0: a los dos bichos de casa
  void wakeGrumpy();     // agitar con alguno dormido: se despiertan de mal humor
  // agitar con alguno despierto: se marean (o los huevos se tambalean). true: un huevo del patio
  // conto la sacudida (le quito EGG_SHAKE_MIN minutos)
  bool shaken();
  void sleepDeferred();  // boca abajo de noche: a dormir (toggleLight sin guardar al momento)

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  // ultima hora real persistida; sirve para resembrar un RTC que perdio la hora
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();
  void saveNow() { save(); }  // guarda ya, haya cambios o no (el apagado con PWR de la 1.75C, softPowerOff)

  // --- la caja (docs/NEXT_FEATURES.md, Tarea BOX, v1.37; v4.20: progresion de 4 a BOX_SLOTS = 30 huecos,
  // "bcap" en NVS, box0..box29).
  // Guardar y despertar escriben en flash al momento (es un toque con la pantalla encendida,
  // como comer). Ningun orden de corte de luz pierde un bicho: el siguiente arranque termina o
  // deshace el movimiento (boxBoot). v3.0: s = el hueco de casa (0 o 1)
  uint8_t boxSlots() const { return boxCap; }  // huecos comprados / disponibles (BOX_START_SLOTS..BOX_SLOTS)
  bool buyBoxSlot();                           // compra el siguiente hueco de la caja; false si no cumple boxSlotCheck
  void setBoxSlots(uint8_t n);                 // serie (BOXCAP) y tests: fija boxCap (BOX_START_SLOTS..BOX_SLOTS)
  uint8_t boxState(uint8_t k) const { return k < BOX_SLOTS ? boxSt[k] : (uint8_t)BOX_EMPTY; }
  const PetRecord &boxRecord(uint8_t k) const { return boxRec[k < BOX_SLOTS ? k : 0]; }  // solo si BOX_OK
  uint8_t boxUsed() const;   // huecos ocupados (danados incluidos)
  // se puede mover algo con el hueco de casa s: sin despedida, evolucion ni eleccion de inicial
  bool canBoxMoveSlot(uint8_t s) const { const PetLife &l = home(s); return !l.busyEnding() && !l.evolving() && !starterPick; }
  bool canBoxMove() const { return canBoxMoveSlot(focusSlot); }
  // v4.16 (docs/EGGS_V2.md §5): un hueco de la caja guarda un bicho o un huevo congelado (recordIsEgg). Todo lo que
  // busca bichos (equipos, viajes, luchadores, crecimiento, medallas) mira boxIsPet; boxState(k) == BOX_OK es "ocupado"
  bool boxIsPet(uint8_t k) const { return k < BOX_SLOTS && boxSt[k] == BOX_OK && !recordIsEgg(boxRec[k]); }
  bool boxIsEgg(uint8_t k) const { return k < BOX_SLOTS && boxSt[k] == BOX_OK && recordIsEgg(boxRec[k]); }
  // guardar: un bicho nacido o (v4.16) el huevo del patio del hueco s (ni el inicial, ni uno que espera en su
  // incubadora, ni durante un final). Guardar un huevo deja el hueco vacio (no saca otro de la mochila)
  bool canStoreEgg(uint8_t k, uint8_t s) const {
    return k < boxCap && s < HOME_SLOTS && boxState(k) == BOX_EMPTY && !slotTravelling(k) && yardEggOf(home(s)) &&
           !home(s).eggHeldFlag && canBoxMoveSlot(s);
  }
  bool canStore(uint8_t k, uint8_t s) const {
    return (k < boxCap && s < HOME_SLOTS && boxState(k) == BOX_EMPTY && !slotTravelling(k) && !home(s).isEgg() && canBoxMoveSlot(s)) ||
           canStoreEgg(k, s);
  }
  bool canStore(uint8_t k) const { return canStore(k, focusSlot); }
  // despertar: simetrico para bichos y huevos (v4.18): a un hueco vacio, o intercambiado con un bicho o un huevo de casa
  bool canWake(uint8_t k, uint8_t s) const {
    if (k >= boxCap || s >= HOME_SLOTS || boxState(k) != BOX_OK || slotTravelling(k) || !canBoxMoveSlot(s)) return false;
    if (boxIsEgg(k) && (boxEggStuck & (1ul << k))) return false;
    const PetLife &l = home(s);
    if (l.isEgg() && !l.isVacant() && timedEggs && !yardEggOf(l)) return false;
    return true;
  }
  bool canWake(uint8_t k) const { return canWake(k, focusSlot); }
  // v4.16: un huevo de la mochila al hueco k (vacio) de la caja
  bool canPutEgg(uint8_t k) const { return k < boxCap && boxState(k) == BOX_EMPTY && items[IT_EGG] && !starterPick; }
  // pick como bagEggOut: un indice de la lista de conocidos, EGG_PICK_MYSTERY o EGG_PICK_FIRST. Escribe al momento
  // ("boxE", el hueco, la mochila); false = no se pudo (nada cambia)
  bool boxPutEgg(uint8_t k, int8_t pick);
  // v4.45: borrar un huevo de la mochila (un indice de la lista de conocidos o EGG_PICK_MYSTERY). No se puede el
  // ultimo si no queda nada mas: ni bicho ni huevo en casa ni en la caja
  bool canDeleteBagEgg() const;
  bool deleteBagEgg(int8_t pick);
  int8_t boxFirstEmpty() const {  // el primer hueco vacio disponible de la caja, o -1
    for (uint8_t k = 0; k < boxCap; k++)
      if (boxSt[k] == BOX_EMPTY) return (int8_t)k;
    return -1;
  }
  // el huevo del patio del hueco de casa s como registro de la caja (sin uid ni sellar el uid: la UI lo dibuja)
  PetRecord eggRecordOfHome(uint8_t s, uint32_t uid = 1) const;
  // guarda al bicho del hueco de casa s en el hueco k (vacio) y deja en su sitio el huevo guardado, o uno nuevo
  bool store(uint8_t k, uint8_t s);
  bool store(uint8_t k) { return store(k, focusSlot); }
  // despierta al del hueco k en el hueco de casa s. Con un bicho nacido, los dos se cambian el sitio;
  // con un huevo, el huevo se queda tal cual (especie, tirada shiny y grietas) en la incubadora de ese
  // hueco y vuelve tras el proximo guardado o final
  bool wake(uint8_t k, uint8_t s);
  bool wake(uint8_t k) { return wake(k, focusSlot); }
  bool boxClear(uint8_t k);                // BOXCLR (tambien un hueco danado)
  bool boxPut(uint8_t k, PetRecord r);     // BOXFILL: un bicho inventado en un hueco vacio (uid nuevo)
  void boxReload() { for (uint8_t k = 0; k < BOX_SLOTS; k++) readSlot(k); }  // relee la NVS (renderizador)
  PetRecord toRecord() const { return record(lastSeenEpoch); }  // el del foco, sellado (storedEpoch = ahora)
  // el del foco pasa a ser el bicho de r. v3.4: un registro de antes (sin REC_V3) trae los bits con que se
  // conto al migrar ("pm"), asi al despertarlo no vuelve a contar
  void fromRecord(const PetRecord &r) {
    loadRecord(r);
    counted |= pmLegacyBits(pm, r.uid);
    upgSleepReset();  // v3.20: sale de la caja; su noche (si duerme) empieza ahora
  }

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  void placeEgg();          // el huevo del foco pasa a ser del patio, puesto ahora
  void eggClockStamp();     // puesto sin hora: se fecha en cuanto se sabe
  // viajes (Y5): "trv" (hueco, mapa, duracion, uid del viajero, salida, semilla) en UNA entrada; sin ella no
  // hay viaje. "souv2" la mascara (u64, v3.15; antes "souv", u32, 25 recuerdos) y "souvD" las fechas (45 x u32;
  // antes 25); "trvR" el resultado sin ver
  uint8_t trvSlot = TRV_NONE, trvDest = 0, trvTier = 0;
  uint32_t trvUid = 0, trvStart = 0, trvSeed = 0;
  uint64_t souvOwned = 0;
  uint32_t souvDate[SOUV_COUNT] = { 0 };
  TravelResult trvResult = {};
  bool trvResPending = false;
  void travelComplete();
  void travelCancel();
  bool travelPersist();
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  // v3.4: lo ultimo escrito en "cn" / "cnD" / "cnT" (save() no los repite si no cambiaron)
  bool cnHave = false;
  uint16_t cnSaved = 0, cnTSaved = 0;
  uint32_t cnDSaved = 0;
  uint32_t coinDay = 0;        // "cnD": dia del contador del tope diario
  uint16_t coinToday = 0;      // "cnT": monedas con tope ganadas ese dia
  void nightMinute(int h, bool live);  // un minuto de la noche del foco: dormirse o despertarse solo
  void sleepMinute(bool full, int h);  // un minuto dormido: energia y necesidades (en vivo y apagado)
  void goToBed();                      // acostarlo (luz o boca abajo): de noche, vinculo y despertar solo
  void addPoop();
  uint16_t milestoneNew = 0;   // hito de racha sin celebrar (dias; takeMilestone)
  // pasos: restos hacia el siguiente punto de cada premio (nada se pierde entre lecturas)
  uint16_t joyRem = 0, weightRem = 0, bondRem = 0;
  uint16_t findRem = 0;        // pasos premiados hacia el siguiente hallazgo
  uint16_t findAt = 0;         // ...y a cuantos toca (FIND_MIN..FIND_MAX; 0 = sin sortear)
  uint8_t foundQ[FOUND_QUEUE];
  bool foundFull[FOUND_QUEUE];
  bool foundGift[FOUND_QUEUE];
  uint8_t foundN = 0;
  uint8_t gifts[GIFT_MAX] = { 0 };  // regalos sin abrir (v1.55), en orden de llegada
  uint8_t giftN = 0;
  bool takeGift(uint8_t it);   // quita un regalo de ese objeto sin abrirlo (el Revivir, v1.60)
  void giveGift(uint8_t it);   // envuelto; con la cola llena, a la mochila con aviso (giveFound)
  void unwrapGifts();          // la casa queda libre: los regalos entran solos en la mochila
  uint16_t eggRem = 0;         // pasos hacia el siguiente huevo (v1.39)...
  uint16_t eggAt = 0;          // ...y a cuantos toca (EGG_MIN..EGG_MAX; 0 = sin sortear)
  uint8_t goalBanner = 0;     // meta del banner pendiente (0 = ninguno)
  uint8_t goalBannerLv = 0;   // niveles ganados con las metas desde el ultimo banner
  // la felicidad del combate (stageDone), una vez por hora
  uint32_t lastPracticeReward = 0;  // millis del ultimo premio...
  bool practiceRewarded = false;    // ...si lo hubo
  uint8_t practiceJoy();            // la felicidad al del foco, sin guardar (stageDone)
  // estadios (del jugador): "bdg" medallas (bit s = estadio s vencido alguna vez), "stD" + "stM" el
  // dia y los estadios cuyo premio del jefe ya se pago ese dia, "team" el ultimo equipo. Backlog #7: "bdg2" y
  // "stH", lo mismo para los gimnasios expertos (bit k = experto k), con el mismo dia "stD". Sin ellas, 0
  uint8_t badges = 0;
  uint8_t badges2 = 0;
  uint32_t stageDay = 0;
  uint8_t stageMask = 0;
  uint8_t stageMaskH = 0;
  uint32_t team[TEAM_MAX] = { 0 };
  bool payStageDay(uint8_t stage);  // marca el premio de hoy en la NVS; false = no se pudo (no se paga)
  // encuentros salvajes (v2.2): "enc" (16 bytes); los huevos conocidos, "cegg4" (v4.17, KEGG_MAX)
  uint32_t encDay = 0;       // dia de encRolled
  uint8_t encRolled = 0;     // tiradas hechas ese dia (ENC_ROLL_*) y si ya salio uno
  uint32_t encSpawnAt = 0;   // cuando salio (epoch); 0 = no hay
  int16_t encDexV = 0;
  uint8_t encLv = 0;
  uint8_t encFlags = 0;      // ENCF_*
  uint8_t encTr[3] = { 0, 0, 0 };
  bool encSound = false;     // solo RAM: acaba de salir y aun no sono
  // v4.19: mascara de desbloqueos especiales ("unlk") y avisos de celebracion en RAM
  uint8_t unlocks = 0;
  uint8_t unlockNewsMask = 0;
  bool shardForgedNews = false;
  // v4.14: los huevos conocidos de la mochila (antes capN/capDex/capShiny, solo los de captura). kegN <= items[IT_EGG]
  uint8_t kegN = 0;
  int16_t kegDex[KEGG_MAX] = { 0 };
  bool kegShiny[KEGG_MAX] = { false };
  uint8_t kegOrigin[KEGG_MAX] = { 0 };
  bool kegOut = false;  // solo RAM: salio un huevo conocido de la mochila desde el ultimo save() (la lista va antes que "bpack")
  void encStart(int16_t dex, uint32_t rng, bool countsAsDaily = true, uint8_t mapOverride = 0,
                uint8_t mapMatchPct = ENC_MAP_MATCH_PCT, uint8_t forceSpecial = 0, bool useUnlockMask = true);
  void encEnd();
  void kegPush(int16_t dex, bool sh, uint8_t origin, bool front);
  void kegFit();  // los invariantes: kegN <= items[IT_EGG] y KEGG_MAX
  void kegBlobs(uint8_t *c2, uint8_t *c3, uint8_t *c4) const;  // "cegg2"/"cegg3"/"cegg4" tal como los escribe saveKnownEggs
  // un huevo de la mochila al hueco del foco (v4.14: pick = indice de la lista, EGG_PICK_MYSTERY o EGG_PICK_FIRST).
  // false = no hay ese huevo (nada cambia)
  bool bagEggOut(bool saveNow, int8_t pick = EGG_PICK_FIRST);
  void encPersist();

  uint32_t today() const { return lastSeenEpoch ? lastSeenEpoch / 86400 : 0; }
  // el cuidado del dia (v3.0, partido en dos): la racha, una vez al dia para el jugador, y el primer
  // cuidado de ESTE bicho (careDay), que le da BOND_CARE_DAY de vinculo
  void registerCare(bool saveNow = true);
  void addBond(uint8_t amt);
  void persist(bool now) { if (now) save(); else pendingSave = true; }
  void rollStepDay(uint32_t day);
  void findItem();
  void giveFound(uint8_t it, bool gift = false);  // a la mochila y a la cola de avisos
  // v3.33: la ENE del foco baja d (con el suelo fl) a la hora now (0 = lastSeenEpoch), pasando por su bebida
  void eneDrop(uint8_t d, uint8_t fl, uint32_t now = 0);
  uint8_t eneCut(uint8_t d, uint32_t now);         // lo que de verdad baja (gasta el resto de la fase lenta)
  DrinkRef drinkRefOf(uint8_t s);                  // la bebida del bicho del hueco s (start 0 = ninguna)
  void drinkClear(uint8_t s);                      // sin bebida en el hueco s (a la caja, se muere)
  void drinkRebase(uint32_t oldNow, uint32_t now); // el reloj fue hacia atras: las bebidas siguen desde now
  bool saveDrink();                                // "edrk" (si cambio); false si no se pudo escribir
  bool saveLinkDay();                              // "lnk": topes diarios de Enlace (9 B)
  void queueFound(uint8_t it, bool full, bool gift);  // solo el aviso
  void goalReward(uint8_t tier, const bool *rewarded);  // rewarded[s]: el hueco s recibe lo de caminar
  void tick();
  bool tickHome();                  // el minuto del hueco del foco; true = cuenta para el autoguardado
  void syncHome(uint32_t seen, uint32_t mins);  // el tiempo apagado del hueco del foco
  void hatch();
  void resetHome();                 // lo comun de un huevo nuevo y del hueco vacio
  void freeHome();                  // guardar en la caja: el huevo que esperaba en la incubadora, o vacio (v4.16: nunca uno de la mochila)
  void endLife(uint8_t cer);        // fin de una crianza (v1.41): el hueco, vacio; los huevos, a la mochila
  void vacate(bool saveNow = true); // el hueco del foco, vacio (v1.39)
  bool eggToHome(bool saveNow, int8_t pick = EGG_PICK_FIRST);  // con el hueco vacio: un huevo de la mochila pasa a el
  // caja (v1.37)
  PetRecord boxRec[BOX_SLOTS];      // copia en RAM de cada hueco (la UI la dibuja sin leer flash)
  uint8_t boxSt[BOX_SLOTS] = { 0 };
  uint8_t boxCap = BOX_START_SLOTS; // v4.20: huecos disponibles (BOX_START_SLOTS..BOX_SLOTS, NVS "bcap")
  void boxBoot();                   // al arrancar: lee la caja y arregla un movimiento cortado
  void boxBootSlot(uint8_t s, bool wakeHere, bool wakeSwap, const PetRecord &t, bool tOk);  // lo de un hueco de casa
  void boxBootEgg();                // v4.16: un movimiento de huevo cortado ("boxE")
  void boxBootLegacyHeld();         // v4.18: migra un huevo viejo de la incubadora (eggHeldFlag) a la caja o mochila
  // v4.16: huecos cuyo huevo ya desperto pero no se pudieron vaciar (la NVS no borro la clave): no se vuelven a
  // despertar en esta sesion (si no, el huevo saldria dos veces); "boxT" se queda y el arranque lo arregla
  uint32_t boxEggStuck = 0;
  bool storeEgg(uint8_t k, uint8_t s);   // v4.16: el huevo del patio del hueco s (foco) al hueco k
  bool wakeEgg(uint8_t k, uint8_t s);    // v4.16: el huevo del hueco k al hueco de casa s (vacio, foco)
  void eggFromRecord(const PetRecord &r);  // v4.16: el hueco del foco pasa a tener el huevo de r (sin guardar)
  void migrateGrowthCurve();        // crecimiento de la curva v1 a la v2 (clave "gcv")
  void readSlot(uint8_t k);
  bool writeSlot(uint8_t k, PetRecord r);
  bool clearSlot(uint8_t k);
  int8_t slotOf(uint32_t id) const; // hueco con el bicho de ese uid (boxIsPet), o -1
  bool boxUidUsed(uint32_t id) const;  // v4.16: algun hueco (bicho o huevo) con ese uid
  uint32_t newUid() const;          // al azar, distinto de 0, de los dos de casa y de los de la caja
  void registerSpecies(int16_t dex, bool sh);  // sh: tambien en la de shinies
  bool saveHome1();                 // "hm1" (si cambio); false si no se pudo escribir
  bool saveOk = true;               // el ultimo save() llego a escribir "hm1" (y lo de despues)
  void putPack();                   // "bpack" (10 objetos de antes) + "bpk2" (las 6 bayas, v3.2) + "bpk3" (v3.14)
  // "bpk3" tal como se leyo: los bytes de objetos que este firmware no conoce (de uno mas nuevo) se vuelven a
  // escribir tal cual, asi volver a una version anterior y despues a la nueva no los pierde
  uint8_t pack3Raw[PACK3_LEN] = { 0 };
  void saveBag();                   // "bpack" y la lista de conocidos ya (endLife: un huevo de casa a la mochila)
  bool saveKnownEggs();             // los espejos "cegg2"/"cegg3" y luego "cegg4" (v4.17); borra el "cegg" de antes
  void loadKnownEggs();             // "cegg4" (+ los espejos si una version de antes los cambio), o migra cegg3/cegg2/cegg
  void loadDexBits();               // "dexr2"/"dexs2", o los "dexreg"/"dexsh" de 19 bytes de antes (migracion)
  void saveDexBits();               // "dexr2"/"dexs2" (y borra los de 19 bytes si quedaban)
  bool dexKeep[2] = { false, false };  // la clave existia pero no se leyo entera: no se pisa en esta sesion
  // medallas del jugador (v3.4): "pm" (medals.h) y la copia de lo ultimo escrito; pmReady = cargado o creado
  // (sin el, aun falta migrar). Los banners esperan en medalNewsQ
  PlayerMedals pm = {};
  PlayerMedals pmSaved = {};
  bool pmHave = false;
  bool pmReady = false;
  bool pmMigrated = false;
  bool pmKeyBad = false;            // habia "pm" pero no se pudo cargar: se recuenta sin pagar
  bool pmV1Have = false;            // v3.22: era un "pm" de la v1 valido; sus tramos pagados se conservan
  uint8_t pmV1Tier[PM_V1_MEDALS] = { 0 };
  MedalNews medalNewsQ[MEDAL_COUNT] = {};
  uint8_t medalNewsN = 0;
  // lo que medalsUpdate puede cambiar, para deshacerlo con el bicho cuando "hm1" no llega (store / wake)
  struct MedalSnap {
    PlayerMedals pm;
    uint16_t coins;
    MedalNews q[MEDAL_COUNT];
    uint8_t n;
    uint8_t otherCounted;  // lo contado del otro hueco (el que no se mueve)
  };
  MedalSnap medalSnap() const {
    MedalSnap m;
    m.pm = pm;
    m.otherCounted = other.counted;
    m.coins = coins;
    memcpy(m.q, medalNewsQ, sizeof(m.q));
    m.n = medalNewsN;
    return m;
  }
  void medalRestore(const MedalSnap &m) {
    pm = m.pm;
    coins = m.coins;
    memcpy(medalNewsQ, m.q, sizeof(medalNewsQ));
    medalNewsN = m.n;
    other.counted = m.otherCounted;
  }
  bool savePm();                    // "pm" (si cambio); false si no se pudo escribir
  void medalsMigrate();             // primer arranque de la v3.4: cuenta la partida de antes y paga
  HomeRec hm1Saved;                 // lo ultimo escrito en "hm1" (para no repetirlo)
  bool hm1Have = false;             // ...si lo hay
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};
