#pragma once
#include <stdint.h>
#include "battle.h"

// Fases de combate: 8 fases tematicas, cada una con 3 rivales seguidos (2
// esbirros y un jefe), y 8 gimnasios expertos (backlog #7) de dos tipos con 4
// (3 esbirros y el jefe), contra un equipo ordenado de 1 a 4 bichos. La vida no se
// recupera dentro de una fase: si cae un aliado entra el siguiente contra el
// mismo rival con la vida que le quede; si cae el rival, el mismo aliado sigue
// con la suya contra el siguiente. Se supera al tumbar al jefe y se pierde
// cuando caen todos los aliados. Logica pura (test/test_stage.cpp).
//
// API para la pantalla:
//   stageDef(stage)                 la definicion: 0-7 normales (STAGES), 8-15 expertos (HARD_STAGES)
//   stageRollFoes(stage, rng, out)  los 3 o 4 rivales de una fase (StageFoe); devuelve cuantos
//   stageFoeFighter(foe)            el Fighter de un StageFoe (genes 100)
//   StageRun run;
//   run.begin(stage, team, n, seed) empieza: el equipo entra con la vida llena
//   run.nextAttacker()              0 = tu aliado, 1 = el rival (como Battle)
//   run.attack()                    el siguiente ataque, con los medidores ya
//                                   gastados (tu meter, y aiTaps toques del rival)
//   run.tap()                       un toque tuyo al medidor (false si no sirvio)
//   run.koPending()                 el ultimo ataque fue un KO: toca advance()
//   run.advance()                   tras el KO: SN_NEXT_ALLY, SN_NEXT_FOE,
//                                   SN_CLEARED o SN_LOST; arma el siguiente combate
//   run.over() / run.state          fase acabada (SN_CLEARED / SN_LOST)
//   run.ally, run.foeIdx, run.isBoss()   quien pelea ahora
//   run.allyHp(i), run.teamN, run.team[i].maxHp   la tira de 4 pastillas
//   run.eng.f[0] / run.eng.f[1]     los dos en el campo (vida en curso incluida)
//   run.meter / run.foeMeter        los medidores (para pintar las pastillas)

#ifndef STAGE_COUNT
#define STAGE_COUNT 8  // pet.h define lo mismo con la misma guarda
#endif
#ifndef HARD_COUNT
#define HARD_COUNT 8   // backlog #7: los gimnasios expertos (pet.h, igual)
#endif
#ifndef STAGE_ALL
#define STAGE_ALL (STAGE_COUNT + HARD_COUNT)  // un solo indice: 0-7 normales, 8-15 expertos
#endif
#ifndef TEAM_MAX
#define TEAM_MAX 4
#endif
#define STAGE_FOES 3      // 2 esbirros y el jefe (fase normal)
#define HARD_FOES 4       // 3 esbirros y el jefe (gimnasio experto)
#define STAGE_FOES_MAX 4  // el mayor de los dos (tamano de StageRun::foes)
static_assert(sizeof(HARD_AI_TAPS_M) == HARD_FOES - 1, "tuning.h: un numero de toques por esbirro experto");
#define STAGE_POOL_MAX 12  // especies de esbirro por fase, como mucho (tamano de la tabla en flash, no se guarda)

struct StageDef {
  uint8_t lvMin, lvMax;     // nivel de los esbirros; el jefe, siempre lvMax
  uint8_t trMin, trMax;     // entrenamiento de cada stat de un esbirro
  uint8_t bossTr;           // entrenamiento del jefe (las tres stats)
  int16_t bossDex;
  uint8_t theme1, theme2;   // tipos del tema (TY_NONE si solo uno)
  uint8_t poolN;
  int16_t pool[STAGE_POOL_MAX];  // esbirros posibles, en la forma tal cual
};

