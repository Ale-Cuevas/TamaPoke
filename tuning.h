#pragma once
// ============================================================================================
//  tuning.h: los numeros del equilibrio del juego, todos en un sitio
// ============================================================================================
// Para afinar el juego se cambia un valor aqui, se compila y se flashea (pio run -e tamapoke -t upload).
// Es logica pura (solo <stdint.h>): la usan el firmware, los tests del PC (test/) y el render (tools/render).
//
// Lo que NO esta aqui, a proposito:
//   - la curva de niveles (growth.h, LV_COST): cambiarla sube o baja de nivel a los bichos ya criados;
//     la de verdad se cambia con una migracion (clave "gcv", migrateGrowthCurve en pet.cpp)
//   - la fisica y la dificultad de los minijuegos (ballgame.h, zengame.h, dashgame.h, arriba del todo)
//   - los 8 estadios y los 8 expertos: esbirros, niveles, jefes (stage.h, STAGES y HARD_STAGES) y los
//     exclusivos salvajes (encounter.h)
//   - lo que fija el tamano de algo guardado en flash (GIFT_MAX, CAP_EGG_MAX, KEGG_MAX, ITEM ids, la caja): pet.h, box.h
//   - tiempos de animacion y de pantalla (pet.h, power.h, TamaPoke.ino)
//
// Al cambiar un valor:
//   1. ./test/run_tests.sh: los tests que fallen fijan a proposito ese numero (un balance que se decidio);
//      si el cambio es el que quieres, actualiza el test.
//   2. Si el numero sale en el README ("Game manual"), cambialo alli tambien.
//   3. docs/GAME_LOGIC.md cita algunos valores: revisa la seccion del sistema que tocaste.
// Las unidades van en cada comentario. "min" = minutos de juego (1 min de juego = 1 min real).
#include <stdint.h>
#include "upg_tiers.h"

// --------------------------------------------------------------------------------------------
// Tiempo de juego
// --------------------------------------------------------------------------------------------
// Ritmo de dibujo de los minijuegos, el saco, el combate, el encuentro y la luz de la caja (power.h,
// frameIntervalMs). Lo que cabe es lo que tarda un render: ~43 ms la pelota, ~56 ms el trineo (v3.23, medido
// con el volcado rapido). Bajarlo de lo que tarda el frame mas lento no sube los fps, solo deja el bucle sin
// respiro. La fisica no depende de este valor: va por tiempo real (gametime.h).
#define GAME_FRAME_MS 60
// Periodo de frame con el que se afinaron a mano los pasos de la fisica por frame (pelota, saco): todo lo que
// iba "por frame" se escala por dt / GAME_PHYS_REF_MS. No lo cambies sin retocar esas constantes.
#define GAME_PHYS_REF_MS 85

// Escalones de inactividad de la pantalla (power.h): ms desde el ultimo toque. Atenuada poco antes de que salga el
// salvapantallas (v4.1: 90 s y 2 min hasta la v4.0; ahora 4,5 y 5 min). Entre medias, a partir de POWER_CALM_MS
// (60 s, power.h) se dibuja algo menos.
#define POWER_DIM1_MS 270000UL  // pantalla atenuada (DIM_LOW)
#define POWER_DIM2_MS 300000UL  // salvapantallas (o casi apagada boca abajo)

// Ahorro de bateria (v4.38, power.h). Los dos apagados solo cuentan sin USB.
#define POWER_OFF_MS 900000UL         // sin tocar: la pantalla se apaga sola (tocar, sacudir, BOOT o PWR la encienden)
#define POWER_OFF_ASLEEP_MS 420000UL  // con los de casa dormidos, antes
#define POWER_SLEEP_MS 200            // cada light sleep con la pantalla encendida (como mucho, hasta el proximo frame)
#define POWER_SLEEP_DARK_MS 1000      // y con la pantalla apagada (el FIFO del IMU guarda ~2 s)
#define CPU_FAST_MHZ 240              // dibujando, jugando o con el enlace abierto
#define CPU_IDLE_MHZ 80               // el resto del tiempo
#define AUDIO_OFF_AFTER_MS 2000       // en reposo y callado este rato: se apagan el codec y el I2S
#define AUDIO_TAIL_MS 200             // lo que tarda el DMA en terminar de sonar un efecto

// PWR mantenido (pwrhold.h, v4.28). En la 2.16 el AXP2101 corta a los 4 s y el PCF85063 sigue con la hora. En
// la 1.75C (sin chip de reloj) el firmware apaga a los PWR_SOFTOFF_MS en deep sleep, que conserva la hora, y el
// PMU corta de verdad solo a los 10 s (red de seguridad si el firmware se cuelga).
#define PWR_SOFTOFF_MS 4000UL  // mantenido hasta aqui: apagado (los mismos 4 s que en la 2.16)
#define PWR_LONG_IRQ_MS 1500UL // umbral de la pulsacion larga del PMU (XPOWERS_AXP2101_IRQ_TIME_1S5, rtcbat.cpp)
// Encender tras ese apagado: PWR mantenido esto (contado desde que arranca el chip). Ni BOOT ni la pantalla
// encienden. No bajar de PWR_LONG_IRQ_MS: al soltar, el PMU daria una pulsacion corta (salvapantallas)
#define PWR_ON_HOLD_MS 2000UL
// Cuanto adelanta el reloj del ESP32 en deep sleep (oscilador RC interno), en partes por millon: se descuenta
// al encender. Medido en la 1.75C: +3,37 s en 480 s dormida, a temperatura ambiente
#define SOFTOFF_DRIFT_PPM 7000UL

// Gestos del tactil (gesture.h, handleTouch). El gesto se decide al levantar el dedo (como en un movil); x/y en px
// del lienzo de 466. Hasta la v4.24: deslizar = |dx| > 80 con |dy| < 70 y < 800 ms; tocar = < 40 px y < 1500 ms
#define TOUCH_LIFT_READS 2      // lecturas seguidas sin dedo para darlo por levantado: getPoint() devuelve 0 tambien
                                // si una lectura falla, y una sola cortaba el deslizar en dos (un toque y un trozo)
#define TAP_SLOP_PX 40          // tocar: el dedo se mueve menos que esto en x y en y...
#define TAP_MAX_MS 1500         // ...y se levanta antes de esto
#define SWIPE_MIN_PX 95         // deslizar: el eje principal recorre al menos esto (v4.25, medido en la placa: los
                                // deslizares queridos >= 109 px; un toque que resbala, 60-83 px)...
#define SWIPE_AXIS_X10 12       // ...y al menos 12/10 de lo del otro eje (~40 grados de margen: un pulgar hace arco)
#define SWIPE_MAX_MS 1200       // ...en menos de esto (mas lento es apoyar, arrastrar fuera de un boton para no pulsarlo)

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL

// --------------------------------------------------------------------------------------------
// Necesidades despierto: lo que baja cada minuto (Pet::tick, pet.cpp). Barras de 0 a 100.
// --------------------------------------------------------------------------------------------
// v4.37: de barras llenas y despierto, la comida se vacia en 3 h 30, la energia en 5 h y la felicidad en ~3 h (de media,
// contando el hambre y las cacas sin quitar). La comida baja FOOD_DRAIN puntos cada FOOD_DRAIN_EVERY min, repartidos.
#define FOOD_DRAIN 10           // comida -10 cada FOOD_DRAIN_EVERY min (nada mientras dura la tarta)
#define FOOD_DRAIN_EVERY 21
#define ENE_DRAIN 1             // energia -1 cada ENE_DRAIN_EVERY min...
#define ENE_DRAIN_EVERY 3
#define OVERWEIGHT_AT 50        // ...y -OVERWEIGHT_ENE_DRAIN mas (en el mismo toque) con el peso por encima de esto
#define OVERWEIGHT_ENE_DRAIN 1
#define JOY_DRAIN 1             // felicidad -1 cada JOY_DRAIN_EVERY min...
#define JOY_DRAIN_EVERY 6
#define JOY_DRAIN_HUNGRY 1      // ...y -1 mas cada minuto con la comida por debajo de JOY_HUNGRY_BELOW
#define JOY_HUNGRY_BELOW 30
#define NEED_LOW 25             // por debajo: esta triste (mood) y lo pide en un globo del patio
// alarma de necesidad critica: con un bicho de casa despierto a NEED_ALARM_AT o menos en su necesidad mas baja, la
// placa suena dos pitidos cada NEED_ALARM_EVERY_MS hasta que se arregla (por debajo de NEED_LOW, justo encima de
// SLIP_AT: avisa antes del descuido). Volumen 0 = en silencio
#define NEED_ALARM_AT 15
#define NEED_ALARM_EVERY_MS 2000UL

