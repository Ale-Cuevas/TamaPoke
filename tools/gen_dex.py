#!/usr/bin/env python3
"""Genera dex.h (tabla de la Pokedex para el firmware) desde dex_data.py.

  python3 tools/gen_dex.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from dex_data import (DEX, TYPE_ACCENTS, TYPE_ORDER, TYPE2, CLASSIC, RARE, LEGENDARY, ENCOUNTER_ONLY,
                      EEVEE_BRANCHES, EVO_BRANCHES, SHEDINJA_FROM)
from dex_chart import TYPE_CHART
from dex_stats import BASE_STATS
from dex_names import LOCAL_NAMES


def rgb565(hexcol):
    r, g, b = int(hexcol[1:3], 16), int(hexcol[3:5], 16), int(hexcol[5:7], 16)
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


# bioma de fondo por tipo (la luz la pone la hora real del RTC)
# 0 PRADERA, 1 PLAYA, 2 BOSQUE, 3 VOLCAN, 4 MONTANA, 5 NIEVE,
# 6 CENTRAL (electrica), 7 PANTANO, 8 RUINAS (v1.27: hasta entonces esos tipos iban a la pradera)
TYPE_BIOME = {
    'agua': 1, 'planta': 2, 'bicho': 2, 'fuego': 3,
    'roca': 4, 'tierra': 4, 'dragon': 1, 'hielo': 5,  # los dragones gen1 (Dratini) viven en el agua
    'normal': 0, 'lucha': 0, 'volador': 0,
    'electrico': 6, 'veneno': 7, 'psiquico': 8, 'fantasma': 8,
    'acero': 4, 'siniestro': 2, 'hada': 0,  # v4.0 (los biomas del fork de DylanPDao)
}

# excepciones por dex# (el tipo no basta): fosiles marinos roca/agua -> playa
BIOME_OVERRIDE = {138: 1, 139: 1, 140: 1, 141: 1}  # Omanyte, Omastar, Kabuto, Kabutops


def line_bases():
    """Primera forma de la linea evolutiva de cada especie. Las ramas de
    EVO_BRANCHES y Shedinja (de Nincada) no tienen predecesor directo en DEX
    salvo la primera rama, asi que se enlazan aqui."""
    prev = {evo: num for num, _s, _d, _t, evo, _l in DEX if evo}
    for src, targets in EVO_BRANCHES.items():
        for b in targets:
            prev[b] = src
    prev[SHEDINJA_FROM[1]] = SHEDINJA_FROM[0]
    base = {}
    for num, *_ in DEX:
        cur = num
        while cur in prev:
            cur = prev[cur]
        base[num] = cur
    return base


def chart_char(atk, dfn):
    m = TYPE_CHART.get(atk, {}).get(dfn, 1)
    return {2: '+', 0.5: '-', 0: '0', 1: '.'}[m]


def main():
    nums = [d[0] for d in DEX]
    assert nums == list(range(1, len(DEX) + 1)), 'DEX tiene que ir de 1 a N sin huecos'
    dex_count = len(DEX)
    out = []
    out.append("#pragma once\n#include <stdint.h>\n#include \"i18n.h\"  // gLang\n\n")
    out.append("// GENERADO por tools/gen_dex.py desde tools/dex_data.py - no editar\n\n")
    out.append(f"#define DEX_COUNT {dex_count}\n")
    out.append("#define DEX_EEVEE 133  // rama al evolucionar: una de EEVEE_EVOS\n")
    out.append(f"#define EEVEE_EVO_COUNT {len(EEVEE_BRANCHES)}\n")
    out.append("static const int16_t EEVEE_EVOS[EEVEE_EVO_COUNT] = { %s };\n"
               % ", ".join(map(str, EEVEE_BRANCHES)))
    out.append(f"#define DEX_NINCADA {SHEDINJA_FROM[0]}\n")
    out.append(f"#define DEX_SHEDINJA {SHEDINJA_FROM[1]}\n")
    out.append("#define SHEDINJA_EGG_LV 20\n\n")
    max_b = max(len(v) for v in EVO_BRANCHES.values())
    out.append(f"#define EVO_BRANCH_MAX {max_b}\n")
    out.append("struct EvoBranch {\n"
               "  int16_t from;\n"
               "  uint8_t count;\n"
               "  int16_t to[EVO_BRANCH_MAX];\n"
               "};\n")
    out.append(f"#define EVO_BRANCH_COUNT {len(EVO_BRANCHES)}\n")
    out.append("static const EvoBranch EVO_BRANCH_TBL[EVO_BRANCH_COUNT] = {\n")
    for src, targets in sorted(EVO_BRANCHES.items()):
        out.append("  { %d, %d, { %s } },\n" % (src, len(targets), ", ".join(map(str, targets))))
    out.append("};\n\n")
    out.append("// los 18 tipos (los 15 de gen 1 y, al final, los 3 de v4.0), en el orden de TYPE_CHART\n")
    out.append("enum : uint8_t {\n")
    for i, t in enumerate(TYPE_ORDER):
        out.append(f"  TY_{t.upper()}{' = 0' if i == 0 else ''},\n")
    out.append("  TY_COUNT,\n  TY_NONE = 0xFF\n};\n\n")
    out.append(
        "// rareza: 0 = solo por evolucion, 1 = comun, 2 = raro, 3 = legendario, 4 = solo por encuentro\n"
        "// salvaje (v2.2, encounter.h): no sale de huevos al azar\n"
        "enum : uint8_t { R_EVO = 0, R_COMUN, R_RARO, R_LEGENDARIO, R_ENCUENTRO };\n\n"
        "struct DexEntry {\n"
        "  const char *name;\n"
        "  uint16_t evolvesTo;   // numero de dex, 0 = forma final\n"
        "  uint8_t evolveLevel;\n"
        "  uint8_t rarity;       // sale de huevo al azar si es R_COMUN..R_LEGENDARIO\n"
        "  uint16_t accent;      // color RGB565 del tipo para la UI\n"
        "  uint8_t bHp, bAtk, bDef, bSpe;  // base stats actuales (PokeAPI)\n"
        "  uint8_t biome;        // 0 pradera 1 playa 2 bosque 3 volcan 4 montana 5 nieve 6 central 7 pantano 8 ruinas\n"
        "  uint8_t type1, type2; // TY_*; type2 = TY_NONE si solo tiene uno (combate)\n"
        "  int16_t base;         // primera forma de su linea evolutiva\n"
        "};\n\n")
    # formas base = las que no son evolucion de nadie (ramas y Shedinja si lo son)
    evolved = ({d[4] for d in DEX if d[4]}
               | {b for targets in EVO_BRANCHES.values() for b in targets}
               | {SHEDINJA_FROM[1]})
    rarities = []
    out.append("static const DexEntry DEX_TBL[DEX_COUNT + 1] = {\n")
    out.append('  { "?", 0, 0, 0, 0x2946, 50, 50, 50, 50, 0, TY_NORMAL, TY_NONE, 0 },  // 0: sin usar\n')
    bases = line_bases()
    for num, slug, display, typ, evo, lvl in DEX:
        acc = rgb565(TYPE_ACCENTS[typ])
        if num in evolved:
            rar = 'R_EVO'
        elif num in ENCOUNTER_ONLY:
            rar = 'R_ENCUENTRO'
        elif num in LEGENDARY:
            rar = 'R_LEGENDARIO'
        elif num in RARE:
            rar = 'R_RARO'
        else:
            rar = 'R_COMUN'
        rarities.append(rar)
        hp, atk, df, spe = BASE_STATS[num]
        bio = BIOME_OVERRIDE.get(num, TYPE_BIOME[typ])
        t1 = f'TY_{typ.upper()}'
        t2 = f'TY_{TYPE2[num].upper()}' if num in TYPE2 else 'TY_NONE'
        tipos = typ + ('/' + TYPE2[num] if num in TYPE2 else '')
        out.append(f'  {{ "{display}", {evo}, {lvl}, {rar}, 0x{acc:04X}, {hp}, {atk}, {df}, {spe}, {bio}, '
                   f'{t1}, {t2}, {bases[num]} }},  // {num} {tipos}\n')
    out.append("};\n\n")

    # tabla de eficacias moderna (gen 6+, con el hada), de tools/dex_chart.py
    out.append(
        "// Tabla de eficacias actual (gen 6+, con el hada; v4.0), atacante en filas y defensor en\n"
        "// columnas, en el orden TY_*: " + " ".join(t[:3].upper() for t in TYPE_ORDER) + ".\n"
        "// '+' x2, '-' x0,5, '0' no le afecta, '.' normal. La usa battle.h (typeHalves).\n")
    out.append("static const char *const TYPE_CHART[TY_COUNT] = {\n")
    for a in TYPE_ORDER:
        out.append(f'  "{"".join(chart_char(a, d) for d in TYPE_ORDER)}",  // {a}\n')
    out.append("};\n\n")

    # Solo FR y DE tienen nombre propio en gen 1; ES/IT/PT usan el ingles.
    out.append(
        "// Nombres oficiales por idioma. FR y DE son los unicos latinos que difieren\n"
        "// del ingles en gen 1 (ES/IT/PT usan el de DEX_TBL); JA y KO van en UTF-8,\n"
        "// que se pinta con la fuente U8g2. nullptr = sin nombre propio.\n")
    for lg in ('fr', 'de', 'ja', 'ko'):
        out.append(f"static const char *const DEX_NAME_{lg.upper()}[DEX_COUNT + 1] = {{\n")
        fila = []
        for num in range(0, dex_count + 1):
            nm = LOCAL_NAMES.get(num, {}).get(lg)
            fila.append(f'"{nm}"' if nm else 'nullptr')
            if len(fila) == 4:
                out.append("  " + ", ".join(fila) + ",\n")
                fila = []
        if fila:
            out.append("  " + ", ".join(fila) + ",\n")
        out.append("};\n\n")
    out.append(
        "// Nombre de la especie en el idioma activo (cae al de DEX_TBL si ese\n"
        "// idioma no tiene nombre propio para ella).\n"
        "static inline const char *dexName(int16_t dex) {\n"
        "  if (dex < 1 || dex > DEX_COUNT) return DEX_TBL[0].name;\n"
        "  const char *n = (gLang == LANG_FR)   ? DEX_NAME_FR[dex]\n"
        "                  : (gLang == LANG_DE) ? DEX_NAME_DE[dex]\n"
        "                  : (gLang == LANG_JA) ? DEX_NAME_JA[dex]\n"
        "                  : (gLang == LANG_KO) ? DEX_NAME_KO[dex]\n"
        "                                       : nullptr;\n"
        "  return n ? n : DEX_TBL[dex].name;\n"
        "}\n\n"
        "// Opciones de evolucion de una especie (1 si es lineal, >1 si ramifica, 0 si es final).\n"
        "static inline uint8_t dexEvoOptions(int16_t species, int16_t out[EVO_BRANCH_MAX]) {\n"
        "  if (species < 1 || species > DEX_COUNT) return 0;\n"
        "  for (uint8_t i = 0; i < EVO_BRANCH_COUNT; i++) {\n"
        "    if (EVO_BRANCH_TBL[i].from == species) {\n"
        "      for (uint8_t j = 0; j < EVO_BRANCH_TBL[i].count; j++) out[j] = EVO_BRANCH_TBL[i].to[j];\n"
        "      return EVO_BRANCH_TBL[i].count;\n"
        "    }\n"
        "  }\n"
        "  if (DEX_TBL[species].evolvesTo == 0) return 0;\n"
        "  out[0] = (int16_t)DEX_TBL[species].evolvesTo;\n"
        "  return 1;\n"
        "}\n"
        "static inline bool dexHasBranches(int16_t species) {\n"
        "  int16_t tmp[EVO_BRANCH_MAX];\n"
        "  return dexEvoOptions(species, tmp) > 1;\n"
        "}\n"
        "static inline bool dexCanEvolveTo(int16_t species, int16_t target) {\n"
        "  int16_t opts[EVO_BRANCH_MAX];\n"
        "  uint8_t n = dexEvoOptions(species, opts);\n"
        "  for (uint8_t i = 0; i < n; i++) if (opts[i] == target) return true;\n"
        "  return false;\n"
        "}\n\n")

    out.append("// el primer huevo de la partida: iniciales clasicos\n")
    out.append("static const int16_t CLASSIC_DEX[] = { %s };\n" % ", ".join(map(str, CLASSIC)))
    out.append(f"#define NUM_CLASSIC_DEX {len(CLASSIC)}\n")
    from collections import Counter
    c = Counter(rarities)
    print(f"bases: {c['R_COMUN']} comunes, {c['R_RARO']} raras, {c['R_LEGENDARIO']} legendarias, "
          f"{c['R_ENCUENTRO']} de encuentro, {c['R_EVO']} solo-evolucion")

    path = os.path.join(os.path.dirname(__file__), '..', 'dex.h')
    open(path, 'w').write(''.join(out))
    print(f"guardado {os.path.normpath(path)} ({len(DEX)} especies)")


if __name__ == '__main__':
    main()