static const StageDef STAGES[STAGE_COUNT] = {
  // Los pools mezclan gen 1 con gen 2/3 del tema, en la forma que pega con el nivel de la fase
  // (sin legendarios ni las exclusivas de encuentro ENC_EXCL)
  // planta: Oddish, Bellsprout, Paras, Exeggcute, Bulbasaur, Bayleef, Grovyle, Hoppip, Shroomish, Cacnea;
  // jefe Ivysaur
  { 15, 20, 20, 35, 40, 2, TY_PLANTA, TY_NONE, 10, { 43, 69, 46, 102, 1, 153, 253, 187, 285, 331 } },
  // agua: Psyduck, Poliwhirl, Staryu, Horsea, Krabby, Goldeen, Shellder, Croconaw, Marshtomp, Azumarill,
  // Corphish, Chinchou; jefe Wartortle
  { 25, 30, 30, 40, 50, 8, TY_AGUA, TY_NONE, 12, { 54, 61, 120, 116, 98, 118, 90, 159, 259, 184, 341, 170 } },
  // roca/tierra: Graveler, Sandslash, Dugtrio, Marowak, Onix, Sudowoodo, Donphan, Pupitar, Lairon, Claydol;
  // jefe Golem
  { 35, 40, 50, 55, 60, 76, TY_ROCA, TY_TIERRA, 10, { 75, 28, 51, 105, 95, 185, 232, 247, 305, 344 } },
  // fuego: Ninetales, Rapidash, Magmar, Flareon, Charmeleon, Typhlosion, Houndoom, Magcargo, Torkoal, Blaziken;
  // jefe Arcanine
  { 40, 45, 60, 65, 65, 59, TY_FUEGO, TY_NONE, 10, { 38, 78, 126, 136, 5, 157, 229, 219, 324, 257 } },
  // electrico: Raichu, Magneton, Electrode, Jolteon, Ampharos, Lanturn, Manectric, Plusle, Minun;
  // jefe Electabuzz
  { 50, 55, 60, 65, 65, 125, TY_ELECTRICO, TY_NONE, 9, { 26, 82, 101, 135, 181, 171, 310, 311, 312 } },
  // fantasma/psiquico: Haunter, Kadabra, Hypno, Mr. Mime, Jynx, Slowbro, Misdreavus, Banette, Dusclops,
  // Gardevoir, Espeon, Sableye; jefe Gengar
  { 60, 65, 60, 65, 70, 94, TY_FANTASMA, TY_PSIQUICO, 12, { 93, 64, 97, 122, 124, 80, 200, 354, 356, 282, 196, 302 } },
  // veneno/bicho: Arbok, Weezing, Golbat, Venomoth, Beedrill, Pinsir, Scyther, Ariados, Scizor, Heracross,
  // Swalot, Seviper; jefe Nidoking
  { 65, 70, 60, 65, 70, 34, TY_VENENO, TY_BICHO, 12, { 24, 110, 42, 49, 15, 127, 123, 168, 212, 214, 317, 336 } },
  // dragon: Dragonair, Kingdra, Flygon, Altaria, Salamence, y de relleno Gyarados y Charizard; jefe Dragonite
  // (Aerodactyl ya no: es exclusiva de encuentro)
  { 70, 80, 70, 75, 80, 149, TY_DRAGON, TY_NONE, 7, { 148, 230, 330, 334, 373, 130, 6 } },
};

