#!/usr/bin/env python3
"""Importa las especies 152-386 (gen 2 y gen 3) de DylanPDao/TamaPoke (MIT).

  uv run python -I tools/import_gen23.py RUTA_AL_CLON

Se guarda por procedencia: es un script de una vez, pero se puede volver a
correr (reescribe los mismos bloques marcados) y sale igual.

Lee del clon, sin ejecutar su codigo (solo literales, con ast):
  - tools/dex_data.py: las filas (num, slug, NOMBRE, tipo, evolucionaA, nivel),
    RARE y LEGENDARY
  - tools/dex_stats.py: (hp, atk, def, vel, spa, spd); aqui solo los 4 primeros
  - tools/dex_types.py: los tipos actuales (gen 6+) de cada especie y la tabla
    de eficacias moderna de 18 tipos

Escribe:
  - tools/dex_data.py: las filas 152-386 (bloque marcado al final de DEX), sus
    segundos tipos (bloque marcado al final de TYPE2), sus rarezas (bloque
    marcado tras ENCOUNTER_ONLY) y, en las filas de gen 1, el tipo principal
    moderno y los enlaces a gen 2 (Golbat -> Crobat, Onix -> Steelix...)
  - tools/dex_stats.py: las stats de 1-386 (las de 1-151 no cambian)
  - tools/dex_chart.py: la tabla de eficacias moderna, con los tipos en espanol

Reglas:
  - evolucionaA > 386 pasa a 0 (forma final): Togetic, Murkrow, Sneasel...
  - las ramas ya vienen resueltas en el clon a la primera (Gardevoir, Glalie)
  - gen 1 solo gana los enlaces cuyo destino esta en 152-386; Magneton, Rhydon,
    Lickitung, Tangela, Electabuzz y Magmar siguen siendo formas finales
  - los segundos tipos de gen 1 se cambian a mano en dex_data.py; aqui solo se
    comprueba que todo 1-386 cuadra con los tipos del clon
"""
import ast
import os
import re
import sys

LAST = 386
HERE = os.path.dirname(os.path.abspath(__file__))

# ingles (clon) -> espanol (nuestro TYPE_ORDER)
TR = {
    'normal': 'normal', 'fire': 'fuego', 'water': 'agua', 'electric': 'electrico', 'grass': 'planta',
    'ice': 'hielo', 'fighting': 'lucha', 'poison': 'veneno', 'ground': 'tierra', 'flying': 'volador',
    'psychic': 'psiquico', 'bug': 'bicho', 'rock': 'roca', 'ghost': 'fantasma', 'dragon': 'dragon',
    'dark': 'siniestro', 'steel': 'acero', 'fairy': 'hada',
}

# niveles que cambian: Azurill -> Marill al 25 y Marill -> Azumarill al 18 haria bajar el nivel
# a lo largo de la cadena (test_dex los_niveles_de_evolucion_suben_a_lo_largo_de_la_cadena)
LEVEL_FIX = {298: 10}

MARK_DEX = '    # --- 152-386: generado por tools/import_gen23.py (DylanPDao/TamaPoke, MIT)\n'
MARK_T2 = '    # --- 152-386: generado por tools/import_gen23.py\n'
MARK_RAR_A = '# --- rarezas de 152-386: generado por tools/import_gen23.py\n'
MARK_RAR_B = '# --- fin de lo generado por tools/import_gen23.py\n'


def literals(path):
    """Asignaciones de nivel superior con valor literal, sin ejecutar el fichero."""
    tree = ast.parse(open(path, encoding='utf-8').read(), path)
    out = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name):
            try:
                out[node.targets[0].id] = ast.literal_eval(node.value)
            except ValueError:
                pass
    return out


