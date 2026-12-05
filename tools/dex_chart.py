# -*- coding: utf-8 -*-
"""GENERADO por tools/import_gen23.py desde DylanPDao/TamaPoke (tools/dex_types.py, MIT).

Tabla de eficacias moderna (gen 6+, con el hada): atacante -> {defensor: multiplicador}.
Lo que no aparece es x1. gen_dex.py la escribe en dex.h como TYPE_CHART.
"""

TYPE_CHART = {
    'normal': {'roca': 0.5, 'fantasma': 0, 'acero': 0.5},
    'fuego': {'fuego': 0.5, 'agua': 0.5, 'planta': 2, 'hielo': 2, 'bicho': 2, 'roca': 0.5, 'dragon': 0.5, 'acero': 2},
    'agua': {'fuego': 2, 'agua': 0.5, 'planta': 0.5, 'tierra': 2, 'roca': 2, 'dragon': 0.5},
    'electrico': {'agua': 2, 'electrico': 0.5, 'planta': 0.5, 'tierra': 0, 'volador': 2, 'dragon': 0.5},
    'planta': {'fuego': 0.5, 'agua': 2, 'planta': 0.5, 'veneno': 0.5, 'tierra': 2, 'volador': 0.5, 'bicho': 0.5, 'roca': 2, 'dragon': 0.5, 'acero': 0.5},
    'hielo': {'fuego': 0.5, 'agua': 0.5, 'planta': 2, 'hielo': 0.5, 'tierra': 2, 'volador': 2, 'dragon': 2, 'acero': 0.5},
    'lucha': {'normal': 2, 'hielo': 2, 'veneno': 0.5, 'volador': 0.5, 'psiquico': 0.5, 'bicho': 0.5, 'roca': 2, 'fantasma': 0, 'siniestro': 2, 'acero': 2, 'hada': 0.5},
    'veneno': {'planta': 2, 'veneno': 0.5, 'tierra': 0.5, 'roca': 0.5, 'fantasma': 0.5, 'acero': 0, 'hada': 2},
    'tierra': {'fuego': 2, 'electrico': 2, 'planta': 0.5, 'veneno': 2, 'volador': 0, 'bicho': 0.5, 'roca': 2, 'acero': 2},
    'volador': {'electrico': 0.5, 'planta': 2, 'lucha': 2, 'bicho': 2, 'roca': 0.5, 'acero': 0.5},
    'psiquico': {'lucha': 2, 'veneno': 2, 'psiquico': 0.5, 'siniestro': 0, 'acero': 0.5},
    'bicho': {'fuego': 0.5, 'planta': 2, 'lucha': 0.5, 'veneno': 0.5, 'volador': 0.5, 'psiquico': 2, 'fantasma': 0.5, 'siniestro': 2, 'acero': 0.5, 'hada': 0.5},
    'roca': {'fuego': 2, 'hielo': 2, 'lucha': 0.5, 'tierra': 0.5, 'volador': 2, 'bicho': 2, 'acero': 0.5},
    'fantasma': {'normal': 0, 'psiquico': 2, 'fantasma': 2, 'siniestro': 0.5},
    'dragon': {'dragon': 2, 'acero': 0.5, 'hada': 0},
    'siniestro': {'lucha': 0.5, 'psiquico': 2, 'fantasma': 2, 'siniestro': 0.5, 'hada': 0.5},
    'acero': {'fuego': 0.5, 'agua': 0.5, 'electrico': 0.5, 'hielo': 2, 'roca': 2, 'acero': 0.5, 'hada': 2},
    'hada': {'fuego': 0.5, 'lucha': 2, 'veneno': 0.5, 'dragon': 2, 'siniestro': 2, 'acero': 0.5},
}