// cacas (v1.58): probabilidad (%) por minuto despierto con la comida por encima de POOP_MIN_FOOD. Era 15 (una
// cada ~7 min); con 5, una cada ~20 min. Solo se quitan tocandolas (o con una sesion entera de cascada).
// POOP_MAX tambien es cuantas caben en el patio.
#define POOP_ODDS 5
#define POOP_MIN_FOOD 40
#define POOP_MAX 3
// v3.1 (sin limpieza): una caca con mas de POOP_STALE_MIN min en el suelo es "vieja" y, despierto, cada
// POOP_JOY_EVERY min quita felicidad: POOP_JOY_DRAIN[n] con n = cuantas viejas hay (0..POOP_MAX). Dormido no
#define POOP_STALE_MIN 5
#define POOP_JOY_EVERY 12
static const uint8_t POOP_JOY_DRAIN[POOP_MAX + 1] = { 0, 1, 2, 4 };

// el peso es grasa de mas: 0 = en forma. Una tarta (+12) dura ~3 h despierto (v1.22)
#define WEIGHT_BURN_AWAKE_MIN 15   // -1 de peso cada 15 min despierto
#define WEIGHT_BURN_SLEEP_MIN 30   // -1 cada 30 min durmiendo

// la disciplina forja la defensa: GOOD_CARE_MIN minutos seguidos despierto con todas las necesidades a
// GOOD_CARE_MIN_NEED o mas = +1 DEF
#define GOOD_CARE_MIN_NEED 40
#define GOOD_CARE_MIN 720          // 12 h

// descuido: una necesidad a SLIP_AT o menos cuenta como error de cuidado (retrasa la evolucion 1 nivel y
// quita SLIP_BOND de vinculo); luego hacen falta SLIP_COOLDOWN_MIN minutos despierto para contar otro
#define SLIP_AT 10
#define SLIP_COOLDOWN_MIN 60
#define SLIP_BOND 1

// --------------------------------------------------------------------------------------------
// Dormido (Pet::sleepMinute) y la noche (Pet::nightMinute). Necesita el reloj.
// --------------------------------------------------------------------------------------------
#define SLEEP_ENE_GAIN 6           // energia +6/min dormido
// siesta (de dia): comida y felicidad -1 cada NAP_FOOD_JOY_EVERY min, sin bajar de sus suelos
#define NAP_FOOD_JOY_EVERY 4
#define NAP_FOOD_FLOOR 30
#define NAP_JOY_FLOOR 35
// de noche (de SLEEPY_HOUR a WAKE_HOUR) baja la cuarta parte que en una siesta (v3.13: 8 -> 16 min; comida 16x mas
// lenta que despierto), con suelos mas altos: acostado lleno a las 23, amanece a las 9 con ~62
#define NIGHT_FOOD_JOY_EVERY 16
#define NIGHT_FOOD_FLOOR 50
#define NIGHT_JOY_FLOOR 50
// Desde SLEEPY_HOUR tiene sueno (globo con "zzz"); a las BED_HOUR se duerme solo y, despertado antes de
// WAKE_HOUR, vuelve a dormirse a los NIGHT_RESLEEP_MIN minutos despierto. A las WAKE_HOUR se despierta solo,
// si se durmio de noche (desde EVENING_HOUR: una siesta de tarde no). Acostarlo tu con sueno da BED_BOND de
// vinculo, una vez por noche y fuera del tope diario.
#define EVENING_HOUR 20
#define SLEEPY_HOUR 22
#define BED_HOUR 23
#define WAKE_HOUR 9
#define NIGHT_RESLEEP_MIN 30
#define BED_BOND 3

// --------------------------------------------------------------------------------------------
// Placa apagada (Pet::syncClock): el tiempo pasa igual, pero con piedad
// --------------------------------------------------------------------------------------------
// apagada baja al ritmo de despierto (FOOD_DRAIN, ENE_DRAIN, JOY_DRAIN, JOY_DRAIN_HUNGRY con hambre, y las cacas
// viejas) pero sin bajar de OFFLINE_FLOOR (por encima de SLIP_AT: sin descuidos, abandono ni muerte en ausencia; y
// por encima de NEED_ALARM_AT: al encender no suena la alarma de necesidad)
#define OFFLINE_FLOOR 16
static_assert(OFFLINE_FLOOR > NEED_ALARM_AT && OFFLINE_FLOOR > SLIP_AT, "tuning.h: el suelo de ausencia queda por encima de la alarma y del descuido");
static_assert(FOOD_DRAIN_EVERY >= FOOD_DRAIN && ENE_DRAIN_EVERY >= 1 && JOY_DRAIN_EVERY >= 1 && NAP_FOOD_JOY_EVERY >= 1 && NIGHT_FOOD_JOY_EVERY >= 1,
              "tuning.h: los *_EVERY son divisores (un 0 dividiria por cero)");
#define OFFLINE_POOP_EVERY_MIN 240   // una caca cada 4 h despierto apagada
#define OFFLINE_MAX_MIN (14UL * 24 * 60)  // como mucho 2 semanas de golpe

// --------------------------------------------------------------------------------------------
// Cuidados (pet.cpp: feedFood, eatCake, caress, useItem)
// --------------------------------------------------------------------------------------------
// comida (v3.2, food.h): la baya normal es gratis y sin limite; las de colores se consiguen (tienda, botin, paseos)
#define PLAIN_BERRY_FOOD 20        // baya normal: solo comida
#define BERRY_FOOD 30              // baya de color: mas comida y algo de felicidad
#define BERRY_JOY 3
#define FAV_BERRY_FOOD 35          // la favorita de la linea (su forma base)...
#define FAV_BERRY_JOY 12
#define FAV_BERRY_BOND 2
#define FEED_COOLDOWN_MS 500UL     // pausa minima entre dos comidas seguidas en el menu del bicho
// tarta (v1.54): limitada. Llena la comida y la deja llena CAKE_SATED_MIN minutos; engorda.
#define CAKE_SATED_MIN 180
#define CAKE_JOY 12
#define CAKE_WEIGHT 12
#define CARESS_JOY 20              // mimarlo (el corazon del panel Cuidar, v2.3; v3.1: 5 -> 20)...
#define CARESS_BOND 1              // ...y vinculo como mucho cada PET_BOND_COOLDOWN_MS
#define PET_BOND_COOLDOWN_MS (15UL * 60 * 1000)
#define GOLDEN_FOOD 50             // baya dorada
#define GOLDEN_JOY 15
#define VITAMIN_TRAIN 3            // proteina / hierro / carburante: +3 de entrenamiento
#define RARE_CANDY_LEVELS 1        // Caramelo Raro: +1 nivel (la barra conserva lo que llevaba)
#define CHARM_SHINY_MULT 3         // amuleto: el siguiente huevo, x3 de probabilidad shiny
#define REVIVE_START 3             // Revivir con los que empieza una partida (y una vez al actualizar)
#define ITEM_MAX 9                 // tope de cada objeto en la mochila...
#define GOLDEN_MAX 40              // ...salvo la baya dorada...
#define BERRY_MAX 30               // ...las bayas de colores, que se venden en paquetes y caben mas
#define EGG_MAX 30                 // ...y los huevos (v4.16; antes ITEM_MAX). El unico tope: la lista de conocidos (KEGG_MAX, pet.h) los cubre
#define BERRY_PACK 5               // bayas de colores que da una compra (al precio de PRICE_BERRY)
// Bebida energetica (v3.33, drink.h): ENE al maximo y luego, en tiempo real, un rato sin bajar y otro mas lento
#define DRINK_ENE 100              // la ENE que deja al tomarla (el maximo)
#define DRINK_FULL_MIN 60          // minutos en los que la ENE no baja nada
#define DRINK_SLOW_MIN 120         // minutos siguientes en los que cada bajada de ENE es DRINK_SLOW_DIV veces mas lenta
#define DRINK_SLOW_DIV 3           // (el resto de la division se guarda: -1 cada 2 min acaba siendo -1 cada 6)
#define ENERGY_DRINK_MAX 30        // tope en la mochila (se vende en paquetes, como las bayas de colores)
#define ENERGY_DRINK_PACK 3        // bebidas que da una compra (al precio de PRICE_ENERGY_DRINK)

// --------------------------------------------------------------------------------------------
// Vinculo y racha
// --------------------------------------------------------------------------------------------
// El vinculo maximo (100) debe costar 5-8 dias: 10 al dia por cuidados (tope de addBond) + 4 del primer
// cuidado del dia = 14, el dia 8 cuidandolo al maximo.
#define BOND_DAY_CAP 10            // tope diario de addBond
#define BOND_CARE_DAY 4            // primer cuidado del dia, fuera del tope
// la racha y el vinculo mejoran huevos y shinies: careBonus = min(racha, CAP) / STREAK_DIV + vinculo / BOND_DIV
// (0..14 con los valores de hoy)
#define CARE_BONUS_STREAK_CAP 30
#define CARE_BONUS_STREAK_DIV 3
#define CARE_BONUS_BOND_DIV 25

