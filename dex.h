#pragma once
#include <stdint.h>
#include "i18n.h"  // gLang

// GENERADO por tools/gen_dex.py desde tools/dex_data.py - no editar

#define DEX_COUNT 386
#define DEX_EEVEE 133  // rama al evolucionar: una de EEVEE_EVOS
#define EEVEE_EVO_COUNT 5
static const int16_t EEVEE_EVOS[EEVEE_EVO_COUNT] = { 134, 135, 136, 196, 197 };
#define DEX_NINCADA 290
#define DEX_SHEDINJA 292
#define SHEDINJA_EGG_LV 20

#define EVO_BRANCH_MAX 5
struct EvoBranch {
  int16_t from;
  uint8_t count;
  int16_t to[EVO_BRANCH_MAX];
};
#define EVO_BRANCH_COUNT 7
static const EvoBranch EVO_BRANCH_TBL[EVO_BRANCH_COUNT] = {
  { 44, 2, { 45, 182 } },
  { 61, 2, { 62, 186 } },
  { 79, 2, { 80, 199 } },
  { 133, 5, { 134, 135, 136, 196, 197 } },
  { 236, 3, { 106, 107, 237 } },
  { 265, 2, { 266, 268 } },
  { 366, 2, { 367, 368 } },
};

// los 18 tipos (los 15 de gen 1 y, al final, los 3 de v4.0), en el orden de TYPE_CHART
enum : uint8_t {
  TY_NORMAL = 0,
  TY_FUEGO,
  TY_AGUA,
  TY_ELECTRICO,
  TY_PLANTA,
  TY_HIELO,
  TY_LUCHA,
  TY_VENENO,
  TY_TIERRA,
  TY_VOLADOR,
  TY_PSIQUICO,
  TY_BICHO,
  TY_ROCA,
  TY_FANTASMA,
  TY_DRAGON,
  TY_SINIESTRO,
  TY_ACERO,
  TY_HADA,
  TY_COUNT,
  TY_NONE = 0xFF
};

// rareza: 0 = solo por evolucion, 1 = comun, 2 = raro, 3 = legendario, 4 = solo por encuentro
// salvaje (v2.2, encounter.h): no sale de huevos al azar
enum : uint8_t { R_EVO = 0, R_COMUN, R_RARO, R_LEGENDARIO, R_ENCUENTRO };

struct DexEntry {
  const char *name;
  uint16_t evolvesTo;   // numero de dex, 0 = forma final
  uint8_t evolveLevel;
  uint8_t rarity;       // sale de huevo al azar si es R_COMUN..R_LEGENDARIO
  uint16_t accent;      // color RGB565 del tipo para la UI
  uint8_t bHp, bAtk, bDef, bSpe;  // base stats actuales (PokeAPI)
  uint8_t biome;        // 0 pradera 1 playa 2 bosque 3 volcan 4 montana 5 nieve 6 central 7 pantano 8 ruinas
  uint8_t type1, type2; // TY_*; type2 = TY_NONE si solo tiene uno (combate)
  int16_t base;         // primera forma de su linea evolutiva
};