// backlog #7: los 8 gimnasios expertos, de dos tipos cada uno. Se abren con las 8 medallas normales y cada uno
// pide la del anterior. Esbirros con entrenamiento >= 80 en cada stat, sin legendarios ni ENC_EXCL; el jefe,
// fijo y distinto de los de las fases normales (docs/HARD_GYMS.md)
static const StageDef HARD_STAGES[HARD_COUNT] = {
  // hielo/agua (Glaciar): Cloyster, Dewgong, Walrein, Jynx, Piloswine, Glalie, Sneasel, Starmie, Feraligatr,
  // Milotic; jefe Lapras
  { 80, 82, 80, 83, 85, 131, TY_HIELO, TY_AGUA, 10, { 91, 87, 365, 124, 221, 362, 215, 121, 160, 350 } },
  // fuego/electrico (Tormenta): Arcanine, Ninetales, Typhlosion, Houndoom, Camerupt, Jolteon, Electabuzz, Magmar,
  // Ampharos, Manectric, Magneton, Raichu; jefe Blaziken
  { 82, 85, 81, 85, 87, 257, TY_FUEGO, TY_ELECTRICO, 12, { 59, 38, 157, 229, 323, 135, 125, 126, 181, 310, 82, 26 } },
  // planta/tierra (Selva): Meganium, Sceptile, Breloom, Shiftry, Ludicolo, Exeggutor, Victreebel, Tropius,
  // Swampert, Donphan, Rhydon, Sandslash; jefe Venusaur
  { 84, 87, 82, 86, 88, 3, TY_PLANTA, TY_TIERRA, 12, { 154, 254, 286, 275, 272, 103, 71, 357, 260, 232, 112, 28 } },
  // lucha/volador (Dojo): Hitmonlee, Hitmonchan, Hitmontop, Hariyama, Heracross, Medicham, Poliwrath, Pidgeot,
  // Fearow, Skarmory, Swellow, Crobat; jefe Machamp
  { 86, 89, 83, 88, 90, 68, TY_LUCHA, TY_VOLADOR, 12, { 106, 107, 237, 297, 214, 308, 62, 18, 22, 227, 277, 169 } },
  // psiquico/hada (Mistico): Alakazam, Espeon, Clefable, Wigglytuff, Granbull, Togetic, Mr. Mime, Xatu, Slowking,
  // Claydol, Azumarill, Mawile; jefe Gardevoir
  { 88, 91, 85, 90, 92, 282, TY_PSIQUICO, TY_HADA, 12, { 65, 196, 36, 40, 210, 176, 122, 178, 199, 344, 184, 303 } },
  // acero/roca (Hierro): Steelix, Scizor, Forretress, Golem, Armaldo, Cradily, Sudowoodo, Relicanth, Solrock,
  // Lunatone, Magcargo, Corsola; jefe Aggron
  { 90, 94, 86, 92, 94, 306, TY_ACERO, TY_ROCA, 12, { 208, 212, 205, 76, 348, 346, 185, 369, 338, 337, 219, 222 } },
  // siniestro/fantasma (Sombra): Gengar, Umbreon, Absol, Sableye, Banette, Dusclops, Misdreavus, Cacturne,
  // Sharpedo, Crawdaunt, Mightyena, Murkrow; jefe Tyranitar
  { 92, 96, 88, 94, 96, 248, TY_SINIESTRO, TY_FANTASMA, 12, { 94, 197, 359, 302, 354, 356, 200, 332, 319, 342, 262, 198 } },
  // dragon/acero (Ciudadela): Flygon, Altaria, Kingdra, Metagross, Dragonite, Skarmory, Steelix, Scizor, Magneton;
  // jefe Salamence
  { 95, 100, 90, 96, 100, 373, TY_DRAGON, TY_ACERO, 9, { 330, 334, 230, 376, 149, 227, 208, 212, 82 } },
};

// El jefe de cada fase en una placa donde el suyo no esta (la AMOLED-1.75C solo lleva Kanto en la flash,
// artset.h): uno de Kanto del tema, ni legendario ni exclusiva de encuentro. En la 2.16 no se usa (todos
// estan). 0 = el mismo. Normales (todos de Kanto) y luego expertos: Blaziken -> Arcanine, Gardevoir ->
// Alakazam, Aggron -> Rhydon, Tyranitar -> Gengar, Salamence -> Dragonite
static const int16_t STAGE_BOSS_ALT[STAGE_ALL] = {
  0, 0, 0, 0, 0, 0, 0, 0,
  0, 59, 0, 0, 65, 112, 94, 149,
};