// --------------------------------------------------------------------------------------------
// Huevos: eclosion, rareza, shiny, genes
// --------------------------------------------------------------------------------------------
#define EGG_HATCH_MIN 120              // el huevo del patio eclosiona a las 2 h de tiempo real
#define CAPTURE_EGG_MIN 30             // el de una captura, a los 30 min (las sacudidas, hasta la mitad: 15 min)
#define EGG_SHAKE_MIN 5                // cada sacudida le quita 5 min...
#define EGG_SHAKE_CAP 60               // ...hasta 1 h en total (lo mas rapido, 1 h); nunca mas de la mitad del suyo
#define EGG_SHAKE_COOLDOWN_MS 30000    // entre dos sacudidas que cuentan
#define STARTER_EGG_TAPS 3             // el huevo del inicial se abre con 3 toques...
#define STARTER_EGG_MIN 3              // ...o solo a los 3 min (tambien un huevo de antes de v2.0)
#define NEW_SAVE_GIFT_EGGS 1           // huevos envueltos de bienvenida al llegar al patio por primera vez
#define NEW_SAVE_LURES 1               // cebos en la mochila al empezar una partida nueva
#define EGG_MIN_STEPS 8000             // un huevo cada 8000-15000 pasos (al azar)
#define EGG_MAX_STEPS 15000
// rareza de un huevo al azar (%): raro = RARE + careBonus; legendario = LEG + careBonus / 3, y solo con
// EGG_LEG_MIN_REG especies registradas. "_BLESSED": tras una despedida. Tras una muerte, solo comunes.
#define EGG_RARE_PCT 27
#define EGG_RARE_PCT_BLESSED 45
#define EGG_LEG_PCT 3
#define EGG_LEG_PCT_BLESSED 10
#define EGG_LEG_MIN_REG 25
// shiny: 1 entre (SHINY_ONE_IN - careBonus), 1 entre SHINY_ONE_IN_BLESSED tras una despedida, nunca mejor que
// 1 entre SHINY_BEST (tampoco con el amuleto)
#define SHINY_ONE_IN 48
#define SHINY_ONE_IN_BLESSED 24
#define SHINY_BEST 8
// genes del individuo: GENE_MIN..GENE_MAX % de cada stat base
#define GENE_MIN 90
#define GENE_MAX 110

// --------------------------------------------------------------------------------------------
// Evolucion y finales
// --------------------------------------------------------------------------------------------
#define EVOLVE_MIN_NEED 40             // para evolucionar, todas las necesidades a 40 o mas en ese momento
#define FAREWELL_AGE_MIN (3UL * 24 * 60)  // forma final + 3 dias: puede despedirse
#define FAREWELL_LURES 2               // v3.27: Cebos de regalo en cada despedida (con el huevo)
// abandono (v1.60): con las cuatro necesidades a cero (despierto y con la placa encendida), el vinculo se
// apaga del todo en BOND_FADE_MIN minutos (-4, -3, -3...: 10 cada 3; pet.cpp tick y dbgNeglect). Ya a cero,
// DEATH_MIN minutos mas y se muere: un dialogo ofrece un Revivir durante REVIVE_LIMIT_MIN minutos reales
// (tambien apagada). Desde el nivel DEATH_EGG_LEVEL deja un huevo de su linea con un DEATH_EGG_ODDS %.
#define BOND_FADE_MIN 30
#define DEATH_MIN 30
#define REVIVE_LIMIT_MIN 60
#define REVIVE_NEEDS 50                // revivido: las tres necesidades a 50
#define DEATH_EGG_LEVEL 50
#define DEATH_EGG_ODDS 60

// --------------------------------------------------------------------------------------------
// Pasos (Pet::addSteps, goalReward). Los premios de caminar piden al bicho despierto.
// --------------------------------------------------------------------------------------------
#define STEPS_PER_JOY 100          // +1 felicidad cada 100 pasos...
#define STEP_JOY_DAY_CAP 30        // ...como mucho +30 al dia
#define STEPS_PER_WEIGHT 1000      // -1 de peso cada 1000 pasos
#define STEPS_PER_BOND 1000        // +1 de vinculo cada 1000 (con el tope diario de addBond)
#define FIND_MIN_STEPS 800         // un hallazgo cada 800-1200 pasos premiados (al azar)...
#define FIND_MAX_STEPS 1200
#define FINDS_PER_DAY 5            // ...como mucho 5 al dia (los regalos de las metas van aparte)
// lo que se encuentra (%), suman 100
#define ODDS_GOLDEN 19              // v3.33: 28 -> 24 (para la bebida); v4.8: 24 -> 19 (para el Cebo)
#define ODDS_CAKE 17
#define ODDS_VITAMIN 26             // v3.33: 30 -> 26 (para la bebida)
#define ODDS_CHARM 10
#define ODDS_REVIVE 5
#define ODDS_COLORED 10            // v3.2: una baya de color (la tirada de cual, al azar entre las 6)
#define ODDS_EDRINK 8              // v3.33: una Bebida energetica
#define ODDS_LURE 5                // v4.8: un Cebo
static_assert(ODDS_GOLDEN + ODDS_CAKE + ODDS_VITAMIN + ODDS_CHARM + ODDS_REVIVE + ODDS_COLORED + ODDS_EDRINK + ODDS_LURE == 100,
              "los hallazgos suman 100");
// metas diarias: 3000, 6000 y 10000 pasos, cada una una vez al dia y en orden
#define STEP_GOAL_TIERS 3          // (estructura: no cambiar)
static const uint32_t STEP_GOALS[STEP_GOAL_TIERS] = { 3000, 6000, 10000 };
#define STEP_GOAL 3000             // la primera (la de la racha): = STEP_GOALS[0]
static const uint8_t STEP_GOAL_LEVELS[STEP_GOAL_TIERS] = { 1, 1, 2 };  // niveles que da cada meta
#define GOAL_JOY 10                // felicidad de la meta 1...
#define GOAL2_JOY 10               // ...de la 2, con GOAL2_BOND de vinculo fuera del tope...
#define GOAL2_BOND 2
#define GOAL3_JOY 15               // ...y de la 3 (con la medalla MARATON)
#define GOAL3_BOND 3

// --------------------------------------------------------------------------------------------
// Sacudir la placa (motion.h detecta; pet.cpp castiga)
// --------------------------------------------------------------------------------------------
#define GRUMPY_JOY 5                 // despertarlo agitando: -5 felicidad...
#define GRUMPY_COOLDOWN_MS 60000UL   // ...y otro despertar en 60 s no resta mas
#define DIZZY_SHAKES 3               // 3 sacudidas despierto en DIZZY_WINDOW_MS...
#define DIZZY_WINDOW_MS 120000UL
#define DIZZY_JOY 3                  // ...restan 3 de felicidad...
#define DIZZY_COOLDOWN_MS 600000UL   // ...como mucho cada 10 minutos