static const DexEntry DEX_TBL[DEX_COUNT + 1] = {
  { "?", 0, 0, 0, 0x2946, 50, 50, 50, 50, 0, TY_NORMAL, TY_NONE, 0 },  // 0: sin usar
  { "BULBASAUR", 2, 16, R_COMUN, 0x3C49, 45, 49, 49, 45, 2, TY_PLANTA, TY_VENENO, 1 },  // 1 planta/veneno
  { "IVYSAUR", 3, 32, R_EVO, 0x3C49, 60, 62, 63, 60, 2, TY_PLANTA, TY_VENENO, 1 },  // 2 planta/veneno
  { "VENUSAUR", 0, 0, R_EVO, 0x3C49, 80, 82, 83, 80, 2, TY_PLANTA, TY_VENENO, 1 },  // 3 planta/veneno
  { "CHARMANDER", 5, 16, R_COMUN, 0xEA87, 39, 52, 43, 65, 3, TY_FUEGO, TY_NONE, 4 },  // 4 fuego
  { "CHARMELEON", 6, 36, R_EVO, 0xEA87, 58, 64, 58, 80, 3, TY_FUEGO, TY_NONE, 4 },  // 5 fuego
  { "CHARIZARD", 0, 0, R_EVO, 0xEA87, 78, 84, 78, 100, 3, TY_FUEGO, TY_VOLADOR, 4 },  // 6 fuego/volador
  { "SQUIRTLE", 8, 16, R_COMUN, 0x4C98, 44, 48, 65, 43, 1, TY_AGUA, TY_NONE, 7 },  // 7 agua
  { "WARTORTLE", 9, 36, R_EVO, 0x4C98, 59, 63, 80, 58, 1, TY_AGUA, TY_NONE, 7 },  // 8 agua
  { "BLASTOISE", 0, 0, R_EVO, 0x4C98, 79, 83, 100, 78, 1, TY_AGUA, TY_NONE, 7 },  // 9 agua
  { "CATERPIE", 11, 7, R_COMUN, 0x7CC4, 45, 30, 35, 45, 2, TY_BICHO, TY_NONE, 10 },  // 10 bicho
  { "METAPOD", 12, 10, R_EVO, 0x7CC4, 50, 20, 55, 30, 2, TY_BICHO, TY_NONE, 10 },  // 11 bicho
  { "BUTTERFREE", 0, 0, R_EVO, 0x7CC4, 60, 45, 50, 70, 2, TY_BICHO, TY_VOLADOR, 10 },  // 12 bicho/volador
  { "WEEDLE", 14, 7, R_COMUN, 0x7CC4, 40, 35, 30, 50, 2, TY_BICHO, TY_VENENO, 13 },  // 13 bicho/veneno
  { "KAKUNA", 15, 10, R_EVO, 0x7CC4, 45, 25, 50, 35, 2, TY_BICHO, TY_VENENO, 13 },  // 14 bicho/veneno
  { "BEEDRILL", 0, 0, R_EVO, 0x7CC4, 65, 90, 40, 75, 2, TY_BICHO, TY_VENENO, 13 },  // 15 bicho/veneno
  { "PIDGEY", 17, 18, R_COMUN, 0x8C4D, 40, 45, 40, 56, 0, TY_NORMAL, TY_VOLADOR, 16 },  // 16 normal/volador
  { "PIDGEOTTO", 18, 36, R_EVO, 0x8C4D, 63, 60, 55, 71, 0, TY_NORMAL, TY_VOLADOR, 16 },  // 17 normal/volador
  { "PIDGEOT", 0, 0, R_EVO, 0x8C4D, 83, 80, 75, 101, 0, TY_NORMAL, TY_VOLADOR, 16 },  // 18 normal/volador
  { "RATTATA", 20, 20, R_COMUN, 0x8C4D, 30, 56, 35, 72, 0, TY_NORMAL, TY_NONE, 19 },  // 19 normal
  { "RATICATE", 0, 0, R_EVO, 0x8C4D, 55, 81, 60, 97, 0, TY_NORMAL, TY_NONE, 19 },  // 20 normal
  { "SPEAROW", 22, 20, R_COMUN, 0x8C4D, 40, 60, 30, 70, 0, TY_NORMAL, TY_VOLADOR, 21 },  // 21 normal/volador
  { "FEAROW", 0, 0, R_EVO, 0x8C4D, 65, 90, 65, 100, 0, TY_NORMAL, TY_VOLADOR, 21 },  // 22 normal/volador
  { "EKANS", 24, 22, R_COMUN, 0x8A73, 35, 60, 44, 55, 7, TY_VENENO, TY_NONE, 23 },  // 23 veneno
  { "ARBOK", 0, 0, R_EVO, 0x8A73, 60, 95, 69, 80, 7, TY_VENENO, TY_NONE, 23 },  // 24 veneno
  { "PIKACHU", 26, 30, R_EVO, 0xBCA1, 35, 55, 40, 90, 6, TY_ELECTRICO, TY_NONE, 172 },  // 25 electrico
  { "RAICHU", 0, 0, R_EVO, 0xBCA1, 60, 90, 55, 110, 6, TY_ELECTRICO, TY_NONE, 172 },  // 26 electrico
  { "SANDSHREW", 28, 22, R_COMUN, 0xB447, 50, 75, 85, 40, 4, TY_TIERRA, TY_NONE, 27 },  // 27 tierra
  { "SANDSLASH", 0, 0, R_EVO, 0xB447, 75, 100, 110, 65, 4, TY_TIERRA, TY_NONE, 27 },  // 28 tierra
  { "NIDORAN H", 30, 16, R_COMUN, 0x8A73, 55, 47, 52, 41, 7, TY_VENENO, TY_NONE, 29 },  // 29 veneno
  { "NIDORINA", 31, 30, R_EVO, 0x8A73, 70, 62, 67, 56, 7, TY_VENENO, TY_NONE, 29 },  // 30 veneno
  { "NIDOQUEEN", 0, 0, R_EVO, 0x8A73, 90, 92, 87, 76, 7, TY_VENENO, TY_TIERRA, 29 },  // 31 veneno/tierra
  { "NIDORAN M", 33, 16, R_COMUN, 0x8A73, 46, 57, 40, 50, 7, TY_VENENO, TY_NONE, 32 },  // 32 veneno
  { "NIDORINO", 34, 30, R_EVO, 0x8A73, 61, 72, 57, 65, 7, TY_VENENO, TY_NONE, 32 },  // 33 veneno
  { "NIDOKING", 0, 0, R_EVO, 0x8A73, 81, 102, 77, 85, 7, TY_VENENO, TY_TIERRA, 32 },  // 34 veneno/tierra
  { "CLEFAIRY", 36, 30, R_EVO, 0xC333, 70, 45, 48, 35, 0, TY_HADA, TY_NONE, 173 },  // 35 hada
  { "CLEFABLE", 0, 0, R_EVO, 0xC333, 95, 70, 73, 60, 0, TY_HADA, TY_NONE, 173 },  // 36 hada
  { "VULPIX", 38, 30, R_COMUN, 0xEA87, 38, 41, 40, 65, 3, TY_FUEGO, TY_NONE, 37 },  // 37 fuego
  { "NINETALES", 0, 0, R_EVO, 0xEA87, 73, 76, 75, 100, 3, TY_FUEGO, TY_NONE, 37 },  // 38 fuego
  { "JIGGLYPUFF", 40, 30, R_EVO, 0x8C4D, 115, 45, 20, 20, 0, TY_NORMAL, TY_HADA, 174 },  // 39 normal/hada
  { "WIGGLYTUFF", 0, 0, R_EVO, 0x8C4D, 140, 70, 45, 45, 0, TY_NORMAL, TY_HADA, 174 },  // 40 normal/hada
  { "ZUBAT", 42, 22, R_COMUN, 0x8A73, 40, 45, 35, 55, 7, TY_VENENO, TY_VOLADOR, 41 },  // 41 veneno/volador
  { "GOLBAT", 169, 25, R_EVO, 0x8A73, 75, 80, 70, 90, 7, TY_VENENO, TY_VOLADOR, 41 },  // 42 veneno/volador
  { "ODDISH", 44, 21, R_COMUN, 0x3C49, 45, 50, 55, 30, 2, TY_PLANTA, TY_VENENO, 43 },  // 43 planta/veneno
  { "GLOOM", 45, 36, R_EVO, 0x3C49, 60, 65, 70, 40, 2, TY_PLANTA, TY_VENENO, 43 },  // 44 planta/veneno
  { "VILEPLUME", 0, 0, R_EVO, 0x3C49, 75, 80, 85, 50, 2, TY_PLANTA, TY_VENENO, 43 },  // 45 planta/veneno
  { "PARAS", 47, 24, R_COMUN, 0x7CC4, 35, 70, 55, 25, 2, TY_BICHO, TY_PLANTA, 46 },  // 46 bicho/planta
  { "PARASECT", 0, 0, R_EVO, 0x7CC4, 60, 95, 80, 30, 2, TY_BICHO, TY_PLANTA, 46 },  // 47 bicho/planta
  { "VENONAT", 49, 31, R_COMUN, 0x7CC4, 60, 55, 50, 45, 2, TY_BICHO, TY_VENENO, 48 },  // 48 bicho/veneno
  { "VENOMOTH", 0, 0, R_EVO, 0x7CC4, 70, 65, 60, 90, 2, TY_BICHO, TY_VENENO, 48 },  // 49 bicho/veneno
  { "DIGLETT", 51, 26, R_COMUN, 0xB447, 10, 55, 25, 95, 4, TY_TIERRA, TY_NONE, 50 },  // 50 tierra
  { "DUGTRIO", 0, 0, R_EVO, 0xB447, 35, 100, 50, 120, 4, TY_TIERRA, TY_NONE, 50 },  // 51 tierra
  { "MEOWTH", 53, 28, R_COMUN, 0x8C4D, 40, 45, 35, 90, 0, TY_NORMAL, TY_NONE, 52 },  // 52 normal
  { "PERSIAN", 0, 0, R_EVO, 0x8C4D, 65, 70, 60, 115, 0, TY_NORMAL, TY_NONE, 52 },  // 53 normal
  { "PSYDUCK", 55, 33, R_COMUN, 0x4C98, 50, 52, 48, 55, 1, TY_AGUA, TY_NONE, 54 },  // 54 agua
  { "GOLDUCK", 0, 0, R_EVO, 0x4C98, 80, 82, 78, 85, 1, TY_AGUA, TY_NONE, 54 },  // 55 agua
  { "MANKEY", 57, 28, R_COMUN, 0xA2A5, 40, 80, 35, 70, 0, TY_LUCHA, TY_NONE, 56 },  // 56 lucha
  { "PRIMEAPE", 0, 0, R_EVO, 0xA2A5, 65, 105, 60, 95, 0, TY_LUCHA, TY_NONE, 56 },  // 57 lucha
  { "GROWLITHE", 59, 30, R_RARO, 0xEA87, 55, 70, 45, 60, 3, TY_FUEGO, TY_NONE, 58 },  // 58 fuego
  { "ARCANINE", 0, 0, R_EVO, 0xEA87, 90, 110, 80, 95, 3, TY_FUEGO, TY_NONE, 58 },  // 59 fuego
  { "POLIWAG", 61, 25, R_COMUN, 0x4C98, 40, 50, 40, 90, 1, TY_AGUA, TY_NONE, 60 },  // 60 agua
  { "POLIWHIRL", 62, 36, R_EVO, 0x4C98, 65, 65, 65, 90, 1, TY_AGUA, TY_NONE, 60 },  // 61 agua
  { "POLIWRATH", 0, 0, R_EVO, 0x4C98, 90, 95, 95, 70, 1, TY_AGUA, TY_LUCHA, 60 },  // 62 agua/lucha
  { "ABRA", 64, 16, R_COMUN, 0xD28F, 25, 20, 15, 90, 8, TY_PSIQUICO, TY_NONE, 63 },  // 63 psiquico
  { "KADABRA", 65, 40, R_EVO, 0xD28F, 40, 35, 30, 105, 8, TY_PSIQUICO, TY_NONE, 63 },  // 64 psiquico
  { "ALAKAZAM", 0, 0, R_EVO, 0xD28F, 55, 50, 45, 120, 8, TY_PSIQUICO, TY_NONE, 63 },  // 65 psiquico
  { "MACHOP", 67, 28, R_COMUN, 0xA2A5, 70, 80, 50, 35, 0, TY_LUCHA, TY_NONE, 66 },  // 66 lucha
  { "MACHOKE", 68, 40, R_EVO, 0xA2A5, 80, 100, 70, 45, 0, TY_LUCHA, TY_NONE, 66 },  // 67 lucha
  { "MACHAMP", 0, 0, R_EVO, 0xA2A5, 90, 130, 80, 55, 0, TY_LUCHA, TY_NONE, 66 },  // 68 lucha
  { "BELLSPROUT", 70, 21, R_COMUN, 0x3C49, 50, 75, 35, 40, 2, TY_PLANTA, TY_VENENO, 69 },  // 69 planta/veneno
  { "WEEPINBELL", 71, 36, R_EVO, 0x3C49, 65, 90, 50, 55, 2, TY_PLANTA, TY_VENENO, 69 },  // 70 planta/veneno
  { "VICTREEBEL", 0, 0, R_EVO, 0x3C49, 80, 105, 65, 70, 2, TY_PLANTA, TY_VENENO, 69 },  // 71 planta/veneno
  { "TENTACOOL", 73, 30, R_COMUN, 0x4C98, 40, 40, 35, 70, 1, TY_AGUA, TY_VENENO, 72 },  // 72 agua/veneno
  { "TENTACRUEL", 0, 0, R_EVO, 0x4C98, 80, 70, 65, 100, 1, TY_AGUA, TY_VENENO, 72 },  // 73 agua/veneno
  { "GEODUDE", 75, 25, R_COMUN, 0x9407, 40, 80, 100, 20, 4, TY_ROCA, TY_TIERRA, 74 },  // 74 roca/tierra
  { "GRAVELER", 76, 40, R_EVO, 0x9407, 55, 95, 115, 35, 4, TY_ROCA, TY_TIERRA, 74 },  // 75 roca/tierra
  { "GOLEM", 0, 0, R_EVO, 0x9407, 80, 120, 130, 45, 4, TY_ROCA, TY_TIERRA, 74 },  // 76 roca/tierra
  { "PONYTA", 78, 40, R_RARO, 0xEA87, 50, 85, 55, 90, 3, TY_FUEGO, TY_NONE, 77 },  // 77 fuego
  { "RAPIDASH", 0, 0, R_EVO, 0xEA87, 65, 100, 70, 105, 3, TY_FUEGO, TY_NONE, 77 },  // 78 fuego
  { "SLOWPOKE", 80, 37, R_COMUN, 0x4C98, 90, 65, 65, 15, 1, TY_AGUA, TY_PSIQUICO, 79 },  // 79 agua/psiquico
  { "SLOWBRO", 0, 0, R_EVO, 0x4C98, 95, 75, 110, 30, 1, TY_AGUA, TY_PSIQUICO, 79 },  // 80 agua/psiquico
  { "MAGNEMITE", 82, 30, R_COMUN, 0xBCA1, 25, 35, 70, 45, 6, TY_ELECTRICO, TY_ACERO, 81 },  // 81 electrico/acero
  { "MAGNETON", 0, 0, R_EVO, 0xBCA1, 50, 60, 95, 70, 6, TY_ELECTRICO, TY_ACERO, 81 },  // 82 electrico/acero
  { "FARFETCHD", 0, 0, R_RARO, 0x8C4D, 52, 90, 55, 60, 0, TY_NORMAL, TY_VOLADOR, 83 },  // 83 normal/volador
  { "DODUO", 85, 31, R_COMUN, 0x8C4D, 35, 85, 45, 75, 0, TY_NORMAL, TY_VOLADOR, 84 },  // 84 normal/volador
  { "DODRIO", 0, 0, R_EVO, 0x8C4D, 60, 110, 70, 110, 0, TY_NORMAL, TY_VOLADOR, 84 },  // 85 normal/volador
  { "SEEL", 87, 34, R_COMUN, 0x4C98, 65, 45, 55, 45, 1, TY_AGUA, TY_NONE, 86 },  // 86 agua
  { "DEWGONG", 0, 0, R_EVO, 0x4C98, 90, 70, 80, 70, 1, TY_AGUA, TY_HIELO, 86 },  // 87 agua/hielo
  { "GRIMER", 89, 38, R_RARO, 0x8A73, 80, 80, 50, 25, 7, TY_VENENO, TY_NONE, 88 },  // 88 veneno
  { "MUK", 0, 0, R_EVO, 0x8A73, 105, 105, 75, 50, 7, TY_VENENO, TY_NONE, 88 },  // 89 veneno
  { "SHELLDER", 91, 30, R_COMUN, 0x4C98, 30, 65, 100, 40, 1, TY_AGUA, TY_NONE, 90 },  // 90 agua
  { "CLOYSTER", 0, 0, R_EVO, 0x4C98, 50, 95, 180, 70, 1, TY_AGUA, TY_HIELO, 90 },  // 91 agua/hielo
  { "GASTLY", 93, 25, R_COMUN, 0x6AD3, 30, 35, 30, 80, 8, TY_FANTASMA, TY_VENENO, 92 },  // 92 fantasma/veneno
  { "HAUNTER", 94, 40, R_EVO, 0x6AD3, 45, 50, 45, 95, 8, TY_FANTASMA, TY_VENENO, 92 },  // 93 fantasma/veneno
  { "GENGAR", 0, 0, R_EVO, 0x6AD3, 60, 65, 60, 110, 8, TY_FANTASMA, TY_VENENO, 92 },  // 94 fantasma/veneno
  { "ONIX", 208, 40, R_RARO, 0x9407, 35, 45, 160, 70, 4, TY_ROCA, TY_TIERRA, 95 },  // 95 roca/tierra
  { "DROWZEE", 97, 26, R_COMUN, 0xD28F, 60, 48, 45, 42, 8, TY_PSIQUICO, TY_NONE, 96 },  // 96 psiquico
  { "HYPNO", 0, 0, R_EVO, 0xD28F, 85, 73, 70, 67, 8, TY_PSIQUICO, TY_NONE, 96 },  // 97 psiquico
  { "KRABBY", 99, 28, R_COMUN, 0x4C98, 30, 105, 90, 50, 1, TY_AGUA, TY_NONE, 98 },  // 98 agua
  { "KINGLER", 0, 0, R_EVO, 0x4C98, 55, 130, 115, 75, 1, TY_AGUA, TY_NONE, 98 },  // 99 agua
  { "VOLTORB", 101, 30, R_COMUN, 0xBCA1, 40, 30, 50, 100, 6, TY_ELECTRICO, TY_NONE, 100 },  // 100 electrico
  { "ELECTRODE", 0, 0, R_EVO, 0xBCA1, 60, 50, 70, 150, 6, TY_ELECTRICO, TY_NONE, 100 },  // 101 electrico
  { "EXEGGCUTE", 103, 30, R_COMUN, 0x3C49, 60, 40, 80, 40, 2, TY_PLANTA, TY_PSIQUICO, 102 },  // 102 planta/psiquico
  { "EXEGGUTOR", 0, 0, R_EVO, 0x3C49, 95, 95, 85, 55, 2, TY_PLANTA, TY_PSIQUICO, 102 },  // 103 planta/psiquico
  { "CUBONE", 105, 28, R_COMUN, 0xB447, 50, 50, 95, 35, 4, TY_TIERRA, TY_NONE, 104 },  // 104 tierra
  { "MAROWAK", 0, 0, R_EVO, 0xB447, 60, 80, 110, 45, 4, TY_TIERRA, TY_NONE, 104 },  // 105 tierra
  { "HITMONLEE", 0, 0, R_EVO, 0xA2A5, 50, 120, 53, 87, 0, TY_LUCHA, TY_NONE, 236 },  // 106 lucha
  { "HITMONCHAN", 0, 0, R_EVO, 0xA2A5, 50, 105, 79, 76, 0, TY_LUCHA, TY_NONE, 236 },  // 107 lucha
  { "LICKITUNG", 0, 0, R_RARO, 0x8C4D, 90, 55, 75, 30, 0, TY_NORMAL, TY_NONE, 108 },  // 108 normal
  { "KOFFING", 110, 35, R_COMUN, 0x8A73, 40, 65, 95, 35, 7, TY_VENENO, TY_NONE, 109 },  // 109 veneno
  { "WEEZING", 0, 0, R_EVO, 0x8A73, 65, 90, 120, 60, 7, TY_VENENO, TY_NONE, 109 },  // 110 veneno
  { "RHYHORN", 112, 42, R_RARO, 0xB447, 80, 85, 95, 25, 4, TY_TIERRA, TY_ROCA, 111 },  // 111 tierra/roca
  { "RHYDON", 0, 0, R_EVO, 0xB447, 105, 130, 120, 40, 4, TY_TIERRA, TY_ROCA, 111 },  // 112 tierra/roca
  { "CHANSEY", 242, 25, R_RARO, 0x8C4D, 250, 5, 5, 50, 0, TY_NORMAL, TY_NONE, 113 },  // 113 normal
  { "TANGELA", 0, 0, R_RARO, 0x3C49, 65, 55, 115, 60, 2, TY_PLANTA, TY_NONE, 114 },  // 114 planta
  { "KANGASKHAN", 0, 0, R_RARO, 0x8C4D, 105, 95, 80, 90, 0, TY_NORMAL, TY_NONE, 115 },  // 115 normal
  { "HORSEA", 117, 32, R_COMUN, 0x4C98, 30, 40, 70, 60, 1, TY_AGUA, TY_NONE, 116 },  // 116 agua
  { "SEADRA", 230, 40, R_EVO, 0x4C98, 55, 65, 95, 85, 1, TY_AGUA, TY_NONE, 116 },  // 117 agua
  { "GOLDEEN", 119, 33, R_COMUN, 0x4C98, 45, 67, 60, 63, 1, TY_AGUA, TY_NONE, 118 },  // 118 agua
  { "SEAKING", 0, 0, R_EVO, 0x4C98, 80, 92, 65, 68, 1, TY_AGUA, TY_NONE, 118 },  // 119 agua
  { "STARYU", 121, 30, R_COMUN, 0x4C98, 30, 45, 55, 85, 1, TY_AGUA, TY_NONE, 120 },  // 120 agua
  { "STARMIE", 0, 0, R_EVO, 0x4C98, 60, 75, 85, 115, 1, TY_AGUA, TY_PSIQUICO, 120 },  // 121 agua/psiquico
  { "MR. MIME", 0, 0, R_RARO, 0xD28F, 40, 45, 65, 90, 8, TY_PSIQUICO, TY_HADA, 122 },  // 122 psiquico/hada
  { "SCYTHER", 212, 40, R_RARO, 0x7CC4, 70, 110, 80, 105, 2, TY_BICHO, TY_VOLADOR, 123 },  // 123 bicho/volador
  { "JYNX", 0, 0, R_EVO, 0x4DB8, 65, 50, 35, 95, 5, TY_HIELO, TY_PSIQUICO, 238 },  // 124 hielo/psiquico
  { "ELECTABUZZ", 0, 0, R_EVO, 0xBCA1, 65, 83, 57, 105, 6, TY_ELECTRICO, TY_NONE, 239 },  // 125 electrico
  { "MAGMAR", 0, 0, R_EVO, 0xEA87, 65, 95, 57, 93, 3, TY_FUEGO, TY_NONE, 240 },  // 126 fuego
  { "PINSIR", 0, 0, R_RARO, 0x7CC4, 65, 125, 100, 85, 2, TY_BICHO, TY_NONE, 127 },  // 127 bicho
  { "TAUROS", 0, 0, R_RARO, 0x8C4D, 75, 100, 95, 110, 0, TY_NORMAL, TY_NONE, 128 },  // 128 normal
  { "MAGIKARP", 130, 20, R_COMUN, 0x4C98, 20, 10, 55, 80, 1, TY_AGUA, TY_NONE, 129 },  // 129 agua
  { "GYARADOS", 0, 0, R_EVO, 0x4C98, 95, 125, 79, 81, 1, TY_AGUA, TY_VOLADOR, 129 },  // 130 agua/volador
  { "LAPRAS", 0, 0, R_RARO, 0x4C98, 130, 85, 80, 60, 1, TY_AGUA, TY_HIELO, 131 },  // 131 agua/hielo
  { "DITTO", 0, 0, R_RARO, 0x8C4D, 48, 48, 48, 48, 0, TY_NORMAL, TY_NONE, 132 },  // 132 normal
  { "EEVEE", 134, 30, R_COMUN, 0x8C4D, 55, 55, 50, 55, 0, TY_NORMAL, TY_NONE, 133 },  // 133 normal
  { "VAPOREON", 0, 0, R_EVO, 0x4C98, 130, 65, 60, 65, 1, TY_AGUA, TY_NONE, 133 },  // 134 agua
  { "JOLTEON", 0, 0, R_EVO, 0xBCA1, 65, 65, 60, 130, 6, TY_ELECTRICO, TY_NONE, 133 },  // 135 electrico
  { "FLAREON", 0, 0, R_EVO, 0xEA87, 65, 130, 60, 65, 3, TY_FUEGO, TY_NONE, 133 },  // 136 fuego
  { "PORYGON", 233, 40, R_RARO, 0x8C4D, 65, 60, 70, 40, 0, TY_NORMAL, TY_NONE, 137 },  // 137 normal
  { "OMANYTE", 139, 40, R_ENCUENTRO, 0x9407, 35, 40, 100, 35, 1, TY_ROCA, TY_AGUA, 138 },  // 138 roca/agua
  { "OMASTAR", 0, 0, R_EVO, 0x9407, 70, 60, 125, 55, 1, TY_ROCA, TY_AGUA, 138 },  // 139 roca/agua
  { "KABUTO", 141, 40, R_ENCUENTRO, 0x9407, 30, 80, 90, 55, 1, TY_ROCA, TY_AGUA, 140 },  // 140 roca/agua
  { "KABUTOPS", 0, 0, R_EVO, 0x9407, 60, 115, 105, 80, 1, TY_ROCA, TY_AGUA, 140 },  // 141 roca/agua
  { "AERODACTYL", 0, 0, R_ENCUENTRO, 0x9407, 80, 105, 65, 130, 4, TY_ROCA, TY_VOLADOR, 142 },  // 142 roca/volador
  { "SNORLAX", 0, 0, R_RARO, 0x8C4D, 160, 110, 65, 30, 0, TY_NORMAL, TY_NONE, 143 },  // 143 normal
  { "ARTICUNO", 0, 0, R_ENCUENTRO, 0x4DB8, 90, 85, 100, 85, 5, TY_HIELO, TY_VOLADOR, 144 },  // 144 hielo/volador
  { "ZAPDOS", 0, 0, R_ENCUENTRO, 0xBCA1, 90, 90, 85, 100, 6, TY_ELECTRICO, TY_VOLADOR, 145 },  // 145 electrico/volador
  { "MOLTRES", 0, 0, R_ENCUENTRO, 0xEA87, 90, 100, 90, 90, 3, TY_FUEGO, TY_VOLADOR, 146 },  // 146 fuego/volador
  { "DRATINI", 148, 30, R_ENCUENTRO, 0x5A98, 41, 64, 45, 50, 1, TY_DRAGON, TY_NONE, 147 },  // 147 dragon
  { "DRAGONAIR", 149, 55, R_EVO, 0x5A98, 61, 84, 65, 70, 1, TY_DRAGON, TY_NONE, 147 },  // 148 dragon
  { "DRAGONITE", 0, 0, R_EVO, 0x5A98, 91, 134, 95, 80, 1, TY_DRAGON, TY_VOLADOR, 147 },  // 149 dragon/volador
  { "MEWTWO", 0, 0, R_ENCUENTRO, 0xD28F, 106, 110, 90, 130, 8, TY_PSIQUICO, TY_NONE, 150 },  // 150 psiquico
  { "MEW", 0, 0, R_ENCUENTRO, 0xD28F, 100, 100, 100, 100, 8, TY_PSIQUICO, TY_NONE, 151 },  // 151 psiquico
  { "CHIKORITA", 153, 16, R_COMUN, 0x3C49, 45, 49, 65, 45, 2, TY_PLANTA, TY_NONE, 152 },  // 152 planta
  { "BAYLEEF", 154, 32, R_EVO, 0x3C49, 60, 62, 80, 60, 2, TY_PLANTA, TY_NONE, 152 },  // 153 planta
  { "MEGANIUM", 0, 0, R_EVO, 0x3C49, 80, 82, 100, 80, 2, TY_PLANTA, TY_NONE, 152 },  // 154 planta
  { "CYNDAQUIL", 156, 14, R_COMUN, 0xEA87, 39, 52, 43, 65, 3, TY_FUEGO, TY_NONE, 155 },  // 155 fuego
  { "QUILAVA", 157, 36, R_EVO, 0xEA87, 58, 64, 58, 80, 3, TY_FUEGO, TY_NONE, 155 },  // 156 fuego
  { "TYPHLOSION", 0, 0, R_EVO, 0xEA87, 78, 84, 78, 100, 3, TY_FUEGO, TY_NONE, 155 },  // 157 fuego
  { "TOTODILE", 159, 18, R_COMUN, 0x4C98, 50, 65, 64, 43, 1, TY_AGUA, TY_NONE, 158 },  // 158 agua
  { "CROCONAW", 160, 30, R_EVO, 0x4C98, 65, 80, 80, 58, 1, TY_AGUA, TY_NONE, 158 },  // 159 agua
  { "FERALIGATR", 0, 0, R_EVO, 0x4C98, 85, 105, 100, 78, 1, TY_AGUA, TY_NONE, 158 },  // 160 agua
  { "SENTRET", 162, 15, R_COMUN, 0x8C4D, 35, 46, 34, 20, 0, TY_NORMAL, TY_NONE, 161 },  // 161 normal
  { "FURRET", 0, 0, R_EVO, 0x8C4D, 85, 76, 64, 90, 0, TY_NORMAL, TY_NONE, 161 },  // 162 normal
  { "HOOTHOOT", 164, 20, R_COMUN, 0x8C4D, 60, 30, 30, 50, 0, TY_NORMAL, TY_VOLADOR, 163 },  // 163 normal/volador
  { "NOCTOWL", 0, 0, R_EVO, 0x8C4D, 100, 50, 50, 70, 0, TY_NORMAL, TY_VOLADOR, 163 },  // 164 normal/volador
  { "LEDYBA", 166, 18, R_COMUN, 0x7CC4, 40, 20, 30, 55, 2, TY_BICHO, TY_VOLADOR, 165 },  // 165 bicho/volador
  { "LEDIAN", 0, 0, R_EVO, 0x7CC4, 55, 35, 50, 85, 2, TY_BICHO, TY_VOLADOR, 165 },  // 166 bicho/volador
  { "SPINARAK", 168, 22, R_COMUN, 0x7CC4, 40, 60, 40, 30, 2, TY_BICHO, TY_VENENO, 167 },  // 167 bicho/veneno
  { "ARIADOS", 0, 0, R_EVO, 0x7CC4, 70, 90, 70, 40, 2, TY_BICHO, TY_VENENO, 167 },  // 168 bicho/veneno
  { "CROBAT", 0, 0, R_EVO, 0x8A73, 85, 90, 80, 130, 7, TY_VENENO, TY_VOLADOR, 41 },  // 169 veneno/volador
  { "CHINCHOU", 171, 27, R_COMUN, 0x4C98, 75, 38, 38, 67, 1, TY_AGUA, TY_ELECTRICO, 170 },  // 170 agua/electrico
  { "LANTURN", 0, 0, R_EVO, 0x4C98, 125, 58, 58, 67, 1, TY_AGUA, TY_ELECTRICO, 170 },  // 171 agua/electrico
  { "PICHU", 25, 25, R_COMUN, 0xBCA1, 20, 40, 15, 60, 6, TY_ELECTRICO, TY_NONE, 172 },  // 172 electrico
  { "CLEFFA", 35, 25, R_COMUN, 0xC333, 50, 25, 28, 15, 0, TY_HADA, TY_NONE, 173 },  // 173 hada
  { "IGGLYBUFF", 39, 25, R_COMUN, 0x8C4D, 90, 30, 15, 15, 0, TY_NORMAL, TY_HADA, 174 },  // 174 normal/hada
  { "TOGEPI", 176, 25, R_COMUN, 0xC333, 35, 20, 65, 20, 0, TY_HADA, TY_NONE, 175 },  // 175 hada
  { "TOGETIC", 0, 0, R_EVO, 0xC333, 55, 40, 85, 40, 0, TY_HADA, TY_VOLADOR, 175 },  // 176 hada/volador
  { "NATU", 178, 25, R_COMUN, 0xD28F, 40, 50, 45, 70, 8, TY_PSIQUICO, TY_VOLADOR, 177 },  // 177 psiquico/volador
  { "XATU", 0, 0, R_EVO, 0xD28F, 65, 75, 70, 95, 8, TY_PSIQUICO, TY_VOLADOR, 177 },  // 178 psiquico/volador
  { "MAREEP", 180, 15, R_COMUN, 0xBCA1, 55, 40, 40, 35, 6, TY_ELECTRICO, TY_NONE, 179 },  // 179 electrico
  { "FLAAFFY", 181, 30, R_EVO, 0xBCA1, 70, 55, 55, 45, 6, TY_ELECTRICO, TY_NONE, 179 },  // 180 electrico
  { "AMPHAROS", 0, 0, R_EVO, 0xBCA1, 90, 75, 85, 55, 6, TY_ELECTRICO, TY_NONE, 179 },  // 181 electrico
  { "BELLOSSOM", 0, 0, R_EVO, 0x3C49, 75, 80, 95, 50, 2, TY_PLANTA, TY_NONE, 43 },  // 182 planta
  { "MARILL", 184, 18, R_EVO, 0x4C98, 70, 20, 50, 40, 1, TY_AGUA, TY_HADA, 298 },  // 183 agua/hada
  { "AZUMARILL", 0, 0, R_EVO, 0x4C98, 100, 50, 80, 50, 1, TY_AGUA, TY_HADA, 298 },  // 184 agua/hada
  { "SUDOWOODO", 0, 0, R_COMUN, 0x9407, 70, 100, 115, 30, 4, TY_ROCA, TY_NONE, 185 },  // 185 roca
  { "POLITOED", 0, 0, R_EVO, 0x4C98, 90, 75, 75, 70, 1, TY_AGUA, TY_NONE, 60 },  // 186 agua
  { "HOPPIP", 188, 18, R_COMUN, 0x3C49, 35, 35, 40, 50, 2, TY_PLANTA, TY_VOLADOR, 187 },  // 187 planta/volador
  { "SKIPLOOM", 189, 27, R_EVO, 0x3C49, 55, 45, 50, 80, 2, TY_PLANTA, TY_VOLADOR, 187 },  // 188 planta/volador
  { "JUMPLUFF", 0, 0, R_EVO, 0x3C49, 75, 55, 70, 110, 2, TY_PLANTA, TY_VOLADOR, 187 },  // 189 planta/volador
  { "AIPOM", 0, 0, R_RARO, 0x8C4D, 55, 70, 55, 85, 0, TY_NORMAL, TY_NONE, 190 },  // 190 normal
  { "SUNKERN", 192, 30, R_COMUN, 0x3C49, 30, 30, 30, 30, 2, TY_PLANTA, TY_NONE, 191 },  // 191 planta
  { "SUNFLORA", 0, 0, R_EVO, 0x3C49, 75, 75, 55, 30, 2, TY_PLANTA, TY_NONE, 191 },  // 192 planta
  { "YANMA", 0, 0, R_COMUN, 0x7CC4, 65, 65, 45, 95, 2, TY_BICHO, TY_VOLADOR, 193 },  // 193 bicho/volador
  { "WOOPER", 195, 20, R_COMUN, 0x4C98, 55, 45, 45, 15, 1, TY_AGUA, TY_TIERRA, 194 },  // 194 agua/tierra
  { "QUAGSIRE", 0, 0, R_EVO, 0x4C98, 95, 85, 85, 35, 1, TY_AGUA, TY_TIERRA, 194 },  // 195 agua/tierra
  { "ESPEON", 0, 0, R_EVO, 0xD28F, 65, 65, 60, 110, 8, TY_PSIQUICO, TY_NONE, 133 },  // 196 psiquico
  { "UMBREON", 0, 0, R_EVO, 0x5A47, 95, 65, 110, 65, 2, TY_SINIESTRO, TY_NONE, 133 },  // 197 siniestro
  { "MURKROW", 0, 0, R_RARO, 0x5A47, 60, 85, 42, 91, 2, TY_SINIESTRO, TY_VOLADOR, 198 },  // 198 siniestro/volador
  { "SLOWKING", 0, 0, R_EVO, 0x4C98, 95, 75, 80, 30, 1, TY_AGUA, TY_PSIQUICO, 79 },  // 199 agua/psiquico
  { "MISDREAVUS", 0, 0, R_RARO, 0x6AD3, 60, 60, 60, 85, 8, TY_FANTASMA, TY_NONE, 200 },  // 200 fantasma
  { "UNOWN", 0, 0, R_COMUN, 0xD28F, 48, 72, 48, 48, 8, TY_PSIQUICO, TY_NONE, 201 },  // 201 psiquico
  { "WOBBUFFET", 0, 0, R_EVO, 0xD28F, 190, 33, 58, 33, 8, TY_PSIQUICO, TY_NONE, 360 },  // 202 psiquico
  { "GIRAFARIG", 0, 0, R_COMUN, 0x8C4D, 70, 80, 65, 85, 0, TY_NORMAL, TY_PSIQUICO, 203 },  // 203 normal/psiquico
  { "PINECO", 205, 31, R_COMUN, 0x7CC4, 50, 65, 90, 15, 2, TY_BICHO, TY_NONE, 204 },  // 204 bicho
  { "FORRETRESS", 0, 0, R_EVO, 0x7CC4, 75, 90, 140, 40, 2, TY_BICHO, TY_ACERO, 204 },  // 205 bicho/acero
  { "DUNSPARCE", 0, 0, R_COMUN, 0x8C4D, 100, 70, 70, 45, 0, TY_NORMAL, TY_NONE, 206 },  // 206 normal
  { "GLIGAR", 0, 0, R_COMUN, 0xB447, 65, 75, 105, 85, 4, TY_TIERRA, TY_VOLADOR, 207 },  // 207 tierra/volador
  { "STEELIX", 0, 0, R_EVO, 0x6BF1, 75, 85, 200, 30, 4, TY_ACERO, TY_TIERRA, 95 },  // 208 acero/tierra
  { "SNUBBULL", 210, 23, R_COMUN, 0xC333, 60, 80, 50, 30, 0, TY_HADA, TY_NONE, 209 },  // 209 hada
  { "GRANBULL", 0, 0, R_EVO, 0xC333, 90, 120, 75, 45, 0, TY_HADA, TY_NONE, 209 },  // 210 hada
  { "QWILFISH", 0, 0, R_RARO, 0x4C98, 65, 95, 85, 85, 1, TY_AGUA, TY_VENENO, 211 },  // 211 agua/veneno
  { "SCIZOR", 0, 0, R_EVO, 0x7CC4, 70, 130, 100, 65, 2, TY_BICHO, TY_ACERO, 123 },  // 212 bicho/acero
  { "SHUCKLE", 0, 0, R_COMUN, 0x7CC4, 20, 10, 230, 5, 2, TY_BICHO, TY_ROCA, 213 },  // 213 bicho/roca
  { "HERACROSS", 0, 0, R_RARO, 0x7CC4, 80, 125, 75, 85, 2, TY_BICHO, TY_LUCHA, 214 },  // 214 bicho/lucha
  { "SNEASEL", 0, 0, R_COMUN, 0x5A47, 55, 95, 55, 115, 2, TY_SINIESTRO, TY_HIELO, 215 },  // 215 siniestro/hielo
  { "TEDDIURSA", 217, 30, R_COMUN, 0x8C4D, 60, 80, 50, 40, 0, TY_NORMAL, TY_NONE, 216 },  // 216 normal
  { "URSARING", 0, 0, R_EVO, 0x8C4D, 90, 130, 75, 55, 0, TY_NORMAL, TY_NONE, 216 },  // 217 normal
  { "SLUGMA", 219, 38, R_COMUN, 0xEA87, 40, 40, 40, 20, 3, TY_FUEGO, TY_NONE, 218 },  // 218 fuego
  { "MAGCARGO", 0, 0, R_EVO, 0xEA87, 60, 50, 120, 30, 3, TY_FUEGO, TY_ROCA, 218 },  // 219 fuego/roca
  { "SWINUB", 221, 33, R_COMUN, 0x4DB8, 50, 50, 40, 50, 5, TY_HIELO, TY_TIERRA, 220 },  // 220 hielo/tierra
  { "PILOSWINE", 0, 0, R_EVO, 0x4DB8, 100, 100, 80, 50, 5, TY_HIELO, TY_TIERRA, 220 },  // 221 hielo/tierra
  { "CORSOLA", 0, 0, R_COMUN, 0x4C98, 65, 55, 95, 35, 1, TY_AGUA, TY_ROCA, 222 },  // 222 agua/roca
  { "REMORAID", 224, 25, R_COMUN, 0x4C98, 35, 65, 35, 65, 1, TY_AGUA, TY_NONE, 223 },  // 223 agua
  { "OCTILLERY", 0, 0, R_EVO, 0x4C98, 75, 105, 75, 45, 1, TY_AGUA, TY_NONE, 223 },  // 224 agua
  { "DELIBIRD", 0, 0, R_RARO, 0x4DB8, 45, 55, 45, 75, 5, TY_HIELO, TY_VOLADOR, 225 },  // 225 hielo/volador
  { "MANTINE", 0, 0, R_COMUN, 0x4C98, 85, 40, 70, 70, 1, TY_AGUA, TY_VOLADOR, 226 },  // 226 agua/volador
  { "SKARMORY", 0, 0, R_RARO, 0x6BF1, 65, 80, 140, 70, 4, TY_ACERO, TY_VOLADOR, 227 },  // 227 acero/volador
  { "HOUNDOUR", 229, 24, R_COMUN, 0x5A47, 45, 60, 30, 65, 2, TY_SINIESTRO, TY_FUEGO, 228 },  // 228 siniestro/fuego
  { "HOUNDOOM", 0, 0, R_EVO, 0x5A47, 75, 90, 50, 95, 2, TY_SINIESTRO, TY_FUEGO, 228 },  // 229 siniestro/fuego
  { "KINGDRA", 0, 0, R_EVO, 0x4C98, 75, 95, 95, 85, 1, TY_AGUA, TY_DRAGON, 116 },  // 230 agua/dragon
  { "PHANPY", 232, 25, R_COMUN, 0xB447, 90, 60, 60, 40, 4, TY_TIERRA, TY_NONE, 231 },  // 231 tierra
  { "DONPHAN", 0, 0, R_EVO, 0xB447, 90, 120, 120, 50, 4, TY_TIERRA, TY_NONE, 231 },  // 232 tierra
  { "PORYGON2", 0, 0, R_EVO, 0x8C4D, 85, 80, 90, 60, 0, TY_NORMAL, TY_NONE, 137 },  // 233 normal
  { "STANTLER", 0, 0, R_RARO, 0x8C4D, 73, 95, 62, 85, 0, TY_NORMAL, TY_NONE, 234 },  // 234 normal
  { "SMEARGLE", 0, 0, R_RARO, 0x8C4D, 55, 20, 35, 75, 0, TY_NORMAL, TY_NONE, 235 },  // 235 normal
  { "TYROGUE", 106, 20, R_RARO, 0xA2A5, 35, 35, 35, 35, 0, TY_LUCHA, TY_NONE, 236 },  // 236 lucha
  { "HITMONTOP", 0, 0, R_EVO, 0xA2A5, 50, 95, 95, 70, 0, TY_LUCHA, TY_NONE, 236 },  // 237 lucha
  { "SMOOCHUM", 124, 30, R_RARO, 0x4DB8, 45, 30, 15, 65, 5, TY_HIELO, TY_PSIQUICO, 238 },  // 238 hielo/psiquico
  { "ELEKID", 125, 30, R_RARO, 0xBCA1, 45, 63, 37, 95, 6, TY_ELECTRICO, TY_NONE, 239 },  // 239 electrico
  { "MAGBY", 126, 30, R_RARO, 0xEA87, 45, 75, 37, 83, 3, TY_FUEGO, TY_NONE, 240 },  // 240 fuego
  { "MILTANK", 0, 0, R_RARO, 0x8C4D, 95, 80, 105, 100, 0, TY_NORMAL, TY_NONE, 241 },  // 241 normal
  { "BLISSEY", 0, 0, R_EVO, 0x8C4D, 255, 10, 10, 55, 0, TY_NORMAL, TY_NONE, 113 },  // 242 normal
  { "RAIKOU", 0, 0, R_ENCUENTRO, 0xBCA1, 90, 85, 75, 115, 6, TY_ELECTRICO, TY_NONE, 243 },  // 243 electrico
  { "ENTEI", 0, 0, R_ENCUENTRO, 0xEA87, 115, 115, 85, 100, 3, TY_FUEGO, TY_NONE, 244 },  // 244 fuego
  { "SUICUNE", 0, 0, R_ENCUENTRO, 0x4C98, 100, 75, 115, 85, 1, TY_AGUA, TY_NONE, 245 },  // 245 agua
  { "LARVITAR", 247, 30, R_ENCUENTRO, 0x9407, 50, 64, 50, 41, 4, TY_ROCA, TY_TIERRA, 246 },  // 246 roca/tierra
  { "PUPITAR", 248, 55, R_EVO, 0x9407, 70, 84, 70, 51, 4, TY_ROCA, TY_TIERRA, 246 },  // 247 roca/tierra
  { "TYRANITAR", 0, 0, R_EVO, 0x9407, 100, 134, 110, 61, 4, TY_ROCA, TY_SINIESTRO, 246 },  // 248 roca/siniestro
  { "LUGIA", 0, 0, R_ENCUENTRO, 0xD28F, 106, 90, 130, 110, 8, TY_PSIQUICO, TY_VOLADOR, 249 },  // 249 psiquico/volador
  { "HO-OH", 0, 0, R_ENCUENTRO, 0xEA87, 106, 130, 90, 90, 3, TY_FUEGO, TY_VOLADOR, 250 },  // 250 fuego/volador
  { "CELEBI", 0, 0, R_ENCUENTRO, 0xD28F, 100, 100, 100, 100, 8, TY_PSIQUICO, TY_PLANTA, 251 },  // 251 psiquico/planta
  { "TREECKO", 253, 16, R_COMUN, 0x3C49, 40, 45, 35, 70, 2, TY_PLANTA, TY_NONE, 252 },  // 252 planta
  { "GROVYLE", 254, 36, R_EVO, 0x3C49, 50, 65, 45, 95, 2, TY_PLANTA, TY_NONE, 252 },  // 253 planta
  { "SCEPTILE", 0, 0, R_EVO, 0x3C49, 70, 85, 65, 120, 2, TY_PLANTA, TY_NONE, 252 },  // 254 planta
  { "TORCHIC", 256, 16, R_COMUN, 0xEA87, 45, 60, 40, 45, 3, TY_FUEGO, TY_NONE, 255 },  // 255 fuego
  { "COMBUSKEN", 257, 36, R_EVO, 0xEA87, 60, 85, 60, 55, 3, TY_FUEGO, TY_LUCHA, 255 },  // 256 fuego/lucha
  { "BLAZIKEN", 0, 0, R_EVO, 0xEA87, 80, 120, 70, 80, 3, TY_FUEGO, TY_LUCHA, 255 },  // 257 fuego/lucha
  { "MUDKIP", 259, 16, R_COMUN, 0x4C98, 50, 70, 50, 40, 1, TY_AGUA, TY_NONE, 258 },  // 258 agua
  { "MARSHTOMP", 260, 36, R_EVO, 0x4C98, 70, 85, 70, 50, 1, TY_AGUA, TY_TIERRA, 258 },  // 259 agua/tierra
  { "SWAMPERT", 0, 0, R_EVO, 0x4C98, 100, 110, 90, 60, 1, TY_AGUA, TY_TIERRA, 258 },  // 260 agua/tierra
  { "POOCHYENA", 262, 18, R_COMUN, 0x5A47, 35, 55, 35, 35, 2, TY_SINIESTRO, TY_NONE, 261 },  // 261 siniestro
  { "MIGHTYENA", 0, 0, R_EVO, 0x5A47, 70, 90, 70, 70, 2, TY_SINIESTRO, TY_NONE, 261 },  // 262 siniestro
  { "ZIGZAGOON", 264, 20, R_COMUN, 0x8C4D, 38, 30, 41, 60, 0, TY_NORMAL, TY_NONE, 263 },  // 263 normal
  { "LINOONE", 0, 0, R_EVO, 0x8C4D, 78, 70, 61, 100, 0, TY_NORMAL, TY_NONE, 263 },  // 264 normal
  { "WURMPLE", 266, 7, R_COMUN, 0x7CC4, 45, 45, 35, 20, 2, TY_BICHO, TY_NONE, 265 },  // 265 bicho
  { "SILCOON", 267, 10, R_EVO, 0x7CC4, 50, 35, 55, 15, 2, TY_BICHO, TY_NONE, 265 },  // 266 bicho
  { "BEAUTIFLY", 0, 0, R_EVO, 0x7CC4, 60, 70, 50, 65, 2, TY_BICHO, TY_VOLADOR, 265 },  // 267 bicho/volador
  { "CASCOON", 269, 10, R_EVO, 0x7CC4, 50, 35, 55, 15, 2, TY_BICHO, TY_NONE, 265 },  // 268 bicho
  { "DUSTOX", 0, 0, R_EVO, 0x7CC4, 60, 50, 70, 65, 2, TY_BICHO, TY_VENENO, 265 },  // 269 bicho/veneno
  { "LOTAD", 271, 14, R_COMUN, 0x4C98, 40, 30, 30, 30, 1, TY_AGUA, TY_PLANTA, 270 },  // 270 agua/planta
  { "LOMBRE", 272, 30, R_EVO, 0x4C98, 60, 50, 50, 50, 1, TY_AGUA, TY_PLANTA, 270 },  // 271 agua/planta
  { "LUDICOLO", 0, 0, R_EVO, 0x4C98, 80, 70, 70, 70, 1, TY_AGUA, TY_PLANTA, 270 },  // 272 agua/planta
  { "SEEDOT", 274, 14, R_COMUN, 0x3C49, 40, 40, 50, 30, 2, TY_PLANTA, TY_NONE, 273 },  // 273 planta
  { "NUZLEAF", 275, 30, R_EVO, 0x3C49, 70, 70, 40, 60, 2, TY_PLANTA, TY_SINIESTRO, 273 },  // 274 planta/siniestro
  { "SHIFTRY", 0, 0, R_EVO, 0x3C49, 90, 100, 60, 80, 2, TY_PLANTA, TY_SINIESTRO, 273 },  // 275 planta/siniestro
  { "TAILLOW", 277, 22, R_COMUN, 0x8C4D, 40, 55, 30, 85, 0, TY_NORMAL, TY_VOLADOR, 276 },  // 276 normal/volador
  { "SWELLOW", 0, 0, R_EVO, 0x8C4D, 60, 85, 60, 125, 0, TY_NORMAL, TY_VOLADOR, 276 },  // 277 normal/volador
  { "WINGULL", 279, 25, R_COMUN, 0x4C98, 40, 30, 30, 85, 1, TY_AGUA, TY_VOLADOR, 278 },  // 278 agua/volador
  { "PELIPPER", 0, 0, R_EVO, 0x4C98, 60, 50, 100, 65, 1, TY_AGUA, TY_VOLADOR, 278 },  // 279 agua/volador
  { "RALTS", 281, 20, R_COMUN, 0xD28F, 28, 25, 25, 40, 8, TY_PSIQUICO, TY_HADA, 280 },  // 280 psiquico/hada
  { "KIRLIA", 282, 30, R_EVO, 0xD28F, 38, 35, 35, 50, 8, TY_PSIQUICO, TY_HADA, 280 },  // 281 psiquico/hada
  { "GARDEVOIR", 0, 0, R_EVO, 0xD28F, 68, 65, 65, 80, 8, TY_PSIQUICO, TY_HADA, 280 },  // 282 psiquico/hada
  { "SURSKIT", 284, 22, R_COMUN, 0x7CC4, 40, 30, 32, 65, 2, TY_BICHO, TY_AGUA, 283 },  // 283 bicho/agua
  { "MASQUERAIN", 0, 0, R_EVO, 0x7CC4, 70, 60, 62, 80, 2, TY_BICHO, TY_VOLADOR, 283 },  // 284 bicho/volador
  { "SHROOMISH", 286, 23, R_COMUN, 0x3C49, 60, 40, 60, 35, 2, TY_PLANTA, TY_NONE, 285 },  // 285 planta
  { "BRELOOM", 0, 0, R_EVO, 0x3C49, 60, 130, 80, 70, 2, TY_PLANTA, TY_LUCHA, 285 },  // 286 planta/lucha
  { "SLAKOTH", 288, 18, R_COMUN, 0x8C4D, 60, 60, 60, 30, 0, TY_NORMAL, TY_NONE, 287 },  // 287 normal
  { "VIGOROTH", 289, 36, R_EVO, 0x8C4D, 80, 80, 80, 90, 0, TY_NORMAL, TY_NONE, 287 },  // 288 normal
  { "SLAKING", 0, 0, R_EVO, 0x8C4D, 150, 160, 100, 100, 0, TY_NORMAL, TY_NONE, 287 },  // 289 normal
  { "NINCADA", 291, 20, R_COMUN, 0x7CC4, 31, 45, 90, 40, 2, TY_BICHO, TY_TIERRA, 290 },  // 290 bicho/tierra
  { "NINJASK", 0, 0, R_EVO, 0x7CC4, 61, 90, 45, 160, 2, TY_BICHO, TY_VOLADOR, 290 },  // 291 bicho/volador
  { "SHEDINJA", 0, 0, R_EVO, 0x7CC4, 1, 90, 45, 40, 2, TY_BICHO, TY_FANTASMA, 290 },  // 292 bicho/fantasma
  { "WHISMUR", 294, 20, R_COMUN, 0x8C4D, 64, 51, 23, 28, 0, TY_NORMAL, TY_NONE, 293 },  // 293 normal
  { "LOUDRED", 295, 40, R_EVO, 0x8C4D, 84, 71, 43, 48, 0, TY_NORMAL, TY_NONE, 293 },  // 294 normal
  { "EXPLOUD", 0, 0, R_EVO, 0x8C4D, 104, 91, 63, 68, 0, TY_NORMAL, TY_NONE, 293 },  // 295 normal
  { "MAKUHITA", 297, 24, R_COMUN, 0xA2A5, 72, 60, 30, 25, 0, TY_LUCHA, TY_NONE, 296 },  // 296 lucha
  { "HARIYAMA", 0, 0, R_EVO, 0xA2A5, 144, 120, 60, 50, 0, TY_LUCHA, TY_NONE, 296 },  // 297 lucha
  { "AZURILL", 183, 10, R_COMUN, 0x8C4D, 50, 20, 40, 20, 0, TY_NORMAL, TY_HADA, 298 },  // 298 normal/hada
  { "NOSEPASS", 0, 0, R_COMUN, 0x9407, 30, 45, 135, 30, 4, TY_ROCA, TY_NONE, 299 },  // 299 roca
  { "SKITTY", 301, 30, R_COMUN, 0x8C4D, 50, 45, 45, 50, 0, TY_NORMAL, TY_NONE, 300 },  // 300 normal
  { "DELCATTY", 0, 0, R_EVO, 0x8C4D, 70, 65, 65, 90, 0, TY_NORMAL, TY_NONE, 300 },  // 301 normal
  { "SABLEYE", 0, 0, R_RARO, 0x5A47, 50, 75, 75, 50, 2, TY_SINIESTRO, TY_FANTASMA, 302 },  // 302 siniestro/fantasma
  { "MAWILE", 0, 0, R_RARO, 0x6BF1, 50, 85, 85, 50, 4, TY_ACERO, TY_HADA, 303 },  // 303 acero/hada
  { "ARON", 305, 32, R_COMUN, 0x6BF1, 50, 70, 100, 30, 4, TY_ACERO, TY_ROCA, 304 },  // 304 acero/roca
  { "LAIRON", 306, 42, R_EVO, 0x6BF1, 60, 90, 140, 40, 4, TY_ACERO, TY_ROCA, 304 },  // 305 acero/roca
  { "AGGRON", 0, 0, R_EVO, 0x6BF1, 70, 110, 180, 50, 4, TY_ACERO, TY_ROCA, 304 },  // 306 acero/roca
  { "MEDITITE", 308, 37, R_COMUN, 0xA2A5, 30, 40, 55, 60, 0, TY_LUCHA, TY_PSIQUICO, 307 },  // 307 lucha/psiquico
  { "MEDICHAM", 0, 0, R_EVO, 0xA2A5, 60, 60, 75, 80, 0, TY_LUCHA, TY_PSIQUICO, 307 },  // 308 lucha/psiquico
  { "ELECTRIKE", 310, 26, R_COMUN, 0xBCA1, 40, 45, 40, 65, 6, TY_ELECTRICO, TY_NONE, 309 },  // 309 electrico
  { "MANECTRIC", 0, 0, R_EVO, 0xBCA1, 70, 75, 60, 105, 6, TY_ELECTRICO, TY_NONE, 309 },  // 310 electrico
  { "PLUSLE", 0, 0, R_COMUN, 0xBCA1, 60, 50, 40, 95, 6, TY_ELECTRICO, TY_NONE, 311 },  // 311 electrico
  { "MINUN", 0, 0, R_COMUN, 0xBCA1, 60, 40, 50, 95, 6, TY_ELECTRICO, TY_NONE, 312 },  // 312 electrico
  { "VOLBEAT", 0, 0, R_COMUN, 0x7CC4, 65, 73, 75, 85, 2, TY_BICHO, TY_NONE, 313 },  // 313 bicho
  { "ILLUMISE", 0, 0, R_COMUN, 0x7CC4, 65, 47, 75, 85, 2, TY_BICHO, TY_NONE, 314 },  // 314 bicho
  { "ROSELIA", 0, 0, R_COMUN, 0x3C49, 50, 60, 45, 65, 2, TY_PLANTA, TY_VENENO, 315 },  // 315 planta/veneno
  { "GULPIN", 317, 26, R_COMUN, 0x8A73, 70, 43, 53, 40, 7, TY_VENENO, TY_NONE, 316 },  // 316 veneno
  { "SWALOT", 0, 0, R_EVO, 0x8A73, 100, 73, 83, 55, 7, TY_VENENO, TY_NONE, 316 },  // 317 veneno
  { "CARVANHA", 319, 30, R_COMUN, 0x4C98, 45, 90, 20, 65, 1, TY_AGUA, TY_SINIESTRO, 318 },  // 318 agua/siniestro
  { "SHARPEDO", 0, 0, R_EVO, 0x4C98, 70, 120, 40, 95, 1, TY_AGUA, TY_SINIESTRO, 318 },  // 319 agua/siniestro
  { "WAILMER", 321, 40, R_COMUN, 0x4C98, 130, 70, 35, 60, 1, TY_AGUA, TY_NONE, 320 },  // 320 agua
  { "WAILORD", 0, 0, R_EVO, 0x4C98, 170, 90, 45, 60, 1, TY_AGUA, TY_NONE, 320 },  // 321 agua
  { "NUMEL", 323, 33, R_COMUN, 0xEA87, 60, 60, 40, 35, 3, TY_FUEGO, TY_TIERRA, 322 },  // 322 fuego/tierra
  { "CAMERUPT", 0, 0, R_EVO, 0xEA87, 70, 100, 70, 40, 3, TY_FUEGO, TY_TIERRA, 322 },  // 323 fuego/tierra
  { "TORKOAL", 0, 0, R_COMUN, 0xEA87, 70, 85, 140, 20, 3, TY_FUEGO, TY_NONE, 324 },  // 324 fuego
  { "SPOINK", 326, 32, R_COMUN, 0xD28F, 60, 25, 35, 60, 8, TY_PSIQUICO, TY_NONE, 325 },  // 325 psiquico
  { "GRUMPIG", 0, 0, R_EVO, 0xD28F, 80, 45, 65, 80, 8, TY_PSIQUICO, TY_NONE, 325 },  // 326 psiquico
  { "SPINDA", 0, 0, R_COMUN, 0x8C4D, 60, 60, 60, 60, 0, TY_NORMAL, TY_NONE, 327 },  // 327 normal
  { "TRAPINCH", 329, 35, R_COMUN, 0xB447, 45, 100, 45, 10, 4, TY_TIERRA, TY_NONE, 328 },  // 328 tierra
  { "VIBRAVA", 330, 45, R_EVO, 0xB447, 50, 70, 50, 70, 4, TY_TIERRA, TY_DRAGON, 328 },  // 329 tierra/dragon
  { "FLYGON", 0, 0, R_EVO, 0xB447, 80, 100, 80, 100, 4, TY_TIERRA, TY_DRAGON, 328 },  // 330 tierra/dragon
  { "CACNEA", 332, 32, R_COMUN, 0x3C49, 50, 85, 40, 35, 2, TY_PLANTA, TY_NONE, 331 },  // 331 planta
  { "CACTURNE", 0, 0, R_EVO, 0x3C49, 70, 115, 60, 55, 2, TY_PLANTA, TY_SINIESTRO, 331 },  // 332 planta/siniestro
  { "SWABLU", 334, 35, R_COMUN, 0x8C4D, 45, 40, 60, 50, 0, TY_NORMAL, TY_VOLADOR, 333 },  // 333 normal/volador
  { "ALTARIA", 0, 0, R_EVO, 0x5A98, 75, 70, 90, 80, 1, TY_DRAGON, TY_VOLADOR, 333 },  // 334 dragon/volador
  { "ZANGOOSE", 0, 0, R_COMUN, 0x8C4D, 73, 115, 60, 90, 0, TY_NORMAL, TY_NONE, 335 },  // 335 normal
  { "SEVIPER", 0, 0, R_COMUN, 0x8A73, 73, 100, 60, 65, 7, TY_VENENO, TY_NONE, 336 },  // 336 veneno
  { "LUNATONE", 0, 0, R_RARO, 0x9407, 90, 55, 65, 70, 4, TY_ROCA, TY_PSIQUICO, 337 },  // 337 roca/psiquico
  { "SOLROCK", 0, 0, R_RARO, 0x9407, 90, 95, 85, 70, 4, TY_ROCA, TY_PSIQUICO, 338 },  // 338 roca/psiquico
  { "BARBOACH", 340, 30, R_COMUN, 0x4C98, 50, 48, 43, 60, 1, TY_AGUA, TY_TIERRA, 339 },  // 339 agua/tierra
  { "WHISCASH", 0, 0, R_EVO, 0x4C98, 110, 78, 73, 60, 1, TY_AGUA, TY_TIERRA, 339 },  // 340 agua/tierra
  { "CORPHISH", 342, 30, R_COMUN, 0x4C98, 43, 80, 65, 35, 1, TY_AGUA, TY_NONE, 341 },  // 341 agua
  { "CRAWDAUNT", 0, 0, R_EVO, 0x4C98, 63, 120, 85, 55, 1, TY_AGUA, TY_SINIESTRO, 341 },  // 342 agua/siniestro
  { "BALTOY", 344, 36, R_COMUN, 0xB447, 40, 40, 55, 55, 4, TY_TIERRA, TY_PSIQUICO, 343 },  // 343 tierra/psiquico
  { "CLAYDOL", 0, 0, R_EVO, 0xB447, 60, 70, 105, 75, 4, TY_TIERRA, TY_PSIQUICO, 343 },  // 344 tierra/psiquico
  { "LILEEP", 346, 40, R_ENCUENTRO, 0x9407, 66, 41, 77, 23, 4, TY_ROCA, TY_PLANTA, 345 },  // 345 roca/planta
  { "CRADILY", 0, 0, R_EVO, 0x9407, 86, 81, 97, 43, 4, TY_ROCA, TY_PLANTA, 345 },  // 346 roca/planta
  { "ANORITH", 348, 40, R_ENCUENTRO, 0x9407, 45, 95, 50, 75, 4, TY_ROCA, TY_BICHO, 347 },  // 347 roca/bicho
  { "ARMALDO", 0, 0, R_EVO, 0x9407, 75, 125, 100, 45, 4, TY_ROCA, TY_BICHO, 347 },  // 348 roca/bicho
  { "FEEBAS", 350, 40, R_COMUN, 0x4C98, 20, 15, 20, 80, 1, TY_AGUA, TY_NONE, 349 },  // 349 agua
  { "MILOTIC", 0, 0, R_EVO, 0x4C98, 95, 60, 79, 81, 1, TY_AGUA, TY_NONE, 349 },  // 350 agua
  { "CASTFORM", 0, 0, R_RARO, 0x8C4D, 70, 70, 70, 70, 0, TY_NORMAL, TY_NONE, 351 },  // 351 normal
  { "KECLEON", 0, 0, R_COMUN, 0x8C4D, 60, 90, 70, 40, 0, TY_NORMAL, TY_NONE, 352 },  // 352 normal
  { "SHUPPET", 354, 37, R_COMUN, 0x6AD3, 44, 75, 35, 45, 8, TY_FANTASMA, TY_NONE, 353 },  // 353 fantasma
  { "BANETTE", 0, 0, R_EVO, 0x6AD3, 64, 115, 65, 65, 8, TY_FANTASMA, TY_NONE, 353 },  // 354 fantasma
  { "DUSKULL", 356, 37, R_COMUN, 0x6AD3, 20, 40, 90, 25, 8, TY_FANTASMA, TY_NONE, 355 },  // 355 fantasma
  { "DUSCLOPS", 0, 0, R_EVO, 0x6AD3, 40, 70, 130, 25, 8, TY_FANTASMA, TY_NONE, 355 },  // 356 fantasma
  { "TROPIUS", 0, 0, R_COMUN, 0x3C49, 99, 68, 83, 51, 2, TY_PLANTA, TY_VOLADOR, 357 },  // 357 planta/volador
  { "CHIMECHO", 0, 0, R_COMUN, 0xD28F, 75, 50, 80, 65, 8, TY_PSIQUICO, TY_NONE, 358 },  // 358 psiquico
  { "ABSOL", 0, 0, R_RARO, 0x5A47, 65, 130, 60, 75, 2, TY_SINIESTRO, TY_NONE, 359 },  // 359 siniestro
  { "WYNAUT", 202, 15, R_COMUN, 0xD28F, 95, 23, 48, 23, 8, TY_PSIQUICO, TY_NONE, 360 },  // 360 psiquico
  { "SNORUNT", 362, 42, R_COMUN, 0x4DB8, 50, 50, 50, 50, 5, TY_HIELO, TY_NONE, 361 },  // 361 hielo
  { "GLALIE", 0, 0, R_EVO, 0x4DB8, 80, 80, 80, 80, 5, TY_HIELO, TY_NONE, 361 },  // 362 hielo
  { "SPHEAL", 364, 32, R_COMUN, 0x4DB8, 70, 40, 50, 25, 5, TY_HIELO, TY_AGUA, 363 },  // 363 hielo/agua
  { "SEALEO", 365, 44, R_EVO, 0x4DB8, 90, 60, 70, 45, 5, TY_HIELO, TY_AGUA, 363 },  // 364 hielo/agua
  { "WALREIN", 0, 0, R_EVO, 0x4DB8, 110, 80, 90, 65, 5, TY_HIELO, TY_AGUA, 363 },  // 365 hielo/agua
  { "CLAMPERL", 367, 40, R_COMUN, 0x4C98, 35, 64, 85, 32, 1, TY_AGUA, TY_NONE, 366 },  // 366 agua
  { "HUNTAIL", 0, 0, R_EVO, 0x4C98, 55, 104, 105, 52, 1, TY_AGUA, TY_NONE, 366 },  // 367 agua
  { "GOREBYSS", 0, 0, R_EVO, 0x4C98, 55, 84, 105, 52, 1, TY_AGUA, TY_NONE, 366 },  // 368 agua
  { "RELICANTH", 0, 0, R_RARO, 0x4C98, 100, 90, 130, 55, 1, TY_AGUA, TY_ROCA, 369 },  // 369 agua/roca
  { "LUVDISC", 0, 0, R_COMUN, 0x4C98, 43, 30, 55, 97, 1, TY_AGUA, TY_NONE, 370 },  // 370 agua
  { "BAGON", 372, 30, R_ENCUENTRO, 0x5A98, 45, 75, 60, 50, 1, TY_DRAGON, TY_NONE, 371 },  // 371 dragon
  { "SHELGON", 373, 50, R_EVO, 0x5A98, 65, 95, 100, 50, 1, TY_DRAGON, TY_NONE, 371 },  // 372 dragon
  { "SALAMENCE", 0, 0, R_EVO, 0x5A98, 95, 135, 80, 100, 1, TY_DRAGON, TY_VOLADOR, 371 },  // 373 dragon/volador
  { "BELDUM", 375, 20, R_ENCUENTRO, 0x6BF1, 40, 55, 80, 30, 4, TY_ACERO, TY_PSIQUICO, 374 },  // 374 acero/psiquico
  { "METANG", 376, 45, R_EVO, 0x6BF1, 60, 75, 100, 50, 4, TY_ACERO, TY_PSIQUICO, 374 },  // 375 acero/psiquico
  { "METAGROSS", 0, 0, R_EVO, 0x6BF1, 80, 135, 130, 70, 4, TY_ACERO, TY_PSIQUICO, 374 },  // 376 acero/psiquico
  { "REGIROCK", 0, 0, R_ENCUENTRO, 0x9407, 80, 100, 200, 50, 4, TY_ROCA, TY_NONE, 377 },  // 377 roca
  { "REGICE", 0, 0, R_ENCUENTRO, 0x4DB8, 80, 50, 100, 50, 5, TY_HIELO, TY_NONE, 378 },  // 378 hielo
  { "REGISTEEL", 0, 0, R_ENCUENTRO, 0x6BF1, 80, 75, 150, 50, 4, TY_ACERO, TY_NONE, 379 },  // 379 acero
  { "LATIAS", 0, 0, R_ENCUENTRO, 0x5A98, 80, 80, 90, 110, 1, TY_DRAGON, TY_PSIQUICO, 380 },  // 380 dragon/psiquico
  { "LATIOS", 0, 0, R_ENCUENTRO, 0x5A98, 80, 90, 80, 110, 1, TY_DRAGON, TY_PSIQUICO, 381 },  // 381 dragon/psiquico
  { "KYOGRE", 0, 0, R_ENCUENTRO, 0x4C98, 100, 100, 90, 90, 1, TY_AGUA, TY_NONE, 382 },  // 382 agua
  { "GROUDON", 0, 0, R_ENCUENTRO, 0xB447, 100, 150, 140, 90, 4, TY_TIERRA, TY_NONE, 383 },  // 383 tierra
  { "RAYQUAZA", 0, 0, R_ENCUENTRO, 0x5A98, 105, 150, 90, 95, 1, TY_DRAGON, TY_VOLADOR, 384 },  // 384 dragon/volador
  { "JIRACHI", 0, 0, R_ENCUENTRO, 0x6BF1, 100, 100, 100, 100, 4, TY_ACERO, TY_PSIQUICO, 385 },  // 385 acero/psiquico
  { "DEOXYS", 0, 0, R_ENCUENTRO, 0xD28F, 50, 150, 50, 150, 8, TY_PSIQUICO, TY_NONE, 386 },  // 386 psiquico
};

