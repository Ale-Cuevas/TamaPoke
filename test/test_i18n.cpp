// Consistencia de las traducciones (i18n.cpp).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"  // MEDAL_COUNT (medals.h)
#include <ctype.h>
#include <string.h>
#include <vector>

static const char *LANG_NAME[LANG_COUNT] = { "ES", "EN", "FR", "DE", "IT", "PT", "JA", "KO" };

// extrae la firma de los especificadores de printf de una cadena: "%lud" -> "lu"
static std::vector<std::string> specs(const char *s) {
  std::vector<std::string> out;
  const char *p = s;
  while (*p) {
    if (*p != '%') { p++; continue; }
    p++;
    if (*p == '%') { p++; continue; }   // %% es un literal
    std::string sig;
    while (*p && strchr("-+ #0", *p)) p++;             // banderas
    while (*p && isdigit((unsigned char)*p)) p++;      // ancho
    if (*p == '.') { p++; while (*p && isdigit((unsigned char)*p)) p++; }
    while (*p && strchr("lhzjt", *p)) { sig += *p; p++; }  // modificador
    if (!*p) { out.push_back(sig + "<incompleto>"); break; }
    sig += *p++;
    out.push_back(sig);
  }
  return out;
}

static std::string joinSpecs(const std::vector<std::string> &v) {
  std::string s;
  for (size_t i = 0; i < v.size(); i++) { if (i) s += ","; s += "%" + v[i]; }
  return s.empty() ? "(sin formato)" : s;
}

// firma esperada de cada cadena con formato, sacada de las llamadas del sketch
struct ExpectedFmt { StrId id; const char *sig; };
static const ExpectedFmt EXPECTED[] = {
  { S_POKEDEX_FMT,     "%u,%u" },
  { S_NAME_FMT,        "%s,%s,%u" },
  { S_RELEASE_FMT,     "%s" },
  { S_HITS_FMT,        "%u" },
  { S_STR_GAIN_FMT,    "%u" },
  { S_RECORD_FMT,      "%u" },
  { S_SCORE_FMT,       "%u" },
  { S_STREAK_DAYS_FMT, "%u" },
  { S_STREAK_FMT,      "%u,%u" },
  { S_INFO_FMT,        "%s,%lu" },
  { S_MEDALS_FMT,      "%d,%d" },
  { S_REC_FMT,         "%u" },
  { S_LVL_FMT,         "%u" },
  { S_NEXT_LVL_FMT,    "%u,%u" },
  { S_EVO_IN_FMT,      "%u" },
  { S_MISTAKES_FMT,    "%u" },
  { S_FAREWELL_BTN,    "%s" },
  { S_DYING_FMT,       "%s" },
  { S_USE_REVIVE_FMT,  "%u" },
  { S_DYING_LEFT_FMT,  "%u" },  // v1.64
  { S_DIED_FMT,        "%s" },
  { S_STEPS_FMT,       "%lu" },
  { S_HATCH_FMT,       "%u" },
  { S_STEPS_TOTAL_FMT, "%lu" },
  { S_FINDS_FMT,       "%u,%u" },
  { S_USE_FMT,         "%s" },
  { S_BUY_FMT,         "%s" },
  { S_PRACTICE_JOY_FMT, "%u" },
  { S_BOX_FMT,         "%u,%u" },
  { S_STORE_Q_FMT,     "%s" },
  { S_WAKE_Q_FMT,      "%s" },
  { S_SWAP_NOTE_FMT,   "%s" },
  { S_NOW_FMT,         "%s" },
  { S_FOCUS_FMT,       "%u,%u" },
  { S_ZEN_BEST_FMT,    "%u,%u" },
  { S_DEF_GAIN_FMT,    "%u" },
  { S_DODGED_FMT,      "%u" },
  { S_SPD_GAIN_FMT,    "%u" },
  { S_GUARD_STATS_FMT, "%u,%u" },  // v4.11: el bloqueo
  { S_EGG_OF_FMT, "%s" },        // v4.14: el selector de huevos
  { S_EGG_MYSTERY_N, "%u" },
  { S_GO_FMT,          "%s" },  // stages
  { S_LV_RANGE_FMT,    "%u,%u" },
  { S_STAGE_FMT,       "%u" },
  { S_TRV_EV_0,        "%s" },  // Y5: la especie del bioma
  { S_TRV_EV_9,        "%s" },
  { S_TRV_BACK_FMT,    "%s" },  // Y5b
  { S_TRV_FOUND_FMT,   "%s" },
  { S_TRV_AWAY_FMT,    "%s" },
  { S_WILD_APPEARED_FMT, "%s" },  // v2.2: encuentros salvajes
  { S_BALLS_LEFT_FMT,  "%u" },
  { S_CAPTURED_FMT,    "%s" },
  { S_WILD_LEFT_FMT,   "%s" },
  { S_WILD_FLED_FMT,   "%s" },
  { S_UPG_BED_FX,      "%u" },  // v3.20 HOME
  { S_UPG_GYM_FX,      "%u" },
  { S_UPG_TOY_FX,      "%u" },
  { S_BUY_UPG_FMT,     "%s,%u" },
  // usar los muebles a mano (furn_use.h): las horas y su energia, el resumen, la sesion empezada, los minutos
  { S_GYM_H_FMT,       "%u" },
  { S_OWNED_FMT,       "%u,%u" },
  { S_SAVER_STEPS_FMT, "%u" },
  { S_GYM_ENE_FMT,     "%u" },
  { S_GYM_DONE_FMT,    "%s" },
  { S_GYM_GO_FMT,      "%u" },
  { S_GYM_LEFT_FMT,    "%u" },
  { S_GYM_BED_FMT,     "%u" },
  { S_CB_ROUND_FMT,    "%u" },  // v3.29: la ronda de los combos
  { S_SHARD_HINT_FMT,  "%u,%u" },  // v4.19: fragmentos y desbloqueos
  { S_UNLK_FOSSIL_REQ, "%u,%u" },
  { S_UNLK_LEG_REQ,    "%u,%u,%u,%u" },
  { S_BOX_SLOTS_FMT,   "%u,%u" },  // v4.20: progresion de espacios de la caja
  { S_BOX_LOCK_GYM,    "%u" },
  { S_BOX_LOCK_HARD,   "%u" },
  { S_LINK_INVITING,   "%s" },  // enlace multijugador (Rama 1)
  { S_LINK_INVITED,    "%s" },
  { S_LINK_PEER_AGAIN, "%s" },
  { S_PD_WAIT_PEER,    "%s" },  // citas de juego (Rama 2)
  { S_PD_FRIEND_EGG,   "%s" },
  { S_PD_LEFT_FMT,     "%u,%u" },
  { S_PVP_PEER_PICK,   "%s" },  // combates multijugador 4v4 (Rama 3)
};
static const int NUM_EXPECTED = (int)(sizeof(EXPECTED) / sizeof(EXPECTED[0]));