// --------------------------------------------------------------------------------------------
// Minijuegos: lo que dan (la fisica y la dificultad estan en ballgame.h, zengame.h y dashgame.h)
// --------------------------------------------------------------------------------------------
#define GAME_BOND 2                // cualquier partida terminada: vinculo
#define GAME_FOOD_COST 3           // comida que cuesta jugar (nada con tarta)...
#define GAME_FLOOR 5               // ...sin bajar de aqui (tambien la energia)
// pelota (VEL): entrenamiento = puntos / BALL_SPE_DIV (sin tope por partida); felicidad = BASE + puntos *
// PER_POINT, con la parte de los puntos hasta BALL_JOY_BONUS_MAX; energia = ENE_BASE + puntos / ENE_DIV
#define BALL_SPE_DIV 5
#define BALL_JOY_BASE 3
#define BALL_JOY_PER_POINT 1
#define BALL_JOY_BONUS_MAX 15
#define BALL_ENE_BASE 4
#define BALL_ENE_DIV 5
#define GAME_WEIGHT_DIV 2          // pelota: -puntos/2 de peso
// fuerza (FUE, v3.29): el saco que se balancea (swinggame.h) y los combos (combogame.h). Los dos pagan por
// Pet::trainStrength: FUE = puntos / su divisor, como mucho STR_GAIN_MAX por sesion
#define STR_GAIN_MAX 18            // tope de FUE por sesion (el del saco de antes)
#define STR_ENE_COST 8
#define STR_JOY 3
#define STR_TAP_REARM_MS 70        // juegos de fuerza: un toque que empieza a menos de esto de la suelta anterior se ignora (si getPoint() pierde una lectura de 20 ms en un solo toque, la siguiente parecia un toque nuevo: fallo falso)
#define STR_HEART_GAIN 5           // con al menos esta FUE (antes del tope de 100), corazon
// saco que se balancea: tocar cuando el saco pasa por la zona que brilla delante del bicho
#define SWING_AMP_DEG 40.0f        // amplitud del vaiven (grados a cada lado)
#define SWING_PERIOD_START_MS 2000.0f  // un vaiven entero (ida y vuelta: dos pasadas) al empezar...
#define SWING_PERIOD_MIN_MS 1300.0f    // ...y lo mas rapido que llega
#define SWING_SPEED_TOP_AT 60      // puntos con los que llega a lo mas rapido (en linea recta desde 0)
#define SWING_PERFECT_PX 30        // centro del saco a esta distancia del centro de la zona (px): PERFECTO
#define SWING_GOOD_PX 70           // ...a esta: BIEN (es la mitad del ancho de la zona que se dibuja); mas lejos: fallo
#define SWING_PTS_PERFECT 3
#define SWING_PTS_GOOD 2
#define SWING_COMBO_FROM 5         // desde el 5.o acierto seguido, cada acierto suma...
#define SWING_COMBO_BONUS 1        // ...esto de mas
#define SWING_LIVES 3              // fallos que acaban la sesion
#define SWING_MAX_PASSES 40        // pasadas por la zona como mucho (~30 s): la sesion no dura siempre
#define SWING_PTS_PER_ATK 6        // FUE = puntos / 6: ~108 (un buen jugador) llega a 18; uno normal ~55, la mitad
#define SWING_WEIGHT_DIV 25        // peso: -puntos/25
#define SWING_LATE_MAX_MS 250u     // un frame tardio cuenta como mucho esto
// combos (Simon): el bicho ensena una serie de golpes (izquierda, derecha, gancho) y hay que repetirla
#define COMBO_START_LEN 2          // golpes de la 1.a ronda; cada ronda, uno mas
#define COMBO_MAX_ROUNDS 10        // tope: la 10.a ronda (12 golpes) es la ultima
#define COMBO_PER_ATK 2            // FUE = golpes acertados / 2: el tope (36) llega en la 8.a ronda (empezando con 2 golpes)
#define COMBO_DEMO_ON_MS 520u      // la demostracion: cada golpe se ilumina esto en la 1.a ronda...
#define COMBO_DEMO_ON_STEP_MS 30u  // ...esto menos en cada ronda...
#define COMBO_DEMO_ON_MIN_MS 280u  // ...hasta aqui
#define COMBO_DEMO_GAP_MS 180u     // apagado entre dos golpes de la demostracion
#define COMBO_ROUND_PAUSE_MS 900u  // "Mira!" antes de cada demostracion
#define COMBO_LIVES 2              // fallos (golpe equivocado o tiempo) que acaban la sesion; el 1.o repite la ronda
#define COMBO_FAIL_MS 600u         // la cruz roja se ve esto y la entrada se ignora
#define COMBO_INPUT_MS 3000u       // tiempo para cada golpe del jugador; si pasa, se acaba
#define COMBO_WEIGHT_DIV 8         // peso: -golpes/8
// defensa (DEF, v4.11): los dos juegos (la cascada y el bloqueo) pagan una sola cifra de DEF, con este tope por sesion
// (el mismo que los de FUE)
#define DEF_GAIN_MAX 18            // tope de DEF por sesion
// cascada (DEF): solo paga la sesion entera. v4.11: una sola cifra, sin bonificacion aparte: el tiempo en la franja
// cuenta en decimas de segundo y, mientras la franja se mueve (desde los 30 s), cada decima vale ZEN_DRIFT_WEIGHT
#define ZEN_SESSION_MS 45000u      // lo que dura (sin la intro de 1,5 s)
#define ZEN_TENTHS_PER_DEF 30      // DEF = (decimas quietas + decimas moviendose * PESO) / 30, tope DEF_GAIN_MAX: la
                                   // sesion perfecta suma 300 + 150 * 2 = 600 (20), el tope llega con 540 (90 %)
#define ZEN_DRIFT_WEIGHT 2         // la franja en movimiento cuenta doble (los 30 s quietos solos dan 10)
#define ZEN_ENE_COST 5
#define ZEN_FOOD_COST 2
#define ZEN_JOY 3
// bloqueo (DEF, v4.11, guardgame.h): disparos desde el borde hacia el bicho por sectores (4 -> 6 -> 8); tocar el
// sector levanta el escudo ahi. Bloquear en la ultima ventana antes del impacto es PERFECTO, antes BIEN
#define GUARD_LIVES 3              // disparos que llegan al bicho y acaban la sesion
#define GUARD_MAX_SHOTS 40         // disparos por sesion
#define GUARD_FIRST_SPAWN_MS 1500u // el primer aviso llega tras esto (la pista se lee antes)
#define GUARD_SECTORS_6_AT 12      // desde el disparo 12 (contando desde 0), 6 sectores...
#define GUARD_SECTORS_8_AT 26      // ...y desde el 26, 8 (antes, 4)
#define GUARD_FLIGHT_START_MS 1720u  // del borde hasta que el CENTRO del disparo llega al anillo del escudo al empezar...
#define GUARD_FLIGHT_MIN_MS 810u     // ...y lo mas rapido (v4.12: el impacto, con el centro en el anillo y no el borde: 8 px
                                     // mas de camino a la misma velocidad, eran 1600 / 750)
#define GUARD_GAP_START_MS 1400u     // entre dos disparos al empezar...
#define GUARD_GAP_MIN_MS 600u        // ...y lo mas juntos
#define GUARD_SPEED_TOP_AT 30      // disparo en el que vuelo y hueco llegan a su minimo (en linea recta)
#define GUARD_DOUBLE_FROM 20       // desde este disparo, algunos vienen de dos en dos...
#define GUARD_DOUBLE_PCT 25        // ...con esta probabilidad (%), nunca del mismo sector...
#define GUARD_DOUBLE_STAGGER_MS 250u  // ...y el segundo, esto despues
#define GUARD_WARN_MS 250u         // el borde parpadea esto antes de que salga el disparo
#define GUARD_SECTOR_PAUSE_MS 700u // v4.12: al pasar a 6 u 8 sectores, primero se resuelven los disparos en el aire; despues
                                   // una pausa sin disparos (ni vidas ni combo en juego, los toques no cuentan)...
#define GUARD_SECTOR_ANIM_MS 300u  // ...cuyo principio anima las rayas nuevas de los sectores
#define GUARD_SHIELD_MS 350u       // el escudo esta levantado esto tras el toque
#define GUARD_PERFECT_MS 120u      // levantado a menos de esto del impacto: PERFECTO
#define GUARD_PTS_PERFECT 3
#define GUARD_PTS_GOOD 2
#define GUARD_COMBO_FROM 5         // desde el 5.o bloqueo seguido, cada uno suma...
#define GUARD_COMBO_BONUS 1        // ...esto de mas
#define GUARD_PTS_PER_DEF 6        // DEF = puntos / 6, tope DEF_GAIN_MAX: 108 puntos (32 bloqueos con combo) llegan a 18;
                                   // una sesion normal (~22 bloqueos, ~5 perfectos) ~55 puntos, 9
#define GUARD_ENE_COST 5           // como la cascada
#define GUARD_FOOD_COST 2
#define GUARD_JOY 3                // solo con puntos (como los juegos de FUE)
#define GUARD_HEART_GAIN 5         // con al menos esta DEF (antes del tope de 100), corazon
#define GUARD_LATE_MAX_MS 250u     // un frame tardio cuenta como mucho esto
// trineo (VEL)
#define DASH_LIVES 3               // golpes que acaban la carrera
#define DASH_GAIN_NUM 3            // VEL = filas * NUM / DEN: 3/8 -> 40 filas = 15...
#define DASH_GAIN_DEN 8
#define DASH_GAIN_MAX 20           // ...con tope 20 (desde 54 filas)
#define DASH_WEIGHT_DIV 8          // peso: -filas/8
#define DASH_ENE_COST 8
#define DASH_JOY_BASE 3            // felicidad = BASE + min(filas, ROWS_MAX) * PER_ROW
#define DASH_JOY_PER_ROW 1
#define DASH_JOY_ROWS_MAX 15