// Tabla de eficacias actual (gen 6+, con el hada; v4.0), atacante en filas y defensor en
// columnas, en el orden TY_*: NOR FUE AGU ELE PLA HIE LUC VEN TIE VOL PSI BIC ROC FAN DRA SIN ACE HAD.
// '+' x2, '-' x0,5, '0' no le afecta, '.' normal. La usa battle.h (typeHalves).
static const char *const TYPE_CHART[TY_COUNT] = {
  "............-0..-.",  // normal
  ".--.++.....+-.-.+.",  // fuego
  ".+-.-...+...+.-...",  // agua
  "..+--...0+....-...",  // electrico
  ".-+.-..-+-.-+.-.-.",  // planta
  ".--.+-..++....+.-.",  // hielo
  "+....+.-.---+0.++-",  // lucha
  "....+..--...--..0+",  // veneno
  ".+.+-..+.0.-+...+.",  // tierra
  "...-+.+....+-...-.",  // volador
  "......++..-....0-.",  // psiquico
  ".-..+.--.-+..-.+--",  // bicho
  ".+...+-.-+.+....-.",  // roca
  "0.........+..+.-..",  // fantasma
  "..............+.-0",  // dragon
  "......-...+..+.-.-",  // siniestro
  ".---.+......+...-+",  // acero
  ".-....+-......++-.",  // hada
};