static const char *expectedSig(int id) {
  for (int i = 0; i < NUM_EXPECTED; i++)
    if ((int)EXPECTED[i].id == id) return EXPECTED[i].sig;
  return "(sin formato)";
}

TEST(i18n, ningun_idioma_tiene_huecos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      char where[64];
      snprintf(where, sizeof(where), "[%s][id %d]", LANG_NAME[lang], id);
      CHECK_MSG(s != NULL, where);
      if (s) CHECK_MSG(s[0] != 0, std::string("cadena vacia ") + where);
    }
  }
  gLang = LANG_DEFAULT;
}

// La fuente del firmware (glcdfont.h de Arduino_GFX) es una tabla CP437 de 256
// glifos, asi que SI admite acentos, pero cada uno tiene que ocupar UN byte: la
// UI centra con strlen(t)*6, y un caracter UTF-8 de dos bytes descuadraria la
// etiqueta. Este test no prohibe los bytes altos, prohibe el UTF-8.
TEST(i18n, los_acentos_van_en_un_solo_byte_no_en_utf8) {
  // secuencias de arranque de UTF-8 multibyte: 0xC2-0xDF, 0xE0-0xEF, 0xF0-0xF4
  auto arranqueUtf8 = [](unsigned char c) {
    return (c >= 0xC2 && c <= 0xDF) || (c >= 0xE0 && c <= 0xEF) || (c >= 0xF0 && c <= 0xF4);
  };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // los CJK van en UTF-8 a proposito, con fuente U8g2
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      if (!s) continue;
      for (const char *c = s; *c; c++) {
        unsigned char u = (unsigned char)*c;
        if (u < 128) continue;                 // ASCII: siempre vale
        if (!arranqueUtf8(u)) continue;        // byte alto suelto: es CP437, vale
        // un arranque UTF-8 solo es sospechoso si le sigue un byte de
        // continuacion (0x80-0xBF): entonces son dos glifos donde deberia ir uno
        unsigned char sig = (unsigned char)*(c + 1);
        char msg[200];
        snprintf(msg, sizeof(msg),
                 "parece UTF-8 (0x%02X 0x%02X) en [%s][id %d]: los acentos van en octal, "
                 "un byte por caracter, o se descuadra el centrado", u, sig, LANG_NAME[lang], id);
        CHECK_MSG(!(sig >= 0x80 && sig <= 0xBF), msg);
      }
    }
  }
  gLang = LANG_DEFAULT;
}