// --------------------------------------------------------------------------------------------
// Combate (battle.h) y estadios (pet.cpp stageDone). Los estadios en si: stage.h, STAGES.
// --------------------------------------------------------------------------------------------
#define BATTLE_LEVEL_CAP 100   // nivel que entra en las cuentas (coincide con LEVEL_MAX)
#define ATK_POWER 40           // potencia de un ataque normal
#define SPECIAL_POWER_PCT 130  // el especial: +30 %
#define SPECIAL_TAPS 5         // toques para cargarlo
#define SPECIAL_COOLDOWN 2     // ataques normales propios antes de volver a cargar
#define HIT_MIN_PCT 2          // cada golpe, entre el 2 y el 60 % de la vida maxima del rival...
#define HIT_MAX_PCT 60
#define SPECIAL_MAX_PCT 70     // ...o el 70 % si es especial: un KO pide al menos 2 golpes
#define CRIT_ONE_IN 16         // golpe critico (x1,5)
#define SUDDEN_DEATH_AT 20     // desde el ataque 21 (index 20) de un combate de fase: sin DEF y con retroceso
#define RECOIL_PCT 10          // retroceso: % de la vida maxima del propio atacante (minimo 1)
#define MAX_ATTACKS 15         // tope fuera de las fases: luego gana quien conserve mas % de vida
#define ATTACK_MS 1300         // tiempo por ataque en pantalla
#define PRACTICE_AI_TAPS 2     // el jefe de un estadio "toca" 2 veces por ataque suyo
#define PRACTICE_JOY 3                 // felicidad del final de un estadio...
#define PRACTICE_EVERY_MS 3600000UL    // ...como mucho una vez por hora
// premio del jefe, una vez al dia por estadio: a cada bicho del equipo
#define STAGE_GROW_MIN 60              // minutos de crecimiento
#define STAGE_BOND 5                   // vinculo, fuera del tope diario
// backlog #7: los gimnasios expertos (stage.h, HARD_STAGES): 3 esbirros + el jefe. Su premio, una vez al dia por
// gimnasio experto, como el de los normales pero algo mas rico
#define HARD_GROW_MIN 90               // minutos de crecimiento a cada bicho del equipo
#define HARD_BOND 5                    // vinculo, fuera del tope diario
#define HARD_LOOT_N 2                  // objetos del jefe, cada uno tirado en la tabla BDROP_*
static const uint8_t HARD_AI_TAPS_M[3] = { 1, 1, 2 };  // toques al medidor de cada esbirro (el jefe: PRACTICE_AI_TAPS)
// el objeto del jefe (%), suman 100
#define BDROP_CAKE 16              // v4.8: 19 -> 16 (para el Cebo)
#define BDROP_GOLDEN 18
#define BDROP_VITAMIN 17           // v4.8: 19 -> 17 (para el Cebo)
#define BDROP_RARECANDY 7
#define BDROP_CHARM 4
#define BDROP_REVIVE 5
#define BDROP_EGG 3
#define BDROP_BALL 7
#define BDROP_COLORED 8            // v3.2: una baya de color al azar
#define BDROP_LURE 15              // v3.14: el Cebo (jefe, viajes y, desde v4.8, salvajes y hallazgos; no se vende); v4.8: 10 -> 15
static_assert(BDROP_CAKE + BDROP_GOLDEN + BDROP_VITAMIN + BDROP_RARECANDY + BDROP_CHARM + BDROP_REVIVE + BDROP_EGG +
                      BDROP_BALL + BDROP_COLORED + BDROP_LURE == 100,
              "el botin suma 100");

// --------------------------------------------------------------------------------------------
// Encuentros salvajes (encounter.h, pet.cpp encCheck / encounterDone). Probabilidades en tantos por mil.
// --------------------------------------------------------------------------------------------
#define ENC_BASE_PERMIL 600       // la tirada base del dia: 60 %
#define ENC_WALK_TIERS 5          // v3.11: tiradas de pasear, una por cada umbral de pasos del dia...
static const uint16_t ENC_WALK_AT[ENC_WALK_TIERS] = { 2000, 4000, 6000, 8000, 10000 };  // v4.8: 5 umbrales
#define ENC_WALK_PERMIL 700       // ...cada una al 70 % (v4.8: 50 -> 70)
#define ENC_TRAVEL_PERMIL_H 30    // cada viaje: 3 % por hora
#define ENC_FIRST_MIN (9 * 60)    // la hora de la tirada base: de las 9:00...
#define ENC_LAST_MIN (20 * 60)    // ...a las 20:00
#define ENC_LIFETIME_MIN 360      // 6 h en el patio
#define ENC_EXCL_PCT 5            // legado (v4.19: sustituido por ENC_FOSSIL_PCT / ENC_PSEUDO_PCT / ENC_LEGEND_PCT)
// v4.19: probabilidad (%) de que un encuentro salvaje natural salga de cada grupo especial (si esta desbloqueado)
#define ENC_FOSSIL_PCT 4          // fosiles (5): desbloqueados al reunir SHARD_FORGE_N Fragmentos Fosil
#define ENC_PSEUDO_PCT 4          // pseudo-legendarios (4): desbloqueados al vencer el Gimnasio Dragon (fase 8)
#define ENC_LEGEND_PCT 2          // legendarios (5/11/21 segun nivel): desbloqueados por recuerdos + medallas
// peso de cada exclusiva dentro del legado ENC_EXCL (ya no se usa en el sorteo nuevo; se deja por compatibilidad)
#define ENC_EXCL_W_COMMON 24
#define ENC_EXCL_W_MEW 4
#define ENC_EXCL_W_LEGEND 2
// v4.19: influencia del mapa del patio en los encuentros normales (%): 80 % del tipo del mapa en encuentros
// naturales, 100 % al usar un Cebo normal (el suelo liso, mapa 0, sigue uniforme)
#define ENC_MAP_MATCH_PCT 80
#define ENC_LURE_MAP_MATCH_PCT 100
#define ENC_MAP_WEIGHT 3          // legado (v4.19: sustituido por ENC_MAP_MATCH_PCT / ENC_LURE_MAP_MATCH_PCT)
// v4.19: desbloqueos y cebos especiales
#define SHARD_FORGE_N 5           // Fragmentos Fosil necesarios para forjar 1 Cebo Fosil (y desbloquear fosiles)
#define SHARD_WALK_PCT 15         // % de encontrar 1 Fragmento Fosil extra con cada hallazgo al caminar
#define PSEUDO_GYM_IDX 7          // Gimnasio Dragon (fase normal 8, indice 0..7): desbloquea pseudo-legendarios
#define LEG_T1_SOUV 15            // Legendarios gen 1 (5): recuerdos y medallas normales
#define LEG_T1_BADGES 4
#define LEG_T2_SOUV 25            // Legendarios gen 2 (6): recuerdos y medallas normales
#define LEG_T2_BADGES 8
#define LEG_T3_SOUV 35            // Legendarios gen 3 (10): recuerdos y medallas expertas
#define LEG_T3_HARD 4
#define DRAGON_LURE_GYM_PCT 15    // % de Cebo Dragon extra al vencer el Gimnasio Dragon o un experto (desbloqueado)
#define DRAGON_LURE_TRIP6_PCT 10  // % de Cebo Dragon extra en viajes de 6 h (desbloqueado)
#define LEGEND_LURE_HARD_PCT 10   // % de Cebo Legendario extra al vencer un gimnasio experto (T1 desbloqueado)
#define LEGEND_LURE_TRIP6_PCT 8   // % de Cebo Legendario extra en viajes de 6 h (T1 desbloqueado)
#define LEGEND_LURE_GOAL3_PCT 15  // % de Cebo Legendario extra al cumplir la meta de 10000 pasos (T1 desbloqueado)
#define ENC_LV_CENTER_NONE 10     // sin ningun estadio vencido, el nivel ronda el 10
#define ENC_LV_SPREAD 7           // nivel = centro +-SPREAD +-SPREAD +-1 (dos tiradas: casi siempre cerca)
#define ENC_LV_MIN 2
#define ENC_LV_MAX_NORMAL 80      // tope del nivel salvaje de una especie normal (y del centro)
#define ENC_LV_MAX_LEGEND 90      // tope del nivel salvaje de Mew y los legendarios de gen 2/3
#define ENC_TR_NONE_MAX 10        // sin estadios, entrenamiento 0..10
// ganar: al que peleo, crecimiento; al de casa, felicidad; con un ENC_DROP_PCT % un objeto (%, suman 100)
#define ENC_WIN_GROW_MIN 60
#define ENC_WIN_JOY 3
#define ENC_DROP_PCT 50
#define WDROP_CAKE 16               // v3.33: 25 -> 21 (para la bebida); v4.8: 21 -> 16 (para el Cebo)
#define WDROP_GOLDEN 16             // v3.33: 25 -> 21; v4.8: 21 -> 16 (para el Cebo)
#define WDROP_VITAMIN 19            // v3.33: 21 -> 19
#define WDROP_RARECANDY 8
#define WDROP_REVIVE 7
#define WDROP_CHARM 4
#define WDROP_COLORED 10           // v3.2: una baya de color al azar
#define WDROP_EDRINK 10            // v3.33: una Bebida energetica
#define WDROP_LURE 10              // v4.8: un Cebo (la tarta y la dorada 21 -> 16)
static_assert(WDROP_CAKE + WDROP_GOLDEN + WDROP_VITAMIN + WDROP_RARECANDY + WDROP_REVIVE + WDROP_CHARM + WDROP_COLORED +
                    WDROP_EDRINK + WDROP_LURE ==
                100,
              "lo que suelta un salvaje suma 100");
#define BALL_START 3              // Poke Balls de una partida nueva (y una vez al actualizar)