// Nombres oficiales por idioma. FR y DE son los unicos latinos que difieren
// del ingles en gen 1 (ES/IT/PT usan el de DEX_TBL); JA y KO van en UTF-8,
// que se pinta con la fuente U8g2. nullptr = sin nombre propio.
static const char *const DEX_NAME_FR[DEX_COUNT + 1] = {
  nullptr, "BULBIZARRE", "HERBIZARRE", "FLORIZARRE",
  "SALAMECHE", "REPTINCEL", "DRACAUFEU", "CARAPUCE",
  "CARABAFFE", "TORTANK", "CHENIPAN", "CHRYSACIER",
  "PAPILUSION", "ASPICOT", "COCONFORT", "DARDARGNAN",
  "ROUCOOL", "ROUCOUPS", "ROUCARNAGE", nullptr,
  "RATTATAC", "PIAFABEC", "RAPASDEPIC", "ABO",
  nullptr, nullptr, nullptr, "SABELETTE",
  "SABLAIREAU", nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, "MELOFEE",
  "MELODELFE", "GOUPIX", "FEUNARD", "RONDOUDOU",
  "GRODOUDOU", "NOSFERAPTI", "NOSFERALTO", "MYSTHERBE",
  "ORTIDE", "RAFFLESIA", nullptr, nullptr,
  "MIMITOSS", "AEROMITE", "TAUPIQUEUR", "TRIOPIKEUR",
  "MIAOUSS", nullptr, "PSYKOKWAK", "AKWAKWAK",
  "FEROSINGE", "COLOSSINGE", "CANINOS", "ARCANIN",
  "PTITARD", "TETARTE", "TARTARD", nullptr,
  nullptr, nullptr, "MACHOC", "MACHOPEUR",
  "MACKOGNEUR", "CHETIFLOR", "BOUSTIFLOR", "EMPIFLOR",
  nullptr, nullptr, "RACAILLOU", "GRAVALANCH",
  "GROLEM", nullptr, "GALOPA", "RAMOLOSS",
  "FLAGADOSS", "MAGNETI", nullptr, "CANARTICHO",
  nullptr, nullptr, "OTARIA", "LAMANTINE",
  "TADMORV", "GROTADMORV", "KOKIYAS", "CRUSTABRI",
  "FANTOMINUS", "SPECTRUM", "ECTOPLASMA", nullptr,
  "SOPORIFIK", "HYPNOMADE", nullptr, "KRABBOSS",
  "VOLTORBE", nullptr, "NOEUNOEUF", "NOADKOKO",
  "OSSELAIT", "OSSATUEUR", "KICKLEE", "TYGNON",
  "EXCELANGUE", "SMOGO", "SMOGOGO", "RHINOCORNE",
  "RHINOFEROS", "LEVEINARD", "SAQUEDENEU", "KANGOUREX",
  "HYPOTREMPE", "HYPOCEAN", "POISSIRENE", "POISSOROY",
  "STARI", "STAROSS", "M. MIME", "INSECATEUR",
  "LIPPOUTOU", "ELEKTEK", nullptr, "SCARABRUTE",
  nullptr, "MAGICARPE", "LEVIATOR", "LOKHLASS",
  "METAMORPH", "EVOLI", "AQUALI", "VOLTALI",
  "PYROLI", nullptr, "AMONITA", "AMONISTAR",
  nullptr, nullptr, "PTERA", "RONFLEX",
  "ARTIKODIN", "ELECTHOR", "SULFURA", "MINIDRACO",
  "DRACO", "DRACOLOSSE", nullptr, nullptr,
  "GERMIGNON", "MACRONIUM", nullptr, "HERICENDRE",
  "FEURISSON", nullptr, "KAIMINUS", "CROCRODIL",
  "ALIGATUEUR", "FOUINETTE", "FOUINAR", nullptr,
  "NOARFANG", "COXY", "COXYCLAQUE", "MIMIGAL",
  "MIGALOS", "NOSTENFER", "LOUPIO", nullptr,
  nullptr, "MELO", "TOUDOUDOU", nullptr,
  nullptr, nullptr, nullptr, "WATTOUAT",
  "LAINERGIE", "PHARAMP", "JOLIFLOR", nullptr,
  nullptr, "SIMULARBRE", "TARPAUD", "GRANIVOL",
  "FLORAVOL", "COTOVOL", "CAPUMAIN", "TOURNEGRIN",
  "HELIATRONC", nullptr, "AXOLOTO", "MARAISTE",
  "MENTALI", "NOCTALI", "CORNEBRE", "ROIGADA",
  "FEUFOREVE", "ZARBI", "QULBUTOKE", nullptr,
  "POMDEPIK", "FORETRESS", "INSOLOURDO", "SCORPLANE",
  nullptr, nullptr, nullptr, nullptr,
  "CIZAYOX", "CARATROC", "SCARHINO", "FARFURET",
  nullptr, nullptr, "LIMAGMA", "VOLCAROPOD",
  "MARCACRIN", "COCHIGNON", "CORAYON", nullptr,
  nullptr, "CADOIZO", "DEMANTA", "AIRMURE",
  "MALOSSE", "DEMOLOSSE", "HYPOROI", nullptr,
  nullptr, nullptr, "CERFROUSSE", "QUEULORIOR",
  "DEBUGANT", "KAPOERA", "LIPPOUTI", nullptr,
  nullptr, "ECREMEUH", "LEUPHORIE", nullptr,
  nullptr, nullptr, "EMBRYLEX", "YMPHECT",
  "TYRANOCIF", nullptr, nullptr, nullptr,
  "ARCKO", "MASSKO", "JUNGKO", "POUSSIFEU",
  "GALIFEU", "BRASEGALI", "GOBOU", "FLOBIO",
  "LAGGRON", "MEDHYENA", "GRAHYENA", "ZIGZATON",
  "LINEON", "CHENIPOTTE", "ARMULYS", "CHARMILLON",
  "BLINDALYS", "PAPINOX", "NENUPIOT", nullptr,
  nullptr, "GRAINIPIOT", "PIFEUIL", "TENGALICE",
  "NIRONDELLE", "HELEDELLE", "GOELISE", "BEKIPAN",
  "TARSAL", nullptr, nullptr, "ARAKDO",
  "MASKADRA", "BALIGNON", "CHAPIGNON", "PARECOOL",
  nullptr, "MONAFLEMIT", "NINGALE", nullptr,
  "MUNJA", "CHUCHMUR", "RAMBOUM", "BROUHABAM",
  nullptr, nullptr, nullptr, "TARINOR",
  nullptr, nullptr, "TENEFIX", "MYSDIBULE",
  "GALEKID", "GALEGON", "GALEKING", "MEDITIKKA",
  "CHARMINA", "DYNAVOLT", "ELECSPRINT", "POSIPI",
  "NEGAPI", "MUCIOLE", "LUMIVOLE", nullptr,
  "GLOUPTI", "AVALTOUT", nullptr, nullptr,
  nullptr, nullptr, "CHAMALLOT", nullptr,
  "CHARTOR", nullptr, "GRORET", nullptr,
  "KRAKNOIX", "VIBRANINF", "LIBEGON", nullptr,
  nullptr, "TYLTON", nullptr, "MANGRIFF",
  nullptr, "SELEROC", "SOLAROC", "BARLOCHE",
  "BARBICHA", "ECRAPINCE", "COLHOMARD", "BALBUTO",
  "KAORINE", "LILIA", "VACILYS", nullptr,
  nullptr, "BARPAU", "MILOBELLUS", "MORPHEO",
  nullptr, "POLICHOMBR", "BRANETTE", "SKELENOX",
  "TERACLOPE", nullptr, "EOKO", nullptr,
  "OKEOKE", "STALGAMIN", "ONIGLALI", "OBALIE",
  "PHOGLEUR", "KAIMORSE", "COQUIPERL", "SERPANG",
  "ROSABYSS", nullptr, "LOVDISC", "DRABY",
  "DRACKHAUS", "DRATTAK", "TERHAL", nullptr,
  "METALOSSE", nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr,
};

