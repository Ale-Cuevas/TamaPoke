#pragma once
#include <Arduino.h>

// Idiomas soportados. La fuente 5x7 de Arduino_GFX es una tabla CP437 completa
// (256 glifos), asi que SI hay acentos, dieresis y enes: van como byte suelto en
// octal (\240 a, \244 n~, \202 e, \204 a"...), nunca en UTF-8, porque la UI centra
// con strlen(t)*6 y un caracter de dos bytes descuadraria las etiquetas.
// No estan en CP437: las mayusculas acentuadas salvo E (\220), ni a~/o~ del portugues.
enum Lang : uint8_t { LANG_ES = 0, LANG_EN, LANG_FR, LANG_DE, LANG_IT, LANG_PT,
                     LANG_JA, LANG_KO, LANG_COUNT };
// idiomas que necesitan una fuente U8g2 y texto UTF-8 en vez de la tabla CP437
#define LANG_IS_CJK(l) ((l) == LANG_JA || (l) == LANG_KO)
#define LANG_DEFAULT LANG_EN  // idioma por defecto: ingles

extern Lang gLang;  // idioma activo (definido en i18n.cpp)

// IDs de cadena. El orden debe coincidir con la tabla STRINGS de i18n.cpp.
enum StrId : uint16_t {
  // estado del bicho
  S_EATING, S_LIKES, S_HUNGRY, S_NEEDS_BATH,
  S_EXHAUSTED, S_SAD,
  // ceremonias de despedida
  S_FAREWELL, S_DIED, S_GOODBYE,  // la segunda: la muerte por abandono (v1.60, era la escapada)
  // huevo
  S_EGG_HDR, S_EGG_LEGEND, S_EGG_RARE, S_EGG_TOUCH, S_EGG_MOVES, S_EGG_ALMOST,
  // formatos compartidos
  S_POKEDEX_FMT,   // "POKEDEX %u/%u" (registrados / DEX_COUNT)
  S_NAME_FMT,      // "%s%s Nv.%u"
  // dialogo soltar
  S_RELEASE_FMT, S_YES, S_NO,
  // minijuego y saco
  S_HITS_FMT, S_STR_GAIN_FMT, S_NEW_RECORD, S_RECORD_FMT,  // (v3.29: sin el "aporrea rapido!" del saco de antes)
  S_SCORE_FMT, S_GREAT_JOY, S_PLUS_JOY,
  // reloj / ajustes
  S_SET_TIME, S_HOUR, S_MIN, S_CLOCK_CANCEL, S_LANG_LABEL,
  // celebracion
  S_MEDAL_BANNER, S_GREAT, S_STREAK_DAYS_FMT,
  // ficha: perfil
  S_STREAK_FMT, S_VIN, S_BERRY_UNK,
  S_INFO_FMT, S_RENAME_HINT,
  // (v3.4: los de la antigua pagina de progreso, mas abajo, ya no se usan todos; se quedan: quitar un id corre las
  // 8 filas de i18n.cpp. test_tools.py lee los ids de este enum: aqui los comentarios no nombran ids)
  // ficha: combate
  S_BATTLE, S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT,
  // ficha: medallas
  S_MEDALS_FMT, S_BACK,
  // teclado y galeria
  S_NAME, S_DETAIL_BACK,
  // barras
  S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG,
  // marcador en vivo del minijuego
  S_REC_FMT,
  // ficha: pagina de progreso
  S_PROGRESS, S_LVL_FMT, S_NEXT_LVL_FMT, S_EVO_LABEL, S_FINAL_FORM,
  S_EVO_READY, S_EVO_BLOCKED, S_EVO_IN_FMT, S_MISTAKES_FMT,
  S_EVO_TAP,        // texto del boton de evolucion
  S_FAREWELL_BTN,   // v3.3: sin uso (era el boton de despedida; se queda: quitar un id corre las 8 filas)
  S_ABANDONED,      // estado con el vinculo apagandose por abandono (v1.60, era el boton de escapada)
  // dialogos de decision (evolucionar/mantener, despedirse/quedaros)
  S_EVO_Q, S_EVO_KEEP, S_FAR_Q, S_FAR_GO, S_FAR_STAY,
  S_CHOOSE_STARTER,  // titulo de la eleccion del inicial (primera vez)
  S_NO_SPRITES, S_LOAD_SPRITES,  // aviso cuando falta el sprite en la SD
  // pasos y mochila (v1.20): ficha WALK, hallazgos, meta, trucos del IMU
  S_WALK, S_STEPS_FMT, S_STEPS_TOTAL_FMT, S_FINDS_FMT, S_BACKPACK, S_NO_IMU,
  S_GOAL_DONE, S_FOUND, S_BACKPACK_FULL, S_USE_FMT, S_CHARM_HELD, S_BACKPACK_EMPTY,
  S_GRUMPY, S_DIZZY,
  // nombres de los objetos, en el orden de IT_* (pet.h)
  S_IT_GOLDEN, S_IT_PROTEIN, S_IT_IRON, S_IT_CARBOS, S_IT_CHARM, S_IT_RARECANDY, S_IT_EGG, S_IT_CAKE, S_IT_REVIVE,
  S_IT_BALL,  // v2.2
  S_IT_BERRY_R, S_IT_BERRY_B, S_IT_BERRY_G, S_IT_BERRY_Y, S_IT_BERRY_P, S_IT_BERRY_O,  // v3.2: bayas de colores
  S_IT_LURE,  // v3.14: el Cebo
  S_IT_EDRINK,  // v3.33: la Bebida energetica
  S_IT_SHARD, S_IT_FOSSIL_LURE, S_IT_DRAGON_LURE, S_IT_LEGEND_LURE,  // v4.19: fragmentos y cebos especiales
  // combate de practica (v1.24): tarjeta VS, rotulos de cada golpe, resultado
  S_PRACTICE, S_SUPER_EFF, S_NOT_EFF, S_NO_EFFECT, S_CRITICAL, S_SPECIAL, S_TAP_CHARGE,
  S_SUDDEN_DEATH, S_RECOIL,  // v1.67: muerte subita (ataque 21 en adelante)
  S_WIN, S_LOSE, S_DRAW, S_PRACTICE_JOY_FMT, S_PRACTICE_NONE,
  // efectos de respuesta (v1.30): pildora de la subida de nivel
  S_LEVEL_UP,
  // la caja (v1.37): titulo, dialogos de guardar / despertar, el activo y los huecos sin bicho
  S_BOX_FMT, S_STORE_Q_FMT, S_WAKE_Q_FMT, S_SWAP_NOTE_FMT, S_NOW_FMT, S_BOX_EMPTY, S_BOX_DAMAGED,
  // combate (v1.38): el cartel que pide tocar, al lado de las flechas del especial
  S_TAP_BOX,
  // huevos limitados (v1.39): la casa vacia (titulo, mensaje, pista de la caja), la nota de los
  // dialogos que la dejarian vacia y la pista de la mochila
  S_NOEGG_HDR, S_NOEGG_MSG, S_NOEGG_BOX, S_NO_EGG_NOTE, S_EGG_HINT,
  // huevos al acabar una crianza (v1.40/v1.41): el boton "abrir un huevo (N)" de la casa vacia, la
  // nota del regalo, el mensaje de la casa vacia con huevos y el titulo del aviso de un regalo
  S_HATCH_FMT, S_GIFT_EGG_NOTE, S_NOEGG_HAVE, S_GIFT,
  // la cascada (v1.43): intro, pista, concentracion en vivo, record, resultado y el lavado
  S_ZEN_INTRO, S_ZEN_HOLD, S_FOCUS_FMT, S_ZEN_BEST_FMT, S_DEF_GAIN_FMT, S_CLEAN,
  // la carrera en trineo (v1.44): calibracion, pista, resultado
  S_DASH_HOLD, S_DASH_STILL, S_DASH_TILT, S_DODGED_FMT, S_SPD_GAIN_FMT,
  // v1.47: el entrenamiento ya al tope (en vez de "+0"); v4.11: sin la bonificacion aparte de la cascada
  S_ATK_MAX, S_DEF_MAX, S_SPE_MAX,
  // v1.49: leyenda de la barra fina de entrenamiento en la ficha de combate
  S_TRAIN_LEGEND,
  // v1.53: la mochila con su boton: como se usa y dormido solo se mira
  S_BAG_HINT, S_BAG_ASLEEP,
  // v1.54: tocar la tarta sin ninguna
  S_NO_CAKE,
  // v1.56: el botin de un combate ganado, que espera envuelto en casa
  S_BATTLE_GIFT,
  // v1.57: al evolucionar cambio la baya favorita (vuelve a ser un secreto)
  S_TASTES,
  // v1.59: la pista del Revivir en la mochila (no se usa a mano)
  S_REVIVE_HINT,
  // v1.60: muerte por abandono: estado sin vinculo, el dialogo (con o sin Revivir), el huevo que deja
  // y el estado al revivir
  S_WEAK, S_DYING_FMT, S_USE_REVIVE_FMT, S_NO_REVIVES, S_OK, S_DIED_EGG, S_REVIVED,
  // v1.63: la noche, tiene sueño (desde las 22)
  S_SLEEPY,
  // v1.64: una hora para el Revivir: los minutos que quedan, y el aviso de que murio
  S_DYING_LEFT_FMT, S_DIED_FMT, S_DIED_LATE,
  // stages: la lista de fases, el equipo, los carteles de la pelea y las insignias
  S_STAGES, S_BADGES, S_PICK_TEAM, S_START, S_BOSS, S_LOCKED, S_STAGE_CLEAR, S_STAGE_LOST,
  S_NEXT_RIVAL, S_GO_FMT, S_NEW_BADGE, S_LV_RANGE_FMT, S_TEAM_REWARD, S_REWARD_TODAY, S_STAGE_FMT,
  // el patio (v2.0): la tienda, sus botones y las etiquetas del dock (Cuidar / Jugar / Mochila)
  S_SHOP, S_BUY, S_USE, S_PURCHASED, S_DOCK_CARE, S_DOCK_PLAY, S_DOCK_BAG, S_DOCK_GAMES, S_DOCK_SHOP,
  // el huevo del patio (v2.0, Y3): la pista de agitarlo (en el globo, con lo que le falta)
  S_EGG_SHAKE,
  // la tienda de la mochila y las zonas (v2.0, Y4; renombrado a Zonas)
  S_TAB_ITEMS, S_ZONES, S_BUY_FMT, S_NOT_ENOUGH, S_BAG_FULL,
  S_MAP_1, S_MAP_2, S_MAP_3, S_MAP_4, S_MAP_5,
  S_MAP_6, S_MAP_7, S_MAP_8, S_MAP_9,
  S_MAP_10, S_MAP_11, S_MAP_12, S_MAP_13, S_MAP_14, S_MAP_15, S_MAP_16, S_MAP_17, S_MAP_18,  // un mapa por tipo (el primero + mapa - 1)
  S_USING, S_NOT_ON_SD, S_SHOP_HINT,
  // los viajes del patio (v2.0, Y5): los recuerdos (el primero + su id, 0..SOUV_COUNT-1; v3.15: 45) y las plantillas de
  // sucesos (el primero + la plantilla; travel.h; v3.15: 17)
  S_SOUV_0, S_SOUV_1, S_SOUV_2, S_SOUV_3, S_SOUV_4, S_SOUV_5, S_SOUV_6, S_SOUV_7, S_SOUV_8, S_SOUV_9, S_SOUV_10, S_SOUV_11, S_SOUV_12, S_SOUV_13, S_SOUV_14, S_SOUV_15, S_SOUV_16, S_SOUV_17, S_SOUV_18, S_SOUV_19, S_SOUV_20, S_SOUV_21, S_SOUV_22, S_SOUV_23, S_SOUV_24,
  S_SOUV_25, S_SOUV_26, S_SOUV_27, S_SOUV_28, S_SOUV_29, S_SOUV_30, S_SOUV_31, S_SOUV_32, S_SOUV_33, S_SOUV_34,
  S_SOUV_35, S_SOUV_36, S_SOUV_37, S_SOUV_38, S_SOUV_39, S_SOUV_40, S_SOUV_41, S_SOUV_42, S_SOUV_43, S_SOUV_44,
  S_TRV_EV_0, S_TRV_EV_1, S_TRV_EV_2, S_TRV_EV_3, S_TRV_EV_4, S_TRV_EV_5, S_TRV_EV_6, S_TRV_EV_7, S_TRV_EV_8, S_TRV_EV_9, S_TRV_EV_10, S_TRV_EV_11, S_TRV_EV_12,
  S_TRV_EV_13, S_TRV_EV_14, S_TRV_EV_15, S_TRV_EV_16,  // v3.15: uno por mapa nuevo (volcan, central, torre, distrito)
  // los viajes, las pantallas (v2.0, Y5b)
  S_TRV_TITLE, S_TRV_TRAVELLING, S_TRV_ONWAY, S_TRV_BACK_FMT, S_TRV_AWAY, S_TRV_GO, S_TRV_BAGFULL, S_TRV_NEW,
  S_TRV_FOUND_FMT, S_COLLECTION, S_TRV_NOPETS, S_TRV_NOCLOCK, S_RAR_0, S_RAR_1, S_RAR_2, S_TRV_AWAY_FMT,
  // encuentros salvajes (v2.2): la pista de la Poke Ball, la pantalla del encuentro, el resultado y la captura
  S_BALL_HINT, S_WILD_APPEARED_FMT, S_WILD_TAP, S_WILD_PICK, S_WILD, S_WILD_WON, S_WILD_LOST,
  S_WILD_GROW, S_THROW_BALL, S_BALLS_LEFT_FMT, S_THROW, S_CAPTURED_FMT, S_CAPTURE_EGG, S_WILD_LEFT_FMT,
  S_WILD_FLED_FMT, S_NO_BALLS, S_NO_ROOM, S_EGG_CAPTURED,
  // dos bichos en casa (v3.0): la caja pregunta cual se guarda o con cual se cambia
  S_BOX_WHICH_STORE, S_BOX_WHICH_SWAP,
  // v3.3: el menu de cada bicho en el patio (la etiqueta del antiguo boton Cuidar es ahora su fila del mimo),
  // los nombres cortos de la lista de comida (en el orden de FOOD_* de food.h) y el selector de bicho
  S_PM_SLEEP, S_PM_WAKE, S_PM_FOOD, S_PM_STATUS, S_PM_EVOLVE, S_PM_FAREWELL, S_PM_BACK,
  S_FD_PLAIN, S_FD_RED, S_FD_BLUE, S_FD_GREEN, S_FD_YELLOW, S_FD_PINK, S_FD_ORANGE, S_FD_CAKE, S_FD_GOLDEN,
  S_PICK_PLAY, S_PICK_ITEM,
  // v3.4: los tramos de las medallas del jugador y la 2.a pagina de la ficha (era "Combate")
  S_TIER_BRONZE, S_TIER_SILVER, S_TIER_GOLD, S_STATS,
  // v3.14: la pista del Cebo en la mochila cuando no se puede usar (para que sirve / ya hay un salvaje)
  S_LURE_HINT, S_LURE_BUSY, S_LURE_NOFIGHT,
  // v3.17: la pista del minijuego de la bola
  S_TAP_BALL,
  // v3.20 HOME: la pagina Casa de la tienda: titulo, las 3 lineas, los 9 niveles (el de la cama 1 + 3 * linea + nivel - 1),
  // los 3 efectos (%u), MAX y "Comprar %s por %u?"
  S_HOME, S_UPG_BED, S_UPG_GYM, S_UPG_TOY,
  S_UPG_BED1, S_UPG_BED2, S_UPG_BED3, S_UPG_GYM1, S_UPG_GYM2, S_UPG_GYM3, S_UPG_TOY1, S_UPG_TOY2, S_UPG_TOY3,
  S_UPG_BED_FX, S_UPG_GYM_FX, S_UPG_TOY_FX, S_MAX, S_BUY_UPG_FMT,
  // la ultima pagina de la ficha: soltar con el boton mantenido (card_release.h): titulo, el boton y la nota en gris
  S_RELEASE_PAGE, S_RELEASE_HOLD, S_RELEASE_LOCKED,
  // usar los muebles a mano (furn_use.h): el selector (quien juega / entrena), las horas de la sesion y su coste,
  // por que no (debajo del nombre en el aviso del patio), el resumen, la sesion empezada y la fila de parar del menu
  S_PICK_TOY, S_PICK_GYM, S_GYM_HOURS, S_GYM_H_FMT, S_GYM_ENE_FMT, S_FU_ASLEEP, S_FU_TRAINING, S_FU_WAIT, S_FU_CAP,
  S_FU_TIRED, S_FU_NOBODY, S_GYM_DONE_FMT, S_GYM_GO_FMT, S_GYM_STOP, S_GYM_LEFT_FMT,
  S_FU_LATE, S_GYM_BED_FMT,  // demasiado tarde para entrenar; la nota de las horas apagadas (a que hora se duerme)
  // v3.29: los juegos de fuerza: la pista y las notas del saco que se balancea, y los avisos de los combos
  S_SWING_HINT, S_GRADE_PERFECT, S_GRADE_GOOD, S_GRADE_MISS,
  S_CB_WATCH, S_CB_YOUR_TURN, S_CB_ROUND_FMT, S_CB_CLEAR, S_CB_SLOW, S_CB_MATCH,
  // v3.33: la Bebida energetica en la mochila: para que sirve, sin hora, dormido
  S_DRINK_HINT, S_DRINK_NOCLOCK, S_DRINK_ASLEEP,
  // tienda: "Tienes: n/tope" en la tarjeta de compra
  S_OWNED_FMT,
  // v4.1: los pasos de hoy bajo la hora del salvapantallas
  S_SAVER_STEPS_FMT,
  // backlog #4: el panel Combate (Jugar): su nombre, Gimnasio, Multijugador (apagado) y el aviso
  S_PLAY_BATTLE, S_GYM, S_MULTI, S_SOON,
  // backlog #7: los gimnasios expertos: titulo de la 2.a pagina de la lista, de la 2.a de insignias y el aviso
  S_HARD_GYMS, S_HARD_BADGES, S_HARD_OPEN,
  S_TEAM_REWARD_HARD,  // el premio del equipo en un experto (HARD_GROW_MIN = 1,5 h)
  // v4.11: el bloqueo (DEF): su nombre (titulo de la intro), la pista y "N bloqueados, M perfectos" del resultado
  S_GUARD_TITLE, S_GUARD_HINT, S_GUARD_STATS_FMT,
  // v4.14: el selector de huevos: titulo, "Huevo de %s", el misterioso (y cuantos), el origen y la pastilla Abrir
  S_EGG_PICK_HDR, S_EGG_OF_FMT, S_EGG_MYSTERY, S_EGG_MYSTERY_N, S_EGG_ORIG_CAP, S_EGG_ORIG_HEIR, S_EGG_HATCH,
  // v4.16: huevos en la caja: la pastilla "A la Caja", la nota sin casa libre, "Anadir un huevo" (hueco vacio de la
  // caja), "Despertar" (un huevo de la caja) y la nota del selector de la mochila sin casa ni hueco libre
  S_EGG_TO_BOX, S_EGG_NEED_HOME, S_EGG_ADD, S_EGG_WAKE, S_EGG_NO_ROOM,
  // v4.45: borrar un huevo de la mochila: la pastilla (mantenida) y la pregunta del dialogo
  S_EGG_DELETE, S_EGG_DELETE_Q,
  // v4.46: la linea de la pagina en el selector de la mochila ("Tus huevos (1/6)")
  S_EGG_YOURS,
  // v4.16: "guardar el huevo?" (el del patio, a la caja) y la nota de la casa que se queda vacia con huevos en la mochila
  S_STORE_EGG_Q, S_HOME_EMPTY_NOTE,
  // v4.19: huevos de viaje, fragmentos, cebos especiales, combates legendarios de 2 bichos y desbloqueos
  S_EGG_ORIG_TRAVEL, S_EGG_TRAVEL, S_SHARD_HINT_FMT, S_LURE_LOCKED, S_LURE_NOBALL_Q, S_WILD_PICK_2,
  S_UNLOCKS, S_UNLK_FOSSILS, S_UNLK_PSEUDOS, S_UNLK_LEG1, S_UNLK_LEG2, S_UNLK_LEG3,
  S_UNLK_OPEN, S_UNLK_FOSSIL_REQ, S_UNLK_PSEUDO_REQ, S_UNLK_LEG_REQ,
  S_UNLK_BANNER, S_SHARD_FORGED, S_TRV_EGG_GOT, S_TRV_SHARD_GOT,
  // v4.20: progresion de espacios de la caja en la tienda
  S_BOX_SPACE, S_BOX_SLOTS_FMT, S_BOX_LOCK_GYM, S_BOX_LOCK_HARD,
  // evoluciones ramificadas: etiqueta de forma nueva y origen del huevo de Shedinja (Lv 20)
  S_EVO_NEW, S_EGG_ORIG_SHEDINJA,
  // enlace multijugador (docs/LINK.md, Rama 1)
  S_DOCK_LINK, S_TRAINER_NAME, S_LINK_PLAYDATE, S_LINK_SEARCHING, S_LINK_NEARBY,
  S_LINK_OPEN_RULE, S_LINK_FAIR_RULE, S_LINK_INVITING, S_LINK_INVITED,
  S_LINK_ACCEPT, S_LINK_DECLINE, S_LINK_CANCEL, S_LINK_CONNECTED,
  S_LINK_HOST, S_LINK_GUEST, S_LINK_REMATCH, S_LINK_DONE, S_LINK_WAITING,
  S_LINK_LOST, S_LINK_DECLINED, S_LINK_BUSY, S_LINK_UPDATE, S_LINK_LOWBAT,
  S_LINK_RADIO_ERR, S_LINK_TIMEOUT, S_LINK_OTHER_MODE, S_LINK_PEER_AGAIN,
  // citas de juego (docs/LINK.md, Rama 2)
  S_EGG_ORIG_FRIEND, S_PD_PICK_TITLE, S_PD_READY, S_PD_WAIT_PEER,
  S_PD_TAP_EMOTE, S_PD_GIFT_TIME, S_PD_DONE_TITLE, S_PD_PLAY_AGAIN,
  S_PD_FRIEND_EGG, S_PD_CAP_NOTE, S_PD_NO_PET, S_PD_LEFT_FMT,
  // combates multijugador 4v4 (docs/LINK.md, Rama 3)
  S_PVP_PICK_NEXT, S_PVP_PEER_PICK, S_PVP_FRIENDLY,
  // nueva partida: elegir entrenador (chico / chica)
  S_CHOOSE_TRAINER, S_AVATAR_BOY, S_AVATAR_GIRL,
  STR_COUNT
};

const char *T(StrId id);       // texto en el idioma activo
const char *medalName(int i);  // v3.4: nombre de la medalla del jugador i (MD_*, MEDAL_COUNT)
const char *medalDesc(int i);  // v3.4: lo que mide (su tarjeta en la pagina de medallas)
#define STAGE_NAME_COUNT 16    // las 8 fases y los 8 expertos (igual que STAGE_ALL de stage.h)
const char *typeName(uint8_t t);   // backlog #23: nombre del tipo TY_* en MAYUSCULAS, para las insignias (typebadge.h)
const char *stageName(uint8_t i); // nombre de la fase 0-7 (planta ... dragon) o del experto 8-15 (glaciar ... ciudadela)

void loadLang();             // lee el idioma de NVS (llamar en setup)
void setLang(Lang l);        // cambia y persiste el idioma