// --------------------------------------------------------------------------------------------
// Monedas (economy.h)
// --------------------------------------------------------------------------------------------
#define COIN_MAX 9999             // tope de la cartera
// minijuegos: 0 si no se gano nada; si no, ECO_GAME_MIN + metrica / su divisor, como mucho ECO_GAME_MAX
#define ECO_GAME_MIN 3
#define ECO_GAME_MAX 8
#define ECO_DIV_BALL 10           // pelota: +1 cada 10 puntos (50 puntos -> 8)
#define ECO_DIV_SWING 15          // saco que se balancea: +1 cada 15 puntos (54 -> 6, 75 o mas -> 8)
#define ECO_DIV_COMBO 5           // combos: +1 cada 5 golpes (18 -> 6, 25 o mas -> 8)
#define ECO_DIV_SLED 10           // trineo: +1 cada 10 filas (50 -> 8)
#define ECO_DIV_ZEN 3             // cascada: +1 cada 3 puntos de DEF (v4.11: tope 18; 15 o mas -> 8)
#define ECO_DIV_GUARD 15          // bloqueo: +1 cada 15 puntos (como el saco: 54 -> 6, 75 o mas -> 8)
#define ECO_STAGE_FIRST 50        // vencer un estadio la primera vez (fuera del tope diario)
#define ECO_STAGE_REPEAT 10       // repetirlo, una vez por estadio y dia (dentro del tope)
#define ECO_HARD_FIRST 100        // backlog #7: un gimnasio experto la primera vez (fuera del tope diario)
#define ECO_HARD_REPEAT 20        // repetirlo, una vez por gimnasio experto y dia (dentro del tope)
#define ECO_GOAL_TIERS 3          // (estructura: = STEP_GOAL_TIERS)
// v4.8: 1 moneda por cada STEP_COIN_EVERY pasos, contando solo los primeros STEP_COIN_MAX_STEPS de cada dia (fuera del tope diario)
#define STEP_COIN_EVERY 20
#define STEP_COIN_MAX_STEPS 10000
static const uint8_t ECO_GOAL_COINS[ECO_GOAL_TIERS] = { 10, 20, 40 };  // metas de pasos, fuera del tope
#define ECO_DAILY_CAP 150         // tope diario de minijuegos y estadios repetidos
// precios de la tienda (0 = no se vende)
#define PRICE_GOLDEN 30
#define PRICE_PROTEIN 60
#define PRICE_IRON 60
#define PRICE_CARBOS 60
#define PRICE_RARECANDY 150
#define PRICE_CAKE 40
#define PRICE_REVIVE 80
#define PRICE_BALL 100
#define PRICE_BERRY 25            // v3.2: cada compra de baya de color (paquete de BERRY_PACK)
#define PRICE_ENERGY_DRINK 50     // v3.33: cada compra de Bebida energetica (paquete de ENERGY_DRINK_PACK)
// mapas del patio 1..9 (prado, cantera, bosque, playa, ruinas, volcan, central, torre del cielo, distrito
// toxico): el prado es gratis y de salida
#define YARD_MAPS 18              // (estructura: los .bin de la SD; 18 cabe en "ybgO2", u32)
static const uint16_t ECO_MAP_PRICE[] = { 0,   150, 150, 200, 250, 250, 300, 350, 400,
                                          400, 400, 400, 400, 400, 800, 400, 400, 400 };  // mapa 15 (Santuario Dragon): 800
static_assert(sizeof(ECO_MAP_PRICE) / sizeof(ECO_MAP_PRICE[0]) == YARD_MAPS, "ECO_MAP_PRICE: un precio por mapa");

// --------------------------------------------------------------------------------------------
// Mejoras de casa (v3.20, docs/HOME_AND_PALS.md, tarea HOME): camas, gimnasio y juguete, 3 niveles cada una.
// Se compran una vez y son del jugador. Los arrays por nivel van de 0 (sin comprar) a UPG_TIERS.
// --------------------------------------------------------------------------------------------
// UPG_TIERS (niveles por linea) dimensiona "upg": vive en upg_tiers.h, fuera de este fichero
// precio de cada nivel [linea][nivel - 1]: camas, gimnasio, juguete (~una semana de monedas por nivel)
static const uint16_t UPG_PRICE[3][UPG_TIERS] = { { 600, 1000, 1500 }, { 800, 1200, 1800 }, { 500, 800, 1200 } };
// espacios extra de la caja (v4.20, box.h): se empieza con 4 huecos (BOX_START_SLOTS) y se compran hasta 26 mas
// (hasta BOX_SLOTS = 30, en 5 paginas de 6). Cada uno tiene su precio y el gimnasio que hay que vencer antes
// (0xFF = disponible desde el principio; 0-7 = gimnasio normal 1-8; 8-15 = gimnasio experto 1-8)
#define BOX_REQ_NONE 0xFF
static const uint16_t BOX_SLOT_PRICE[26] = {
  400, 400, 600, 800, 800, 800, 800, 800,                  // huecos 5..12
  800, 800, 800, 800, 800, 800, 800, 800, 800,             // 13..21 (v4.42)
  800, 800, 800, 800, 800, 800, 800, 800, 800 };           // 22..30
static const uint8_t BOX_SLOT_REQ[26] = {
  BOX_REQ_NONE,  // 5.o hueco: desde el principio (400)
  BOX_REQ_NONE,  // 6.o hueco: desde el principio (400)
  3,             // 7.o hueco: tras el 4.o gimnasio normal (600)
  7,             // 8.o hueco: tras el 8.o gimnasio normal (800)
  9,             // 9.o hueco: tras el 2.o gimnasio experto (800)
  11,            // 10.o hueco: tras el 4.o gimnasio experto (800)
  13,            // 11.o hueco: tras el 6.o gimnasio experto (800)
  15,            // 12.o hueco: tras el 8.o gimnasio experto (800)
  // 13.o a 30.o (v4.42): sin requisito propio; se compran en orden, asi que van tras el 12.o (experto 8)
  BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE,
  BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE, BOX_REQ_NONE,
};
// camas (FR-HOME.1): ENE por minuto dormido y JOY de buenos dias tras una noche entera
static const uint8_t BED_ENE_GAIN[UPG_TIERS + 1] = { SLEEP_ENE_GAIN, 7, 8, 10 };
static const uint8_t BED_MORNING_JOY[UPG_TIERS + 1] = { 0, 5, 10, 15 };
#define BED_MORNING_MIN_SLEEP 360 // minutos dormidos de noche para el bonus (lo despierta el de las 9:00)
#define BED_WALK_MAX_MS 4000      // el paseo hasta la cama (solo se ve): si tarda mas, aparece en ella
// gimnasio (FR-HOME.2): +1 de entrenamiento (el mas bajo) cada N minutos despierto con todo >= GYM_NEED_MIN
static const uint8_t GYM_EVERY_MIN[UPG_TIERS + 1] = { 0, 60, 45, 30 };
static const uint8_t GYM_CAP[UPG_TIERS + 1] = { 0, 25, 40, 60 };      // techo: no sube mas alla solo
static const uint8_t GYM_DAY_MAX[UPG_TIERS + 1] = { 0, 4, 6, 8 };     // puntos al dia por bicho
#define GYM_ENE_COST 3            // ENE por cada punto (dropTo, suelo GAME_FLOOR)
#define GYM_NEED_MIN 40           // las tres necesidades al menos asi para entrenar
// juguete (FR-HOME.3): juega solo de vez en cuando si le falta alegria
#define TOY_JOY_BELOW 70          // solo si JOY < 70
#define TOY_PLAY_CHANCE 2         // % por minuto despierto
static const uint8_t TOY_JOY[UPG_TIERS + 1] = { 0, 3, 4, 5 };
static const uint8_t TOY_DAY_MAX[UPG_TIERS + 1] = { 0, 3, 5, 7 };      // veces al dia por bicho
// lo que se ve en el patio (solo con el patio en pantalla; la logica ya lo aplico)
#define HOME_WORKOUT_MS 3000      // el ejercicio junto al gimnasio (su gesto, en bucle)
#define HOME_TOY_PLAY_MS 3000     // el juego junto al juguete
#define HOME_MORNING_MIN_MS 1500  // el estiron de buenos dias al salir de la cama, como poco
#define HOME_VISIT_WAIT_MS 8000   // si el gimnasio o el juguete estan ocupados por el otro, espera hasta esto