static const char *const DEX_NAME_DE[DEX_COUNT + 1] = {
  nullptr, "BISASAM", "BISAKNOSP", "BISAFLOR",
  "GLUMANDA", "GLUTEXO", "GLURAK", "SCHIGGY",
  "SCHILLOK", "TURTOK", "RAUPY", "SAFCON",
  "SMETTBO", "HORNLIU", "KOKUNA", "BIBOR",
  "TAUBSI", "TAUBOGA", "TAUBOSS", "RATTFRATZ",
  "RATTIKARL", "HABITAK", "IBITAK", "RETTAN",
  nullptr, nullptr, nullptr, "SANDAN",
  "SANDAMER", nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, "PIEPI",
  "PIXI", nullptr, "VULNONA", "PUMMELUFF",
  "KNUDDELUFF", nullptr, nullptr, "MYRAPLA",
  "DUFLOR", "GIFLOR", nullptr, "PARASEK",
  "BLUZUK", "OMOT", "DIGDA", "DIGDRI",
  "MAUZI", "SNOBILIKAT", "ENTON", "ENTORON",
  "MENKI", "RASAFF", "FUKANO", "ARKANI",
  "QUAPSEL", "QUAPUTZI", "QUAPPO", nullptr,
  nullptr, "SIMSALA", "MACHOLLO", "MASCHOCK",
  "MACHOMEI", "KNOFENSA", "ULTRIGARIA", "SARZENIA",
  "TENTACHA", "TENTOXA", "KLEINSTEIN", "GEOROK",
  "GEOWAZ", "PONITA", "GALLOPA", "FLEGMON",
  "LAHMUS", "MAGNETILO", nullptr, "PORENTA",
  "DODU", "DODRI", "JUROB", "JUGONG",
  "SLEIMA", "SLEIMOK", "MUSCHAS", "AUSTOS",
  "NEBULAK", "ALPOLLO", nullptr, nullptr,
  "TRAUMATO", nullptr, nullptr, nullptr,
  "VOLTOBAL", "LEKTROBAL", "OWEI", "KOKOWEI",
  "TRAGOSSO", "KNOGGA", "KICKLEE", "NOCKCHAN",
  "SCHLURP", "SMOGON", "SMOGMOG", "RIHORN",
  "RIZEROS", "CHANEIRA", nullptr, "KANGAMA",
  "SEEPER", "SEEMON", "GOLDINI", "GOLKING",
  "STERNDU", nullptr, "PANTIMOS", "SICHLOR",
  "ROSSANA", "ELEKTEK", nullptr, nullptr,
  nullptr, "KARPADOR", "GARADOS", nullptr,
  nullptr, "EVOLI", "AQUANA", "BLITZA",
  "FLAMARA", nullptr, "AMONITAS", "AMOROSO",
  nullptr, nullptr, nullptr, "RELAXO",
  "ARKTOS", nullptr, "LAVADOS", nullptr,
  "DRAGONIR", "DRAGORAN", "MEWTU", nullptr,
  "ENDIVIE", "LORBLATT", "MEGANIE", "FEURIGEL",
  "IGELAVAR", "TORNUPTO", "KARNIMANI", "TYRACROC",
  "IMPERGATOR", "WIESOR", "WIESENIOR", nullptr,
  "NOCTUH", nullptr, nullptr, "WEBARAK",
  nullptr, "IKSBAT", "LAMPI", nullptr,
  nullptr, "PII", "FLUFFELUFF", nullptr,
  nullptr, nullptr, nullptr, "VOLTILAMM",
  "WAATY", nullptr, "BLUBELLA", nullptr,
  nullptr, "MOGELBAUM", "QUAXO", "HOPPSPROSS",
  "HUBELUPF", "PAPUNGHA", "GRIFFEL", "SONNKERN",
  "SONNFLORA", nullptr, "FELINO", "MORLORD",
  "PSIANA", "NACHTARA", "KRAMURX", "LASCHOKING",
  "TRAUNFUGIL", "ICOGNITO", "WOINGENAU", nullptr,
  "TANNZA", "FORSTELLKA", "DUMMISEL", "SKORGLA",
  "STAHLOS", nullptr, nullptr, "BALDORFISH",
  "SCHEROX", "POTTROTT", "SKARABORN", "SNIEBEL",
  nullptr, nullptr, "SCHNECKMAG", nullptr,
  "QUIEKEL", "KEIFEL", "CORASONN", nullptr,
  nullptr, "BOTOGEL", "MANTAX", "PANZAERON",
  "HUNDUSTER", "HUNDEMON", "SEEDRAKING", nullptr,
  nullptr, nullptr, "DAMHIRPLEX", "FARBEAGLE",
  "RABAUZ", "KAPOERA", "KUSSILLA", nullptr,
  nullptr, nullptr, "HEITEIRA", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  "DESPOTAR", nullptr, nullptr, nullptr,
  "GECKARBOR", "REPTAIN", "GEWALDRO", "FLEMMLI",
  "JUNGGLUT", "LOHGOCK", "HYDROPI", "MOORABBEL",
  "SUMPEX", "FIFFYEN", "MAGNAYEN", "ZIGZACHS",
  "GERADAKS", "WAUMPEL", "SCHALOKO", "PAPINELLA",
  "PANEKON", "PUDOX", "LOTURZEL", "LOMBRERO",
  "KAPPALORES", "SAMURZEL", "BLANAS", "TENGULIST",
  "SCHWALBINI", "SCHWALBOSS", nullptr, nullptr,
  "TRASLA", nullptr, "GUARDEVOIR", "GEHWEIHER",
  "MASKEREGEN", "KNILZ", "KAPILZ", "BUMMELZ",
  "MUNTIER", "LETARKING", nullptr, nullptr,
  "NINJATOM", "FLURMEL", "KRAKEELO", "KRAWUMMS",
  nullptr, nullptr, nullptr, "NASGNET",
  "ENECO", "ENEKORO", "ZOBIRIS", "FLUNKIFER",
  "STOLLUNIOR", "STOLLRAK", "STOLLOSS", "MEDITIE",
  "MEDITALIS", "FRIZELBLIZ", "VOLTENSO", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  "SCHLUPPUCK", "SCHLUKWECH", "KANIVANHA", "TOHAIDO",
  nullptr, nullptr, "CAMAUB", nullptr,
  "QURTEL", nullptr, "GROINK", "PANDIR",
  "KNACKLION", nullptr, "LIBELLDRA", "TUSKA",
  "NOKTUSKA", "WABLU", nullptr, "SENGO",
  "VIPITIS", "LUNASTEIN", "SONNFEL", "SCHMERBE",
  "WELSAR", "KREBSCORPS", "KREBUTACK", "PUPPANCE",
  "LEPUMENTAS", "LILIEP", "WIELIE", nullptr,
  nullptr, "BARSCHWA", nullptr, "FORMEO",
  nullptr, nullptr, nullptr, "ZWIRRLICHT",
  "ZWIRRKLOP", nullptr, "PALIMPALIM", nullptr,
  "ISSO", "SCHNEPPKE", "FIRNONTOR", "SEEMOPS",
  "SEEJONG", "WALRAISA", "PERLU", "AALABYSS",
  "SAGANABYSS", nullptr, "LIEBISKUS", "KINDWURM",
  "DRASCHEL", "BRUTALANDA", "TANHEL", nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr,
};