// un %u de mas o de menos en una traduccion es una lectura de basura de la pila
TEST(i18n, los_formatos_coinciden_en_todos_los_idiomas) {
  for (int id = 0; id < STR_COUNT; id++) {
    gLang = LANG_EN;
    std::vector<std::string> ref = specs(T((StrId)id));
    for (int lang = 0; lang < LANG_COUNT; lang++) {
      gLang = (Lang)lang;
      std::vector<std::string> got = specs(T((StrId)id));
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s en vez de %s (EN)", LANG_NAME[lang], id,
               T((StrId)id), joinSpecs(got).c_str(), joinSpecs(ref).c_str());
      CHECK_MSG(got == ref, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

// ...y ademas tienen que cuadrar con lo que pasa el sketch en cada llamada
TEST(i18n, los_formatos_cuadran_con_las_llamadas_del_sketch) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      std::string got = joinSpecs(specs(T((StrId)id)));
      const char *want = expectedSig(id);
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s, se esperaba %s", LANG_NAME[lang], id,
               T((StrId)id), got.c_str(), want);
      CHECK_MSG(got == want, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

// v3.4: las medallas del jugador (nombre y lo que mide)
TEST(i18n, las_medallas_estan_en_todos_los_idiomas) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    // los topes de longitud van en BYTES, que solo equivalen a caracteres con la
    // fuente CP437. En CJK cada kana ocupa 3 bytes y el limite real es de anchura
    // en pantalla, que aqui no se puede medir: eso se comprueba en la placa.
    const bool cjk = LANG_IS_CJK(lang);
    for (int m = 0; m < MEDAL_COUNT; m++) {
      const char *n = medalName(m), *d = medalDesc(m);
      char where[64];
      snprintf(where, sizeof(where), "[%s][medalla %d]", LANG_NAME[lang], m);
      CHECK_MSG(n && n[0], std::string("medalName vacio ") + where);
      CHECK_MSG(d && d[0], std::string("medalDesc vacio ") + where);
      // el nombre va en una fila de la pagina de medallas (con el disco a la izquierda) y en el banner; lo que
      // mide, en su tarjeta (con ": <valor>" detras)
      if (!cjk && n) CHECK_MSG(strlen(n) <= 14, std::string("nombre demasiado largo ") + where + ": " + n);
      if (!cjk && d) CHECK_MSG(strlen(d) <= 24, std::string("descripcion demasiado larga ") + where + ": " + d);
    }
    for (int t = S_TIER_BRONZE; t <= S_TIER_GOLD; t++)
      if (!cjk) CHECK_MSG(strlen(T((StrId)t)) <= 10, std::string("tramo demasiado largo: ") + T((StrId)t));
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_no_llevan_acentos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // los CJK van en UTF-8 con fuente U8g2
    gLang = (Lang)lang;
    for (int m = 0; m < MEDAL_COUNT; m++) {
      const char *tab[2] = { medalName(m), medalDesc(m) };
      for (int t = 0; t < 2; t++)
        for (const char *c = tab[t]; c && *c; c++)
          CHECK_MSG((unsigned char)*c < 128, std::string("no ASCII: ") + tab[t]);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, los_nombres_de_fase_estan_en_todos_los_idiomas) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    const bool cjk = LANG_IS_CJK(lang);
    for (int i = 0; i < STAGE_NAME_COUNT; i++) {
      const char *n = stageName((uint8_t)i);
      char where[64];
      snprintf(where, sizeof(where), "[%s][fase %d]", LANG_NAME[lang], i);
      CHECK_MSG(n && n[0], std::string("stageName vacio ") + where);
      // los nombres cuelgan de un cartel redondo: cortos (en CJK la anchura se ve en la placa)
      if (!cjk && n) CHECK_MSG(strlen(n) <= 12, std::string("nombre de fase demasiado largo ") + where + ": " + n);
      // no hay dos fases con el mismo nombre
      for (int j = 0; j < i; j++)
        CHECK_MSG(strcmp(n, stageName((uint8_t)j)) != 0, std::string("nombre de fase repetido ") + where);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, el_idioma_se_guarda_y_se_recupera) {
  mockNvsReset();
  setLang(LANG_DE);
  CHECK_EQ((int)gLang, (int)LANG_DE);
  gLang = LANG_ES;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DE);
  gLang = LANG_DEFAULT;
}

TEST(i18n, sin_ajuste_guardado_arranca_en_el_idioma_por_defecto) {
  mockNvsReset();
  gLang = LANG_IT;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, un_idioma_invalido_en_la_nvs_no_rompe_nada) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang", 200);  // valor corrupto
  p.end();
  gLang = LANG_ES;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, setLang_rechaza_valores_fuera_de_rango) {
  mockNvsReset();
  setLang(LANG_FR);
  setLang((Lang)LANG_COUNT);
  CHECK_EQ((int)gLang, (int)LANG_FR);
  setLang((Lang)250);
  CHECK_EQ((int)gLang, (int)LANG_FR);
  gLang = LANG_DEFAULT;
}