// --------------------------------------------------------------------------------------------
// Usar los muebles a mano (furn_use.h): tocar el juguete o el gimnasio en el patio, elegir al bicho y lo usa.
// --------------------------------------------------------------------------------------------
// juguete tocado: JOY por nivel de juguete (0 = sin juguete) y luego una espera por bicho (sin tope diario)
static const uint8_t TOY_TAP_JOY[UPG_TIERS + 1] = { 0, 10, 15, 20 };
#define TOY_TAP_WAIT_MIN 10       // min entre dos juegos tocados del mismo bicho (solo RAM)
// sesion de gimnasio: 1, 2 o 3 h de tiempo real; cada GYM_SESSION_EVERY_MIN, +1 a CADA entrenamiento (ATK, DEF,
// SPD) aun bajo GYM_CAP[nivel] (hasta 3 puntos por toque). Cuesta GYM_SESSION_ENE por hora (un cobro por toque),
// repartido exacto entre los toques de cada hora. Sin
// el tope diario GYM_DAY_MAX; mientras dura, el gimnasio solo de ese bicho no cuenta
static const uint8_t GYM_SESSION_HOURS[3] = { 1, 2, 3 };
#define GYM_SESSION_EVERY_MIN 10  // min entre dos puntos (divide a 60)
#define GYM_SESSION_ENE 8         // ENE por hora de sesion; para empezar hay que tener al menos esto
#define GYM_SESSION_ENE_FLOOR GAME_FLOOR  // un toque que dejaria la ENE por debajo de esto acaba la sesion
#define GYM_SESSION_LOOP_MS 60000 // el ejercicio en bucle junto al gimnasio, de una vez (se repite mientras dure)
#define FURN_TOAST_MS 2600        // el aviso del patio (no puede, ya jugo, lo que entreno)

// --------------------------------------------------------------------------------------------
// Los dos bichos juntos (v3.22, docs/HOME_AND_PALS.md, tarea PALS): escenas solas en el patio, solo con el patio
// en pantalla. Las riñas nunca cambian nada del bicho.
// --------------------------------------------------------------------------------------------
#define PAL_GREET_DIST 90         // px: a esta distancia se saludan (pies a pies)
#define PAL_GREET_COOLDOWN_S 180  // s entre dos saludos de la pareja
#define PAL_SCENE_GAP_MIN_S 720   // s de patio en pantalla entre dos escenas de juego (al azar entre min y max:
#define PAL_SCENE_GAP_MAX_S 1680  //   ~3 por hora)
#define PAL_PLAY_JOY 3            // JOY a cada uno tras una escena de juego
#define PAL_PLAY_PAY_DAY 4        // escenas que pagan al dia por bicho (las demas se ven igual, sin premio)
#define PAL_CHEER_BELOW 25        // animar: el triste tiene JOY < esto
#define PAL_CHEER_FROM 50         //   y el contento JOY >= esto
#define PAL_CHEER_JOY 8           // JOY para el triste
#define PAL_CHEER_DAY 2           // veces que paga al dia por bicho
#define PAL_BIG_LEVEL_GAP 20      // "grande y pequeno": una etapa de evolucion mas, o esta diferencia de nivel
#define PAL_SQUABBLE_GAP_S 3600   // s de patio en pantalla entre dos riñas (como mucho 1 por hora)
#define PAL_MAKEUP_S 3            // s hasta el corazon de las paces tras una riña
// lo que se ve (pals.h): duraciones y distancias de cada escena
#define PAL_REST_S 30             // s de patio tras una escena antes de otra (y del saludo)
#define PAL_GREET_MS 1500         // el saludo: quietos, mirandose, con su icono
#define PAL_APPROACH_MS 7000      // lo que puede tardar en llegar junto al otro (si no, la escena se deja sin premio)
#define PAL_NEAR_PX 30            // en una escena se acercan hasta esto (fuera de ellas, YARD_MIN_DIST 64)
#define PAL_BESIDE_PX 70          // "al lado" para empezar lo de juntos (pies a pies)
#define PAL_SIDE_PX 56            // junto al huevo o al que duerme por la tarde: no mas cerca (sin taparlo)
#define PAL_CHASE_MS 7000         // la persecucion: dos carreras, cambiando de papel a la mitad
#define PAL_CHASE_PCT 150         //   a esta velocidad (% del paseo)
#define PAL_HOP_MS 5000           // saltos a la vez
#define PAL_NUZZLE_MS 5000        // juntos: el toque de cabezas y los corazones
#define PAL_TOY_MS 6000           // pasarse el juguete, por turnos
#define PAL_ESCORT_MS 8000        // el grande acompana al pequeno, despacio
#define PAL_ESCORT_PCT 60         //   a esta velocidad (% del paseo)
#define PAL_CHEER_MS 5000         // animar: el carino junto al triste
#define PAL_EGGSIT_MS 6000        // sentado junto al huevo
#define PAL_SIT_MS 9000           // sentado junto al que duerme por la tarde
#define PAL_TUG_MS 2000           // el tira y afloja del juguete (rina)
#define PAL_TURN_MS 2000          //   y despues, el turno de cada uno
#define PAL_BUMP_MS 1500          // la nube gris del que despertaron de la siesta (sigue dormido)
#define PAL_ROLL_EVERY_S 45       // con camas y los dos dormidos: cada tanto uno se gira hacia el otro
#define PAL_ROLL_MS 2400
#define PAL_ROLL_PX 10
#define PAL_RETRY_S 60            // s de patio hasta volver a probar la escena de la hora o la riña si no pudo empezar
// los detalles de cada escena (lo que se ve, en ms y px)
#define PAL_HOLD_MS 1000          // quieto mientras la escena lo lleva o espera al otro (se renueva)
#define PAL_RELEASE_MS 600        // quieto un momento al soltarlo
#define PAL_SETTLE_MS 500         // lo que la pose dura de mas sobre su fase (que no acabe antes)
#define PAL_CLOSE_PX 26           // "al lado": no mas cerca que esto (pies a pies)
#define PAL_FOLLOW_MS 600         // el que sigue re-apunta a donde esta el que guia cada tanto
#define PAL_CHASE_DELAY_MS 400    // el que persigue sale un poco despues...
#define PAL_ESCORT_DELAY_MS 200   //   ...y el que acompana
#define PAL_CHASE_FOLLOW_PX 40    // lo cerca que va el que persigue...
#define PAL_ESCORT_FOLLOW_PX 48   //   ...y el que acompana
#define PAL_CHASE_CELLS_MIN 4     // cada carrera de la persecucion, a 4-8 celdas
#define PAL_CHASE_CELLS_MAX 8
#define PAL_ESCORT_CELLS_MIN 3    // la del paseo, a 3-5
#define PAL_ESCORT_CELLS_MAX 5
#define PAL_FLEE_PX 40            // el que corre va a donde quede al menos esto mas lejos del que lo sigue
#define PAL_TOY_SIDES_PX 60       // las dos celdas junto al juguete, separadas al menos esto...
#define PAL_TOY_REACH_PX 90       //   ...y a esto del juguete como mucho (si no llegan, la escena se deja)
#define PAL_TOY_TURN_MS 1000      // cada pase del juguete (PAL_TOY_MS / esto pases)
#define PAL_TOY_ACT_PAD_MS 300    //   y lo que el gesto dura de mas
#define PAL_TUG_PAUSE_MS 600      // tras las paces del tira y afloja, hasta los turnos
#define PAL_TOUCH_MS 1200         // el toque de cabezas (juntos, animar)...
#define PAL_HEARTS_MS 2400        //   ...y sus corazones
#define PAL_EMOTE_MS 1500         // los iconos de empezar (corazon, nota, sorpresa)
#define PAL_CUE_MS 1200           // los iconos cortos: la sorpresa de la baya, la nota de esperar, el final de una carrera
#define PAL_END_HOLD_MS 1500      // quietos, mirandose, al acabar una carrera
#define PAL_POUT_MS 2000          // enfurrunados por la baya; y quietos mientras hacen las paces
#define PAL_MAKEUP_MS 1400        // los corazones de las paces
#define PAL_MAKEUP_LEAD_MS 1600   // lo que tardan las paces desde que se acaba la baya (cabe en PAL_MAKEUP_S)
#define PAL_DOTS_MS 900           // el toque que despierta al de la siesta, y el "..." de despues
#define PAL_BERRY_DOTS_MS 1000    // el "..." cuando el otro se comio la baya
#define PAL_BERRY_HOLD_MS 2500    //   quieto mientras tanto
// peso de cada escena de juego al sortearla: persecucion, saltos, carantonas, juguete (con juguete), paseo
// (grande y pequeno)
static const uint8_t PAL_PLAY_W[5] = { 3, 2, 3, 3, 3 };
// escenas guardadas con la pantalla apagada (palsOffStep, FR-PALS.1): los relojes de juego y de rina siguen en
// tiempo real y lo que tocaba se ve al volver al patio, de una en una (solo RAM)
#define PAL_BUFFER_MAX 3          // como mucho estas en la cola (llena: se tira la mas vieja)
#define PAL_BUFFER_GAP_S 30       // s de patio a la vista entre el final de una escena y la siguiente de la cola
#define PAL_BUFFER_TRIES 3        // una de la cola que no puede empezar estas veces (cada PAL_RETRY_S) se tira
#define PAL_BUFFER_MAX_AGE_S 10800  // s de reloj (watch) que espera una en la cola; mas vieja, se tira (3 h)
#define PAL_OFF_TICK_MS 1000      // palsOffTick corre una vez por esto (lleva el dt acumulado)
// la de la cola sale tras el respiro de restAt (PAL_REST_S): un hueco mas corto no se veria
static_assert(PAL_BUFFER_GAP_S >= PAL_REST_S, "PAL_BUFFER_GAP_S must be >= PAL_REST_S (the pop waits behind restAt)");