static const char *const DEX_NAME_JA[DEX_COUNT + 1] = {
  nullptr, "フシギダネ", "フシギソウ", "フシギバナ",
  "ヒトカゲ", "リザード", "リザードン", "ゼニガメ",
  "カメール", "カメックス", "キャタピー", "トランセル",
  "バタフリー", "ビードル", "コクーン", "スピアー",
  "ポッポ", "ピジョン", "ピジョット", "コラッタ",
  "ラッタ", "オニスズメ", "オニドリル", "アーボ",
  "アーボック", "ピカチュウ", "ライチュウ", "サンド",
  "サンドパン", "ニドランF", "ニドリーナ", "ニドクイン",
  "ニドランM", "ニドリーノ", "ニドキング", "ピッピ",
  "ピクシー", "ロコン", "キュウコン", "プリン",
  "プクリン", "ズバット", "ゴルバット", "ナゾノクサ",
  "クサイハナ", "ラフレシア", "パラス", "パラセクト",
  "コンパン", "モルフォン", "ディグダ", "ダグトリオ",
  "ニャース", "ペルシアン", "コダック", "ゴルダック",
  "マンキー", "オコリザル", "ガーディ", "ウインディ",
  "ニョロモ", "ニョロゾ", "ニョロボン", "ケーシィ",
  "ユンゲラー", "フーディン", "ワンリキー", "ゴーリキー",
  "カイリキー", "マダツボミ", "ウツドン", "ウツボット",
  "メノクラゲ", "ドククラゲ", "イシツブテ", "ゴローン",
  "ゴローニャ", "ポニータ", "ギャロップ", "ヤドン",
  "ヤドラン", "コイル", "レアコイル", "カモネギ",
  "ドードー", "ドードリオ", "パウワウ", "ジュゴン",
  "ベトベター", "ベトベトン", "シェルダー", "パルシェン",
  "ゴース", "ゴースト", "ゲンガー", "イワーク",
  "スリープ", "スリーパー", "クラブ", "キングラー",
  "ビリリダマ", "マルマイン", "タマタマ", "ナッシー",
  "カラカラ", "ガラガラ", "サワムラー", "エビワラー",
  "ベロリンガ", "ドガース", "マタドガス", "サイホーン",
  "サイドン", "ラッキー", "モンジャラ", "ガルーラ",
  "タッツー", "シードラ", "トサキント", "アズマオウ",
  "ヒトデマン", "スターミー", "バリヤード", "ストライク",
  "ルージュラ", "エレブー", "ブーバー", "カイロス",
  "ケンタロス", "コイキング", "ギャラドス", "ラプラス",
  "メタモン", "イーブイ", "シャワーズ", "サンダース",
  "ブースター", "ポリゴン", "オムナイト", "オムスター",
  "カブト", "カブトプス", "プテラ", "カビゴン",
  "フリーザー", "サンダー", "ファイヤー", "ミニリュウ",
  "ハクリュー", "カイリュー", "ミュウツー", "ミュウ",
  "チコリータ", "ベイリーフ", "メガニウム", "ヒノアラシ",
  "マグマラシ", "バクフーン", "ワニノコ", "アリゲイツ",
  "オーダイル", "オタチ", "オオタチ", "ホーホー",
  "ヨルノズク", "レディバ", "レディアン", "イトマル",
  "アリアドス", "クロバット", "チョンチー", "ランターン",
  "ピチュー", "ピィ", "ププリン", "トゲピー",
  "トゲチック", "ネイティ", "ネイティオ", "メリープ",
  "モココ", "デンリュウ", "キレイハナ", "マリル",
  "マリルリ", "ウソッキー", "ニョロトノ", "ハネッコ",
  "ポポッコ", "ワタッコ", "エイパム", "ヒマナッツ",
  "キマワリ", "ヤンヤンマ", "ウパー", "ヌオー",
  "エーフィ", "ブラッキー", "ヤミカラス", "ヤドキング",
  "ムウマ", "アンノーン", "ソーナンス", "キリンリキ",
  "クヌギダマ", "フォレトス", "ノコッチ", "グライガー",
  "ハガネール", "ブルー", "グランブル", "ハリーセン",
  "ハッサム", "ツボツボ", "ヘラクロス", "ニューラ",
  "ヒメグマ", "リングマ", "マグマッグ", "マグカルゴ",
  "ウリムー", "イノムー", "サニーゴ", "テッポウオ",
  "オクタン", "デリバード", "マンタイン", "エアームド",
  "デルビル", "ヘルガー", "キングドラ", "ゴマゾウ",
  "ドンファン", "ポリゴン２", "オドシシ", "ドーブル",
  "バルキー", "カポエラー", "ムチュール", "エレキッド",
  "ブビィ", "ミルタンク", "ハピナス", "ライコウ",
  "エンテイ", "スイクン", "ヨーギラス", "サナギラス",
  "バンギラス", "ルギア", "ホウオウ", "セレビィ",
  "キモリ", "ジュプトル", "ジュカイン", "アチャモ",
  "ワカシャモ", "バシャーモ", "ミズゴロウ", "ヌマクロー",
  "ラグラージ", "ポチエナ", "グラエナ", "ジグザグマ",
  "マッスグマ", "ケムッソ", "カラサリス", "アゲハント",
  "マユルド", "ドクケイル", "ハスボー", "ハスブレロ",
  "ルンパッパ", "タネボー", "コノハナ", "ダーテング",
  "スバメ", "オオスバメ", "キャモメ", "ペリッパー",
  "ラルトス", "キルリア", "サーナイト", "アメタマ",
  "アメモース", "キノココ", "キノガッサ", "ナマケロ",
  "ヤルキモノ", "ケッキング", "ツチニン", "テッカニン",
  "ヌケニン", "ゴニョニョ", "ドゴーム", "バクオング",
  "マクノシタ", "ハリテヤマ", "ルリリ", "ノズパス",
  "エネコ", "エネコロロ", "ヤミラミ", "クチート",
  "ココドラ", "コドラ", "ボスゴドラ", "アサナン",
  "チャーレム", "ラクライ", "ライボルト", "プラスル",
  "マイナン", "バルビート", "イルミーゼ", "ロゼリア",
  "ゴクリン", "マルノーム", "キバニア", "サメハダー",
  "ホエルコ", "ホエルオー", "ドンメル", "バクーダ",
  "コータス", "バネブー", "ブーピッグ", "パッチール",
  "ナックラー", "ビブラーバ", "フライゴン", "サボネア",
  "ノクタス", "チルット", "チルタリス", "ザングース",
  "ハブネーク", "ルナトーン", "ソルロック", "ドジョッチ",
  "ナマズン", "ヘイガニ", "シザリガー", "ヤジロン",
  "ネンドール", "リリーラ", "ユレイドル", "アノプス",
  "アーマルド", "ヒンバス", "ミロカロス", "ポワルン",
  "カクレオン", "カゲボウズ", "ジュペッタ", "ヨマワル",
  "サマヨール", "トロピウス", "チリーン", "アブソル",
  "ソーナノ", "ユキワラシ", "オニゴーリ", "タマザラシ",
  "トドグラー", "トドゼルガ", "パールル", "ハンテール",
  "サクラビス", "ジーランス", "ラブカス", "タツベイ",
  "コモルー", "ボーマンダ", "ダンバル", "メタング",
  "メタグロス", "レジロック", "レジアイス", "レジスチル",
  "ラティアス", "ラティオス", "カイオーガ", "グラードン",
  "レックウザ", "ジラーチ", "デオキシス",
};