// Esbirros de recambio de cada fase para esa placa: se anaden (los que esten en la flash) cuando el pool de la
// tabla deja menos de HARD_FOES - 1 especies distintas. Con Kanto solo les pasa a tres expertos: Hierro
// (acero/roca: Golem, Onix, Omastar, Kabutops, Magneton, Sandslash), Sombra (siniestro/fantasma: Haunter,
// Golbat, Muk, Weezing, Hypno, Arbok) y Ciudadela (dragon/acero: Dragonair, Gyarados, Charizard, Lapras,
// Magneton). En la 2.16 ningun pool se queda corto y no se usan. 0 = hueco
#define STAGE_ALT_POOL_N 6
static const int16_t STAGE_POOL_ALT[STAGE_ALL][STAGE_ALT_POOL_N] = {
  {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {},
  { 76, 95, 139, 141, 82, 28 },
  { 93, 42, 89, 110, 97, 24 },
  { 148, 130, 6, 131, 82 },
};

static inline bool stageIsHard(uint8_t stage) { return stage >= STAGE_COUNT && stage < STAGE_ALL; }
// la definicion de la fase (0-7 normales, 8-15 expertas); fuera de rango, la ultima experta
static inline const StageDef &stageDef(uint8_t stage) {
  if (stage < STAGE_COUNT) return STAGES[stage];
  return HARD_STAGES[stage < STAGE_ALL ? stage - STAGE_COUNT : HARD_COUNT - 1];
}
static inline uint8_t stageFoeCount(uint8_t stage) { return stageIsHard(stage) ? HARD_FOES : STAGE_FOES; }

static inline int stageBaseSum(int16_t d) {
  const DexEntry &e = DEX_TBL[d];
  return e.bHp + e.bAtk + e.bDef + e.bSpe;
}

// el jefe de la fase en esta placa: el suyo, o STAGE_BOSS_ALT si no esta en la flash; si tampoco, la especie
// de la placa con mas stats base del pool; y si del pool no queda ninguna, la de mas stats base de los tipos
// de la fase entre las de la placa (boardThemeSpecies). `has`: que especies hay (los tests pasan otra)
static inline int16_t stageBossDex(uint8_t stage, SpeciesPred has = speciesOnBoardP) {
  if (stage >= STAGE_ALL) stage = STAGE_ALL - 1;
  const StageDef &s = stageDef(stage);
  if (has(s.bossDex)) return s.bossDex;
  int16_t alt = STAGE_BOSS_ALT[stage];
  if (alt > 0 && has(alt)) return alt;
  int16_t best = s.bossDex;
  int bestSum = -1;
  for (uint8_t i = 0; i < s.poolN; i++) {
    int16_t d = s.pool[i];
    if (!has(d)) continue;
    if (stageBaseSum(d) > bestSum) { bestSum = stageBaseSum(d); best = d; }
  }
  if (bestSum >= 0) return best;
  int16_t th[STAGE_POOL_MAX];
  const uint8_t n = boardThemeSpecies(s.theme1, s.theme2, th, STAGE_POOL_MAX, has);
  for (uint8_t i = 0; i < n; i++)
    if (stageBaseSum(th[i]) > bestSum) { bestSum = stageBaseSum(th[i]); best = th[i]; }
  return best;  // (un conjunto sin ninguna especie valida: el de la tabla)
}

static inline void stagePoolAdd(int16_t d, int16_t out[STAGE_POOL_MAX], uint8_t &n) {
  if (n >= STAGE_POOL_MAX) return;
  for (uint8_t k = 0; k < n; k++)
    if (out[k] == d) return;
  out[n++] = d;
}

// los esbirros posibles de la fase en esta placa (en la 1.75C, sin los que no estan en la flash). Si quedan
// menos de HARD_FOES - 1, se anaden los de STAGE_POOL_ALT que esten; si sigue sin haber ninguno, especies de
// la placa de los tipos de la fase. En la 2.16, el pool de la tabla tal cual. Devuelve cuantos
static inline uint8_t stageBoardPool(uint8_t stage, int16_t out[STAGE_POOL_MAX], SpeciesPred has = speciesOnBoardP) {
  if (stage >= STAGE_ALL) stage = STAGE_ALL - 1;
  const StageDef &s = stageDef(stage);
  uint8_t n = 0;
  for (uint8_t i = 0; i < s.poolN && i < STAGE_POOL_MAX; i++)
    if (has(s.pool[i])) out[n++] = s.pool[i];
  if (n < HARD_FOES - 1)
    for (uint8_t i = 0; i < STAGE_ALT_POOL_N; i++) {
      const int16_t d = STAGE_POOL_ALT[stage][i];
      if (d > 0 && has(d)) stagePoolAdd(d, out, n);
    }
  if (n == 0) n = boardThemeSpecies(s.theme1, s.theme2, out, STAGE_POOL_MAX, has);
  if (n == 0) out[n++] = stageBossDex(stage, has);  // (ninguna especie valida en la placa)
  return n;
}

// un rival de la fase, tal cual sale de la tirada
struct StageFoe {
  int16_t dex = 1;
  uint8_t level = 1;
  uint8_t tAtk = 0, tDef = 0, tSpe = 0;  // entrenamiento
  uint8_t aiTaps = 0;  // toques al medidor antes de cada ataque suyo: 0, 1 o 2 (el jefe)
};

static inline Fighter stageFoeFighter(const StageFoe &e) {
  return makeFighter(e.dex, e.level, 100, 100, 100, e.tAtk, e.tDef, e.tSpe);
}

static inline uint8_t stageRange(uint8_t lo, uint8_t hi, uint32_t &rng) {
  return hi > lo ? (uint8_t)(lo + battleRand(rng) % (hi - lo + 1)) : lo;
}

// Los rivales: los esbirros (2, o 3 en un gimnasio experto) de especies distintas del pool, cada uno a un
// nivel al azar del rango y cada stat entrenada a su propio valor al azar; el jefe, su especie fija al nivel
// alto con el entrenamiento de jefe. En una fase normal el primero nunca carga el especial, el segundo poco y
// el jefe como el rival de practica; en una experta los esbirros tocan HARD_AI_TAPS_M (tuning.h). Devuelve
// cuantos rivales hay (STAGE_FOES o HARD_FOES); out tiene sitio para STAGE_FOES_MAX
static inline uint8_t stageRollFoes(uint8_t stage, uint32_t &rng, StageFoe out[STAGE_FOES_MAX]) {
  if (stage >= STAGE_ALL) stage = STAGE_ALL - 1;
  const StageDef &s = stageDef(stage);
  const bool hard = stageIsHard(stage);
  const uint8_t foes = stageFoeCount(stage), mins = (uint8_t)(foes - 1);
  int16_t pool[STAGE_POOL_MAX] = {};  // el pool de esta placa (2.16: el de la tabla, igual)
  const uint8_t poolN = stageBoardPool(stage, pool);
  uint8_t n = poolN < 1 ? 1 : poolN;
  uint8_t pick[STAGE_FOES_MAX - 1];
  // especies distintas mientras el pool de para tantas (si no, se repiten)
  for (uint8_t i = 0; i < mins; i++) {
    uint8_t left = n > i ? (uint8_t)(n - i) : 1;
    uint8_t p = (uint8_t)(battleRand(rng) % left);
    if (n > i) {  // salta las ya elegidas, en orden
      for (uint8_t k = 0; k <= p; k++)
        for (uint8_t j = 0; j < i; j++)
          if (pick[j] == k) {
            p++;
            break;
          }
    }
    pick[i] = p;
  }
  for (uint8_t i = 0; i < mins; i++) {
    StageFoe &e = out[i];
    e.dex = pool[pick[i]];
    e.level = stageRange(s.lvMin, s.lvMax, rng);
    e.tAtk = stageRange(s.trMin, s.trMax, rng);
    e.tDef = stageRange(s.trMin, s.trMax, rng);
    e.tSpe = stageRange(s.trMin, s.trMax, rng);
    e.aiTaps = hard ? HARD_AI_TAPS_M[i] : (uint8_t)i;
  }
  StageFoe &b = out[mins];
  b.dex = stageBossDex(stage);
  b.level = s.lvMax;
  b.tAtk = b.tDef = b.tSpe = s.bossTr;
  b.aiTaps = PRACTICE_AI_TAPS;
  return foes;
}

// que paso tras un KO (advance) y estado de la fase
enum : uint8_t { SN_NONE = 0, SN_NEXT_ALLY, SN_NEXT_FOE, SN_CLEARED, SN_LOST };

struct StageRun {
  uint8_t stage = 0;
  Fighter team[TEAM_MAX];  // en orden; hp = la vida que le queda (0 = cayo)
  uint8_t teamN = 0;
  StageFoe foes[STAGE_FOES_MAX];
  uint8_t foeN = STAGE_FOES;  // rivales de la fase: 3 (4 en una experta); un encuentro salvaje (v2.2, beginWild), 1
  Fighter foe;             // el rival en curso, con la vida que le queda
  uint8_t ally = 0;        // indice del aliado en el campo
  uint8_t foeIdx = 0;      // 0, 1 (y 2 en una experta) esbirros; foeN - 1 el jefe
  Battle eng;              // el combate en curso (modo fase)
  SpecialMeter meter;      // el tuyo: se vacia al entrar otro aliado
  SpecialMeter foeMeter;   // el del rival: se vacia al entrar otro rival
  uint8_t state = SN_NONE; // SN_NONE en curso; SN_CLEARED o SN_LOST al acabar
  uint32_t rng = 1;

  // empieza la fase: tira los rivales y arma el primer combate. El equipo entra
  // con la vida llena; n se topa a TEAM_MAX y con n = 0 la fase sale perdida.
  void begin(uint8_t stg, const Fighter *mates, uint8_t n, uint32_t seed) {
    *this = StageRun{};
    stage = stg >= STAGE_ALL ? STAGE_ALL - 1 : stg;
    rng = seed ^ 0x5EA6E5u;
    if (!rng) rng = 1;
    teamN = n > TEAM_MAX ? TEAM_MAX : n;
    for (uint8_t i = 0; i < teamN; i++) {
      team[i] = mates[i];
      team[i].hp = team[i].maxHp;
    }
    foeN = stageRollFoes(stage, rng, foes);
    foe = stageFoeFighter(foes[0]);
    if (!teamN) {
      state = SN_LOST;
      return;
    }
    eng.beginCarry(team[0], foe, battleRand(rng));
  }

  // un encuentro salvaje (v2.2, encounter.h): un solo rival y 1 bicho (o hasta 2 contra legendarios, v4.19).
  // Mismas reglas que una fase (vida que no se recupera, muerte subita, medidores); stage queda a 0
  void beginWildTeam(const Fighter *mates, uint8_t n, const StageFoe &wild, uint32_t seed) {
    *this = StageRun{};
    rng = seed ^ 0x5EA6E5u;
    if (!rng) rng = 1;
    if (n < 1) n = 1;
    if (n > TEAM_MAX) n = TEAM_MAX;
    teamN = n;
    for (uint8_t i = 0; i < n; i++) {
      team[i] = mates[i];
      team[i].hp = team[i].maxHp;
    }
    foeN = 1;
    foes[0] = wild;
    foe = stageFoeFighter(foes[0]);
    eng.beginCarry(team[0], foe, battleRand(rng));
  }
  void beginWild(const Fighter &mate, const StageFoe &wild, uint32_t seed) { beginWildTeam(&mate, 1, wild, seed); }

  bool over() const { return state == SN_CLEARED || state == SN_LOST; }
  bool koPending() const { return !over() && eng.over(); }
  bool isWild() const { return foeN == 1; }
  bool isBoss() const { return !isWild() && foeIdx == foeN - 1; }
  uint8_t nextAttacker() const { return eng.nextAttacker(); }
  uint16_t allyHp(uint8_t i) const { return i < teamN ? team[i].hp : 0; }
  const StageFoe &foeInfo() const { return foes[foeIdx]; }

  // un toque tuyo al medidor; false si no sirvio (bloqueado, lleno o sin combate)
  bool tap() { return !over() && !eng.over() && meter.tap(); }

  // el siguiente ataque, como battleStep: tu medidor decide tu especial; el
  // rival toca aiTaps veces antes de cada ataque suyo. Tras un KO no hace nada
  // (devuelve el estado tal cual) hasta llamar a advance().
  BattleEvent attack() {
    if (over() || eng.over()) return eng.step(false);
    bool special;
    if (eng.nextAttacker() == 0) {
      special = meter.useForAttack();
    } else {
      for (uint8_t i = 0; i < foes[foeIdx].aiTaps; i++) foeMeter.tap();
      special = foeMeter.useForAttack();
    }
    BattleEvent ev = eng.step(special);
    team[ally].hp = eng.f[0].hp;
    foe.hp = eng.f[1].hp;
    return ev;
  }

  // tras el KO: entra el siguiente aliado (el rival sigue con su vida) o el
  // siguiente rival (tu aliado sigue con la suya), o se acaba la fase. Sin KO
  // pendiente devuelve SN_NONE (o el estado final si ya acabo) y no toca nada.
  uint8_t advance() {
    if (over()) return state;
    if (!eng.over()) return SN_NONE;
    if (eng.result == BR_WIN_B) {
      team[ally].hp = 0;
      if (++ally >= teamN) {
        ally = teamN - 1;
        return state = SN_LOST;
      }
      meter = SpecialMeter{};
      eng.beginCarry(team[ally], foe, battleRand(rng));
      return SN_NEXT_ALLY;
    }
    foe.hp = 0;
    if (++foeIdx >= foeN) {
      foeIdx = foeN - 1;
      return state = SN_CLEARED;
    }
    foe = stageFoeFighter(foes[foeIdx]);
    foeMeter = SpecialMeter{};
    eng.beginCarry(team[ally], foe, battleRand(rng));
    return SN_NEXT_FOE;
  }
};