// soltar desde la ultima pagina de la ficha (card_release.h): ms que hay que mantener el boton
#define RELEASE_HOLD_MS 2000

// --------------------------------------------------------------------------------------------
// Viajes (travel.h): 1, 3 u 6 h de tiempo real
// --------------------------------------------------------------------------------------------
#define TRV_TIERS 3               // (estructura)
static const uint16_t TRV_MIN[TRV_TIERS] = { 60, 180, 360 };         // duracion (minutos reales)
static const uint16_t TRV_COINS[TRV_TIERS] = { 100, 250, 500 };      // monedas (fuera del tope diario): 83-100 por hora de viaje
static const uint16_t TRV_GROW[TRV_TIERS] = { 30, 90, 180 };         // minutos de crecimiento
static const uint8_t TRV_ITEM_PCT[TRV_TIERS] = { 25, 50, 100 };      // probabilidad de un objeto
static const uint8_t TRV_SOUV_PCT[TRV_TIERS] = { 40, 75, 100 };      // probabilidad de un recuerdo
// v4.19: probabilidad (%) de traer un huevo del tipo del destino y de encontrar un Fragmento Fosil por duracion
static const uint8_t TRV_EGG_PCT[TRV_TIERS] = { 10, 25, 50 };
static const uint8_t TRV_SHARD_PCT[TRV_TIERS] = { 10, 20, 35 };
#define TRV_DUP_COINS 10          // un recuerdo repetido se cambia por monedas
// peso de cada objeto que puede traer (suman 100), en el orden de TRV_POOL_ID (travel.h): baya dorada, tarta,
// proteina, hierro, carburante, caramelo raro, revivir, Poke Ball, (v3.2) una baya de color (cual, al azar de la
// semilla), (v3.14) el Cebo y (v3.33) la Bebida energetica (sus 10 salen de la dorada 20 -> 13, la tarta, la baya
// de color y el Cebo 10 -> 9)
#define TRV_POOL_N 11             // (estructura)
static const uint8_t TRV_POOL_W[TRV_POOL_N] = { 10, 9, 9, 9, 9, 9, 5, 9, 9, 15, 7 };  // v4.8: el Cebo 9 -> 15 (dorada 13 -> 10, bebida 10 -> 7)
// peso (%) de recuerdo comun / poco comun / raro por duracion: 1 h sin raros; 3 h pocos; 6 h muchos
static const uint8_t TRV_RARITY_W[TRV_TIERS][3] = { { 70, 30, 0 }, { 60, 32, 8 }, { 40, 35, 25 } };

// --------------------------------------------------------------------------------------------
// Medallas del jugador (v3.4, medals.h): 21 medallas, cada una con Bronce / Plata / Oro
// --------------------------------------------------------------------------------------------
// Cada tramo paga sus monedas una sola vez (fuera del tope diario). Los umbrales van en el orden de
// MD_* de medals.h (ese orden es del guardado "pm": no se cambia aqui, solo los numeros).
static const uint16_t MEDAL_COINS[3] = { 25, 75, 200 };  // Bronce, Plata, Oro
// lo que cuenta un bicho para las medallas de bicho (cada uno, una vez)
static const uint16_t MEDAL_PET_LV[3] = { 10, 25, 50 };  // Creciendo, Veterano, Gran criador: el nivel
#define MEDAL_BOND 100            // Mejores amigos: el vinculo
#define MEDAL_FIT_LV 10           // En forma: desde este nivel...
#define MEDAL_FIT_WEIGHT 0        // ...con este peso como mucho...
#define MEDAL_FIT_MISTAKES 0      // ...y estos descuidos como mucho
static const uint32_t MEDAL_T[][3] = {
  { 2, 6, 15 },             // Creciendo: bichos que llegan al Nv.10
  { 1, 4, 10 },             // Veterano: al Nv.25
  { 1, 4, 8 },              // Gran criador: al Nv.50
  { 1, 3, 8 },              // Mejores amigos: con el vinculo a 100
  { 2, 5, 12 },             // Adulto: en una forma final
  { 1, 3, 8 },              // En forma: Nv.10, peso 0 y sin descuidos
  { 2, 6, 15 },             // Gourmet: baya favorita descubierta
  { 3, 10, 30 },            // Evolucion: evoluciones
  { 1, 3, 8 },              // Feliz adios: despedidas
  { 15, 50, 120 },          // Pokedex: especies registradas
  { 1, 3, 8 },              // Shiny: especies shiny registradas
  { 7, 30, 100 },           // Cuidado diario: la mejor racha (dias)
  { 50000, 250000, 1000000 },  // Caminante: pasos en total
  { 1, 10, 30 },            // Maraton: dias de 10000 pasos
  { 3, 6, 8 },              // Campeon: estadios vencidos
  { 3, 15, 40 },            // Domador: salvajes vencidos
  { 1, 5, 15 },             // Cazador: capturas
  { 3, 15, 50 },            // Trotamundos: viajes completados
  { 5, 20, 45 },            // Coleccionista: recuerdos (el Oro, todos: SOUV_COUNT)
  { 10, 50, 200 },          // Companeros de juego: escenas de juego y animos vistos (v3.22; de evento)
  { 3, 6, 8 },              // Campeon experto: gimnasios expertos vencidos (backlog #7)
};

// --------------------------------------------------------------------------------------------
// Enlace entre placas (docs/LINK.md, link_proto.h, link.cpp): ESP-NOW sin router
// --------------------------------------------------------------------------------------------
#define LINK_CHANNEL 1             // canal Wi-Fi fijo que comparten las dos placas
#define LINK_HELLO_MS 500UL        // periodo de balizas de descubrimiento (2 Hz)
#define LINK_PING_MS 1000UL        // latido dentro de una sesion (1 Hz)
#define LINK_RESEND_MS 300UL       // reenvio de un mensaje con acuse si no llega ACK
#define LINK_RESEND_TRIES 10       // reintentos antes de darlo por perdido (~3 s)
#define LINK_SILENCE_MS 5000UL     // silencio del rival que cierra la sesion ("sin conexion")
#define LINK_PEER_TTL_MS 3500UL    // tiempo sin HELLO antes de sacar una placa del radar
#define LINK_INVITE_MS 10000UL     // duracion del dialogo de invitacion
#define LINK_IDLE_MS 120000UL      // el radar se cierra solo tras 2 min sin conectar
#define LINK_MIN_BATTERY 10        // % por debajo del cual no se abre Enlace (en bateria)
// citas de juego (Rama 2) y combates multijugador (Rama 3): constantes ya fijadas en docs/LINK.md
#define PLAYDATE_MS 50000UL        // duracion de la cita (45-60 s)
#define PLAYDATE_REWARD_CAP_DAY 3  // citas premiadas al dia
#define PLAYDATE_JOY 20            // felicidad al bicho de casa
#define PLAYDATE_BOND 4            // vinculo al bicho elegido
#define PLAYDATE_GROW_MIN 15       // minutos de crecimiento al bicho elegido
#define PD_EMOTE_CD_MS 400UL       // enfriamiento minimo entre emoticonos en vivo al tocar
// tabla de regalos gratis de cita de juego (%), suman 100 (ponderada a la baya favorita del bicho amigo)
#define PD_GIFT_FAV_BERRY 35       // baya de color favorita del bicho amigo
#define PD_GIFT_OTHER_BERRY 15     // otra baya de color al azar
#define PD_GIFT_CAKE 15            // tarta
#define PD_GIFT_GOLDEN 15          // baya dorada
#define PD_GIFT_VITAMIN 12         // vitamina (Proteina / Hierro / Carburante)
#define PD_GIFT_EDRINK 8           // bebida energetica
static_assert(PD_GIFT_FAV_BERRY + PD_GIFT_OTHER_BERRY + PD_GIFT_CAKE + PD_GIFT_GOLDEN + PD_GIFT_VITAMIN +
                      PD_GIFT_EDRINK == 100,
              "los regalos de cita de juego suman 100");
#define FEGG_BASE_PCT 10           // probabilidad (%) de Huevo de amistad con vinculo 0...
#define FEGG_MAX_PCT 60            // ...hasta 60 % con vinculo 100 del bicho que lo regala
#define PVP_REWARD_CAP_DAY 3       // combates multijugador premiados al dia
#define PVP_PICK_MS 6000UL         // ventana tras un KO para elegir el siguiente bicho (con 2+ vivos)
#define PVP_WIN_GROW_MIN 30        // premio ganador: crecimiento del equipo...
#define PVP_WIN_BOND 3             // ...vinculo...
#define PVP_WIN_JOY 15             // ...felicidad en casa...
#define PVP_WIN_COINS 20           // ...y monedas
#define PVP_LOSS_GROW_MIN 15       // premio perdedor
#define PVP_LOSS_BOND 1
#define PVP_LOSS_JOY 5
#define PVP_LOSS_COINS 5