static const char *const DEX_NAME_KO[DEX_COUNT + 1] = {
  nullptr, "이상해씨", "이상해풀", "이상해꽃",
  "파이리", "리자드", "리자몽", "꼬부기",
  "어니부기", "거북왕", "캐터피", "단데기",
  "버터플", "뿔충이", "딱충이", "독침붕",
  "구구", "피죤", "피죤투", "꼬렛",
  "레트라", "깨비참", "깨비드릴조", "아보",
  "아보크", "피카츄", "라이츄", "모래두지",
  "고지", "니드런 암", "니드리나", "니드퀸",
  "니드런 수", "니드리노", "니드킹", "삐삐",
  "픽시", "식스테일", "나인테일", "푸린",
  "푸크린", "주뱃", "골뱃", "뚜벅쵸",
  "냄새꼬", "라플레시아", "파라스", "파라섹트",
  "콘팡", "도나리", "디그다", "닥트리오",
  "나옹", "페르시온", "고라파덕", "골덕",
  "망키", "성원숭", "가디", "윈디",
  "발챙이", "슈륙챙이", "강챙이", "캐이시",
  "윤겔라", "후딘", "알통몬", "근육몬",
  "괴력몬", "모다피", "우츠동", "우츠보트",
  "왕눈해", "독파리", "꼬마돌", "데구리",
  "딱구리", "포니타", "날쌩마", "야돈",
  "야도란", "코일", "레어코일", "파오리",
  "두두", "두트리오", "쥬쥬", "쥬레곤",
  "질퍽이", "질뻐기", "셀러", "파르셀",
  "고오스", "고우스트", "팬텀", "롱스톤",
  "슬리프", "슬리퍼", "크랩", "킹크랩",
  "찌리리공", "붐볼", "아라리", "나시",
  "탕구리", "텅구리", "시라소몬", "홍수몬",
  "내루미", "또가스", "또도가스", "뿔카노",
  "코뿌리", "럭키", "덩쿠리", "캥카",
  "쏘드라", "시드라", "콘치", "왕콘치",
  "별가사리", "아쿠스타", "마임맨", "스라크",
  "루주라", "에레브", "마그마", "쁘사이저",
  "켄타로스", "잉어킹", "갸라도스", "라프라스",
  "메타몽", "이브이", "샤미드", "쥬피썬더",
  "부스터", "폴리곤", "암나이트", "암스타",
  "투구", "투구푸스", "프테라", "잠만보",
  "프리져", "썬더", "파이어", "미뇽",
  "신뇽", "망나뇽", "뮤츠", "뮤",
  "치코리타", "베이리프", "메가니움", "브케인",
  "마그케인", "블레이범", "리아코", "엘리게이",
  "장크로다일", "꼬리선", "다꼬리", "부우부",
  "야부엉", "레디바", "레디안", "페이검",
  "아리아도스", "크로뱃", "초라기", "랜턴",
  "피츄", "삐", "푸푸린", "토게피",
  "토게틱", "네이티", "네이티오", "메리프",
  "보송송", "전룡", "아르코", "마릴",
  "마릴리", "꼬지모", "왕구리", "통통코",
  "두코", "솜솜코", "에이팜", "해너츠",
  "해루미", "왕자리", "우파", "누오",
  "에브이", "블래키", "니로우", "야도킹",
  "무우마", "안농", "마자용", "키링키",
  "피콘", "쏘콘", "노고치", "글라이거",
  "강철톤", "블루", "그랑블루", "침바루",
  "핫삼", "단단지", "헤라크로스", "포푸니",
  "깜지곰", "링곰", "마그마그", "마그카르고",
  "꾸꾸리", "메꾸리", "코산호", "총어",
  "대포무노", "딜리버드", "만타인", "무장조",
  "델빌", "헬가", "킹드라", "코코리",
  "코리갑", "폴리곤2", "노라키", "루브도",
  "배루키", "카포에라", "뽀뽀라", "에레키드",
  "마그비", "밀탱크", "해피너스", "라이코",
  "앤테이", "스이쿤", "애버라스", "데기라스",
  "마기라스", "루기아", "칠색조", "세레비",
  "나무지기", "나무돌이", "나무킹", "아차모",
  "영치코", "번치코", "물짱이", "늪짱이",
  "대짱이", "포챠나", "그라에나", "지그제구리",
  "직구리", "개무소", "실쿤", "뷰티플라이",
  "카스쿤", "독케일", "연꽃몬", "로토스",
  "로파파", "도토링", "잎새코", "다탱구",
  "테일로", "스왈로", "갈모매", "패리퍼",
  "랄토스", "킬리아", "가디안", "비구술",
  "비나방", "버섯꼬", "버섯모", "게을로",
  "발바로", "게을킹", "토중몬", "아이스크",
  "껍질몬", "소곤룡", "노공룡", "폭음룡",
  "마크탕", "하리뭉", "루리리", "코코파스",
  "에나비", "델케티", "깜까미", "입치트",
  "가보리", "갱도라", "보스로라", "요가랑",
  "요가램", "썬더라이", "썬더볼트", "플러시",
  "마이농", "볼비트", "네오비트", "로젤리아",
  "꼴깍몬", "꿀꺽몬", "샤프니아", "샤크니아",
  "고래왕자", "고래왕", "둔타", "폭타",
  "코터스", "피그점프", "피그킹", "얼루기",
  "톱치", "비브라바", "플라이곤", "선인왕",
  "밤선인", "파비코", "파비코리", "쟝고",
  "세비퍼", "루나톤", "솔록", "미꾸리",
  "메깅", "가재군", "가재장군", "오뚝군",
  "점토도리", "릴링", "릴리요", "아노딥스",
  "아말도", "빈티나", "밀로틱", "캐스퐁",
  "켈리몬", "어둠대신", "다크펫", "해골몽",
  "미라몽", "트로피우스", "치렁", "앱솔",
  "마자", "눈꼬마", "얼음귀신", "대굴레오",
  "씨레오", "씨카이저", "진주몽", "헌테일",
  "분홍장이", "시라칸", "사랑동이", "아공이",
  "쉘곤", "보만다", "메탕", "메탕구",
  "메타그로스", "레지락", "레지아이스", "레지스틸",
  "라티아스", "라티오스", "가이오가", "그란돈",
  "레쿠쟈", "지라치", "테오키스",
};