def fmt_set(nums):
    return '{' + ', '.join(str(n) for n in sorted(nums)) + '}'


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    clone = os.path.join(sys.argv[1], 'tools')
    d_data = literals(os.path.join(clone, 'dex_data.py'))
    d_stats = literals(os.path.join(clone, 'dex_stats.py'))['BASE_STATS']
    d_types = literals(os.path.join(clone, 'dex_types.py'))
    d_rows = {r[0]: r for r in d_data['DEX']}
    types = {n: (TR[a], TR[b] if b else None) for n, (a, b) in d_types['TYPES'].items() if n <= LAST}

    # ---- dex_data.py -------------------------------------------------------------------
    path = os.path.join(HERE, 'dex_data.py')
    src = open(path, encoding='utf-8').read()

    # gen 1: tipo principal moderno y enlaces a gen 2
    row_re = re.compile(r"^    \((\d+), '([^']*)', '([^']*)', '([a-z]+)', (\d+), (\d+)\),$", re.M)

    def gen1(m):
        num, slug, disp, typ, evo, lvl = int(m[1]), m[2], m[3], m[4], int(m[5]), int(m[6])
        if num > 151:
            return m[0]
        typ = types[num][0]
        devo, dlvl = d_rows[num][4], d_rows[num][5]
        if evo == 0 and 152 <= devo <= LAST:
            evo, lvl = devo, dlvl
        return f"    ({num}, '{slug}', '{disp}', '{typ}', {evo}, {lvl}),"

    src = row_re.sub(gen1, src)

    # 152-386: el bloque marcado al final de DEX (se reemplaza si ya estaba)
    rows = []
    for num in range(152, LAST + 1):
        _n, slug, disp, _t, evo, lvl = d_rows[num]
        if evo > LAST:
            evo, lvl = 0, 0
        lvl = LEVEL_FIX.get(num, lvl)
        rows.append(f"    ({num}, '{slug}', '{disp}', '{types[num][0]}', {evo}, {lvl}),\n")
    dex_start = src.index('DEX = [\n')
    dex_end = src.index('\n]\n', dex_start) + 1
    body = src[dex_start:dex_end]
    if MARK_DEX in body:
        body = body[:body.index(MARK_DEX)]
    else:
        body = body.rstrip('\n') + '\n'
    body += '\n' + MARK_DEX + ''.join(rows)
    body = body.replace('\n\n\n', '\n\n')
    src = src[:dex_start] + body + src[dex_end:]

    # segundos tipos de 152-386
    t2_start = src.index('TYPE2 = {\n')
    t2_end = src.index('\n}\n', t2_start) + 1
    body = src[t2_start:t2_end]
    if MARK_T2 in body:
        body = body[:body.index(MARK_T2)]
    body = body.rstrip('\n') + '\n'
    pares = [f'{n}: {types[n][1]!r}' for n in range(152, LAST + 1) if types[n][1]]
    lines = []
    for i in range(0, len(pares), 6):
        lines.append('    ' + ', '.join(pares[i:i + 6]) + ',\n')
    body += MARK_T2 + ''.join(lines)
    src = src[:t2_start] + body + src[t2_end:]

    # rarezas: las del clon dentro de 152-386; los legendarios de gen 2/3 son solo de encuentro
    # (como Mew), y Slowking, base suelta como Politoed y Bellossom, es rara como ellos.
    rng = range(152, LAST + 1)
    leg = {n for n in d_data['LEGENDARY'] if n in rng}
    # Tyrogue tambien es raro: Hitmonlee, su evolucion, lo era. (Espeon y Umbreon salen del clon como
    # raras, pero aqui son ramas de Eevee: solo por evolucion)
    rare = ({n for n in d_data['RARE'] if n in rng} | {199, 236}) - {196, 197}
    block = (MARK_RAR_A
             + f'RARE |= {fmt_set(rare)}\n'
             + '# los legendarios de gen 2/3 (LEGENDARY del clon) son solo de encuentro, como Mew\n'
             + '# (encounter.h ENC_EXCL), asi que LEGENDARY no gana ninguno\n'
             + f'ENCOUNTER_ONLY |= {fmt_set(leg)}\n'
             + MARK_RAR_B)
    if MARK_RAR_A in src:
        a = src.index(MARK_RAR_A)
        b = src.index(MARK_RAR_B) + len(MARK_RAR_B)
        src = src[:a] + block + src[b:]
    else:
        anchor = re.search(r'^ENCOUNTER_ONLY = \{[^}]*\}\n', src, re.M)
        src = src[:anchor.end()] + block + src[anchor.end():]
    open(path, 'w', encoding='utf-8').write(src)

    # ---- dex_stats.py ------------------------------------------------------------------
    spath = os.path.join(HERE, 'dex_stats.py')
    ours = literals(spath)['BASE_STATS']
    with open(spath, 'w', encoding='utf-8') as f:
        f.write('# GENERADO desde PokeAPI (pokemon_stats.csv): num -> (hp, atk, def, vel)\n')
        f.write('# 152-386: tools/import_gen23.py, de DylanPDao/TamaPoke (los 4 primeros de sus 6)\n')
        f.write('BASE_STATS = {\n')
        for num in range(1, LAST + 1):
            st = ours[num] if num <= 151 else tuple(d_stats[num][:4])
            f.write(f'    {num}: {st!r},\n')
        f.write('}\n')

    # ---- dex_chart.py ------------------------------------------------------------------
    cpath = os.path.join(HERE, 'dex_chart.py')
    with open(cpath, 'w', encoding='utf-8') as f:
        f.write('# -*- coding: utf-8 -*-\n')
        f.write('"""GENERADO por tools/import_gen23.py desde DylanPDao/TamaPoke (tools/dex_types.py, MIT).\n\n')
        f.write('Tabla de eficacias moderna (gen 6+, con el hada): atacante -> {defensor: multiplicador}.\n')
        f.write('Lo que no aparece es x1. gen_dex.py la escribe en dex.h como TYPE_CHART.\n"""\n\n')
        f.write('TYPE_CHART = {\n')
        for atk, row in d_types['CHART'].items():
            cells = ', '.join(f'{TR[k]!r}: {v!r}' for k, v in row.items())
            f.write(f'    {TR[atk]!r}: {{{cells}}},\n')
        f.write('}\n')

    # ---- comprobacion: los tipos de 1-386 cuadran con los del clon ---------------------
    ns = {}
    exec(compile(open(path, encoding='utf-8').read(), path, 'exec'), ns)  # nuestro fichero, no el del clon
    mal = []
    for num, _s, disp, typ, _e, _l in ns['DEX']:
        got = (typ, ns['TYPE2'].get(num))
        if got != types[num]:
            mal.append(f'  {num} {disp}: {got} != {types[num]}')
    if mal:
        print('tipos que no cuadran (cambialos a mano en TYPE2):\n' + '\n'.join(mal))
        raise SystemExit(1)
    print(f'ok: {len(ns["DEX"])} especies, {len(rows)} importadas, tipos de 1-{LAST} al dia')


if __name__ == '__main__':
    main()