// Nombre de la especie en el idioma activo (cae al de DEX_TBL si ese
// idioma no tiene nombre propio para ella).
static inline const char *dexName(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return DEX_TBL[0].name;
  const char *n = (gLang == LANG_FR)   ? DEX_NAME_FR[dex]
                  : (gLang == LANG_DE) ? DEX_NAME_DE[dex]
                  : (gLang == LANG_JA) ? DEX_NAME_JA[dex]
                  : (gLang == LANG_KO) ? DEX_NAME_KO[dex]
                                       : nullptr;
  return n ? n : DEX_TBL[dex].name;
}

// Opciones de evolucion de una especie (1 si es lineal, >1 si ramifica, 0 si es final).
static inline uint8_t dexEvoOptions(int16_t species, int16_t out[EVO_BRANCH_MAX]) {
  if (species < 1 || species > DEX_COUNT) return 0;
  for (uint8_t i = 0; i < EVO_BRANCH_COUNT; i++) {
    if (EVO_BRANCH_TBL[i].from == species) {
      for (uint8_t j = 0; j < EVO_BRANCH_TBL[i].count; j++) out[j] = EVO_BRANCH_TBL[i].to[j];
      return EVO_BRANCH_TBL[i].count;
    }
  }
  if (DEX_TBL[species].evolvesTo == 0) return 0;
  out[0] = (int16_t)DEX_TBL[species].evolvesTo;
  return 1;
}
static inline bool dexHasBranches(int16_t species) {
  int16_t tmp[EVO_BRANCH_MAX];
  return dexEvoOptions(species, tmp) > 1;
}
static inline bool dexCanEvolveTo(int16_t species, int16_t target) {
  int16_t opts[EVO_BRANCH_MAX];
  uint8_t n = dexEvoOptions(species, opts);
  for (uint8_t i = 0; i < n; i++) if (opts[i] == target) return true;
  return false;
}

// el primer huevo de la partida: iniciales clasicos
static const int16_t CLASSIC_DEX[] = { 1, 4, 7, 25, 133 };
#define NUM_CLASSIC_DEX 5
