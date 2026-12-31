#include "pet.h"
#include "dex.h"
#include "audio.h"
#include "zengame.h"
#include "dashgame.h"
#include "swinggame.h"  // v3.29: los dos juegos de FUE
#include "combogame.h"
#include "guardgame.h"  // v4.11: el bloqueo (DEF)
#include "noart.h"      // v4.0: speciesHasArt(): el huevo y el salvaje no sortean lo que no se puede dibujar
#include "artset.h"     // las especies de esta placa (la 1.75C solo lleva Kanto): evoluciones, base y rareza
#include "encounter.h"  // encuentros salvajes (v2.2): tiradas del dia, nivel y especie (logica pura)

// ---------- los dos huecos de casa (v3.0) ----------

void Pet::focus(uint8_t s) {
  s &= 1;
  if (s == focusSlot) return;
  PetLife tmp = *this;  // (la parte PetLife: el bicho del foco)
  static_cast<PetLife &>(*this) = other;
  other = tmp;
  focusSlot = s;
}

Pet::FocusGuard::FocusGuard(Pet &pp, uint8_t s) : p(pp), prev(pp.focusSlot), moved(false), ok(true) {
  s &= 1;
  if (s != p.focusSlot) {
    if (p.focusDepth) {
      // reentrada: la de fuera tiene el foco puesto en otro hueco. No se mueve (sus referencias quedarian
      // cambiadas) y quien lo pidio se salta lo suyo (ok = false: nunca sobre el bicho equivocado). En el PC
      // (pruebas) es un error: se para, salvo que la prueba lo busque (focusStrict = false)
      ok = false;
      p.focusErrors++;
      Serial.printf("FOCUS: reentrada (%u -> %u) ignorada\n", p.focusSlot, s);
#ifndef ARDUINO
      if (p.focusStrict) abort();
#endif
    } else {
      p.focus(s);
      moved = true;
    }
  }
  p.focusDepth++;
}

Pet::FocusGuard::~FocusGuard() {
  p.focusDepth--;
  if (moved) p.focus(prev);
}

int8_t Pet::slotOfUid(uint32_t id) const {
  if (!id) return -1;
  for (uint8_t s = 0; s < HOME_SLOTS; s++)
    if (home(s).hatched() && home(s).uid == id) return (int8_t)s;
  return -1;
}

bool Pet::homeAsleep() const {
  bool any = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    const PetLife &l = home(s);
    if (l.isVacant()) continue;
    if (l.isEgg() || !l.sleeping) return false;
    any = true;
  }
  return any;
}

void Pet::begin() {
  if (focusSlot) focus(0);  // (un begin() con el foco movido: el guardado es por huecos)
  pmMigrated = false;
  medalNewsN = 0;
  cnHave = false;
  // v3.20: las mejoras de casa empiezan sin nada (una partida nueva; load() lee "upg" si la hay)
  memset(upgTiers, 0, sizeof(upgTiers));
  memset(upgSlots, 0, sizeof(upgSlots));
  memset(gymMin, 0, sizeof(gymMin));
  homeEvts.clear();
  upgHave = false;
  // los muebles a mano: ninguna sesion de gimnasio ni espera del juguete (load() lee "gyms" si la hay)
  memset(gymSess, 0, sizeof(gymSess));
  memset(toyTapHave, 0, sizeof(toyTapHave));
  gymsHave = false;
  // v3.33: ninguna Bebida energetica activa (load() lee "edrk" si la hay)
  memset(drinkSlots, 0, sizeof(drinkSlots));
  memset(drinkAcc, 0, sizeof(drinkAcc));
  drinkHave = false;
  linkDayInit(linkDay);
  unlocks = 0;
  unlockNewsMask = 0;
  shardForgedNews = false;
  boxCap = BOX_START_SLOTS;
  boxEggStuck = 0;
  prefs.begin("tamapoke", false);
  if (!prefs.getBool("init", false)) {
    other = vacantPetLife();  // v3.0: el segundo hueco de una partida nueva empieza vacio
    // partida nueva (o tras WIPE): su crecimiento ya es de la curva v2. "gcv" va antes
    // que "init", asi nunca se migra un contador que ya es de la curva nueva
    prefs.putUChar("gcv", GROW_CURVE_VER);
    prefs.putBool("init", true);
    items[IT_REVIVE] = REVIVE_START;  // v1.59: una partida nueva trae 3 Revivir (newEgg guarda la mochila)
    items[IT_BALL] = BALL_START;      // v2.2: y 3 Poke Balls
    pmClear(pm);                      // v3.4: sin medallas que contar (newEgg escribe "pm")
    pmReady = true;
    newEgg();
    prefs.putBool("rvg", true);       // despues: un corte antes deja la partida sin "rvg" y los da load()
    prefs.putBool("ballg", true);
  } else {
    load();
    migrateGrowthCurve();  // los contadores de la curva v1 (3 h) pasan a la nueva (2 h)
  }
  boxBoot();  // la caja (v1.37)
  // un viaje cuyo bicho ya no esta en su hueco (BOXCLR con la placa apagada, hueco danado): se cancela
  if (trvSlot != TRV_NONE && (trvSlot >= BOX_SLOTS || !boxIsPet(trvSlot) || boxRec[trvSlot].uid != trvUid))
    travelCancel();
  // guardado anterior a la caja: el bicho de ahora recibe su identidad (FR-BOX.11)
  if (dying && (isEgg() || vacant)) dying = false;  // v1.60: solo se muere un bicho nacido
  if (other.dying && other.isEgg()) other.dying = false;
  if (!isEgg() && !uid) {
    uid = newUid();
    prefs.putUInt("uid", uid);
  }
  // v1.40: la casa vacia con huevos en la mochila es un estado normal ("Dejar casa vacia" al soltar):
  // ya no se saca uno al arrancar. La casa vacia lo ofrece con su boton.
  // v3.4: sin "pm" (la partida de antes, o danado), las medallas del jugador se cuentan ahora. Despues de
  // boxBoot (la caja ya esta en su sitio) y del uid
  if (!pmReady) medalsMigrate();
  checkUnlocks();  // v4.19: partidas veteranas que ya cumplen hitos reciben sus desbloqueos y cebos
  lastTick = millis();
}

// lo comun de empezar con un huevo y de quedarse con la casa vacia: nadie, a cero
void Pet::resetHome() {
  ceremony = CER_NONE;
  neglectMin = deathMin = dyingMin = 0;
  dying = false;
  deathEgg = 0;
  poopMask = 0;
  weight = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  uid = 0;  // un huevo aun no es nadie: el uid se sortea al nacer
  fullness = 80;
  joy = 80;
  energy = 80;
  hygiene = 100;
  poops = 0;
  ageMinutes = 0;
  growMin = 0;
  careMistakes = 0;
  mistakeCooldown = 0;
  sleeping = false;
  counted = 0;  // v3.4
  wokeUp();
}

void Pet::newEgg(bool saveNow, int16_t heir, int8_t shinyForce, uint8_t origin) {
  resetHome();
  vacant = false;
  if (eggHeldFlag) {
    // el huevo que espero en la incubadora mientras otro bicho estaba despierto (caja,
    // FR-BOX.5): vuelve tal cual, con su especie, su tirada shiny y sus grietas. Asi guardar y
    // despertar no vuelven a tirar huevos: cada uno se tira una vez, y el amuleto con el.
    eggHeldFlag = false;
    starterPick = false;
  } else {
    eggTarget = pickEggSpecies();  // especie oculta segun rareza y pokedex
    if (heir > 0) eggTarget = heir;  // el huevo que deja al morir (v1.60): despues del sorteo, como FR-3.15
    starterPick = (registeredCount() == 0);  // primera partida: el jugador elige inicial
    // amuleto shiny de la mochila: lo gasta este huevo. No el inicial, ni
    // pickEggSpecies(), que tambien usa la simulacion de tiradas (comando EGGS).
    // v2.2: el huevo de una captura ya trae su tirada (la del salvaje) y no gasta el amuleto
    bool charm = items[IT_CHARM] && !starterPick && shinyForce < 0;
    if (charm) items[IT_CHARM] = 0;
    eggShiny = (random(shinyOdds(charm)) == 0);
    if (shinyForce >= 0) eggShiny = shinyForce > 0;
    // v4.14: de donde viene (captura: su temporizador corto; heredero: se sabe que es aunque vuelva a la mochila)
    if (!origin) origin = shinyForce >= 0 ? EGO_CAP : heir > 0 ? EGO_HEIR : 0;
    eggCap = eggOriginShort(origin);
    eggHeir = origin == EGO_HEIR;
    eggTaps = 0;
    eggPlaced = 0;
    eggSaved = 0;
  }
  // Y3: el huevo se pone en el patio (el inicial no: se abre con 3 toques). El que vuelve de la
  // incubadora sigue con su hora: la incubadora tambien incuba
  if (timedEggs && !starterPick && !eggPlaced) placeEgg();
  persist(saveNow);
}

void Pet::placeEgg() {
  eggPlaced = lastSeenEpoch >= EGG_EPOCH_MIN ? lastSeenEpoch : EGG_NO_CLOCK;
  eggShakeHave = false;
}

void Pet::eggClockStamp() {
  if (eggPlaced && !eggClockKnown(eggPlaced) && lastSeenEpoch >= EGG_EPOCH_MIN) {
    eggPlaced = lastSeenEpoch;
    pendingSave = true;
  }
}

void Pet::dbgEggElapsed(uint32_t min) {
  if (!isEgg() || vacant || starterPick) return;
  if (!eggPlaced) placeEgg();
  if (lastSeenEpoch >= EGG_EPOCH_MIN) eggPlaced = eggPlacedFor(lastSeenEpoch, min);
  pendingSave = true;
}

void Pet::dbgEggSpecies(int16_t dex) {
  if (isEgg() && !vacant && dex >= 1 && dex <= DEX_COUNT) eggTarget = dex;
}

void Pet::hatchNow() {
  if (!isEgg() || vacant || starterPick || busyEnding()) return;
  hatch();
}

// Guardar en la caja deja la casa libre. Huevos limitados (v1.39): vuelve el que esperaba en la
// incubadora; si no, la casa se queda vacia (v4.16: ya no sale uno de la mochila).
void Pet::freeHome() {
  // v1.55: sin bicho no hay quien los abra, y un huevo envuelto cuenta para la casa. v3.0: solo si en el
  // otro hueco tampoco queda nadie (si no, los abre el)
  if (!other.hatched()) unwrapGifts();
  // v4.16 (decision del usuario, 2026-12-06): ya no saca un huevo de la mochila. Solo vuelve el que esperaba en la
  // incubadora; si no, el hueco se queda vacio y su boton "Abrir un huevo (N)" deja elegir cual (el selector)
  if (eggHeldFlag) newEgg();
  else vacate();
}

// un huevo de la mochila pasa a casa (v2.2; v4.14: el que se elige). pick: un indice de la lista de conocidos (con
// su especie, su tirada shiny y su origen), EGG_PICK_MYSTERY (uno sin conocer: se sortea ahora, con el amuleto) o
// EGG_PICK_FIRST (lo de siempre, freeHome: el primero conocido, si no uno misterioso). Uno que no hay: false
bool Pet::bagEggOut(bool saveNow, int8_t pick) {
  if (!items[IT_EGG]) return false;
  kegFit();
  if (pick == EGG_PICK_FIRST) pick = kegN ? 0 : EGG_PICK_MYSTERY;
  if (pick == EGG_PICK_MYSTERY) {
    if (!mysteryEggs()) return false;
    items[IT_EGG]--;  // (la lista no cambia: "bpack" sigue yendo primero)
    newEgg(saveNow);
    return true;
  }
  if (pick < 0 || pick >= (int8_t)kegN) return false;
  int16_t d = kegDex[pick];
  bool sh = kegShiny[pick];
  uint8_t o = kegOrigin[pick];
  for (uint8_t i = (uint8_t)pick + 1; i < kegN; i++) {
    kegDex[i - 1] = kegDex[i];
    kegShiny[i - 1] = kegShiny[i];
    kegOrigin[i - 1] = kegOrigin[i];
  }
  kegN--;
  items[IT_EGG]--;
  kegOut = true;  // save(): la lista antes que "bpack" (salio uno conocido)
  newEgg(saveNow, d, sh ? 1 : 0, o);
  return true;
}

// un huevo conocido a la lista (al final; al principio: el de la incubadora que vuelve a la mochila). Quien lo
// llama ya sumo el huevo a items[IT_EGG]
void Pet::kegPush(int16_t dex, bool sh, uint8_t origin, bool front) {
  if (dex < 1 || dex > DEX_COUNT || !eggOriginValid(origin)) return;
  // v4.17: la lista cubre la mochila entera (KEGG_MAX >= EGG_MAX), sin tope de capturas. Por si acaso, llena: el que
  // llega cuenta como misterioso; nunca se quita uno de la lista (el ultimo podria ser una captura shiny)
  if (kegN >= KEGG_MAX) return;
  if (front) {
    for (uint8_t i = kegN; i > 0; i--) {
      kegDex[i] = kegDex[i - 1];
      kegShiny[i] = kegShiny[i - 1];
      kegOrigin[i] = kegOrigin[i - 1];
    }
    kegDex[0] = dex;
    kegShiny[0] = sh;
    kegOrigin[0] = origin;
  } else {
    kegDex[kegN] = dex;
    kegShiny[kegN] = sh;
    kegOrigin[kegN] = origin;
  }
  kegN++;
  kegFit();
}

// el invariante de la lista: no mas conocidos que huevos en la mochila (sobran los ultimos). v4.17: sin tope de
// capturas (antes CAP_EGG_MAX: el de mas pasaba a ser misterioso)
void Pet::kegFit() {
  if (kegN > items[IT_EGG]) kegN = items[IT_EGG];
  if (kegN > KEGG_MAX) kegN = KEGG_MAX;
}

uint8_t Pet::captureEggs() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < kegN; i++) n += kegOrigin[i] == EGO_CAP;
  return n;
}

int16_t Pet::captureEggSpecies(uint8_t i) const {
  for (uint8_t k = 0; k < kegN; k++)
    if (kegOrigin[k] == EGO_CAP && i-- == 0) return kegDex[k];
  return 0;
}

bool Pet::captureEggShiny(uint8_t i) const {
  for (uint8_t k = 0; k < kegN; k++)
    if (kegOrigin[k] == EGO_CAP && i-- == 0) return kegShiny[k];
  return false;
}

// serie KEGG <dex> <cap|heir> (pruebas): un huevo conocido mas en la mochila, con el tope de siempre (EGG_MAX
// huevos; v4.17: sin tope de capturas). Su tirada shiny, como la de un huevo nuevo sin amuleto. Guarda
bool Pet::addKnownEgg(int16_t dex, uint8_t origin) {
  if (dex < 1 || dex > DEX_COUNT || !eggOriginValid(origin)) return false;
  if (items[IT_EGG] >= EGG_MAX) return false;
  kegFit();
  items[IT_EGG]++;
  kegPush(dex, random(shinyOdds(false)) == 0, origin, false);
  save();
  return true;
}

// Fin de una crianza (soltar, despedida, escapada; v1.41): ningun huevo llega solo a casa. La casa se
// queda vacia y, con huevos, ofrece su boton "Abrir un huevo (N)" (preguntarlo al soltar, como hacia
// la v1.40, era redundante con ese boton).
// - La despedida deja un huevo de premio en la mochila (con la mochila llena se pierde y lo dice).
//   Se da aqui y no al empezar: la ceremonia no se guarda, y un corte durante ella devuelve al bicho
//   con su boton de despedida.
// - El huevo que esperaba en la incubadora pasa a la mochila (se sortea de nuevo al salir); con la
//   mochila llena no cabe y vuelve a casa. save() escribe la mochila antes que "eggH": un corte
//   entre los dos deja un huevo de mas, nunca uno de menos.
// - Sin huevos y sin nadie en la caja, un huevo de regalo a la mochila: nunca se acaba sin bicho,
//   sin huevo y sin nadie a quien despertar.
void Pet::endLife(uint8_t cer) {
  int16_t heir = (cer == CER_DEATH) ? deathEgg : 0;  // antes de que resetHome lo borre
  uint8_t luresBefore = items[IT_LURE];  // v3.27: los Cebos de la despedida tambien se escriben antes que el hueco
  uint8_t eggsBefore = items[IT_EGG];  // v3.0: si un huevo pasa a la mochila, se escribe antes que el hueco
  if (cer == CER_DEATH) lastEnd = CER_DEATH;  // aqui y no al elegir: un corte a mitad vuelve al dialogo
  if (cer == CER_FAREWELL) pmBump(pm, MD_FAREWELL);  // v3.4: una despedida completa (medalla del jugador)
  // v1.55: sin bicho no hay quien los abra (un huevo envuelto evita el de regalo). v3.0: solo si en casa
  // no queda otro bicho nacido (si queda, los abre el)
  if (!other.hatched()) unwrapGifts();
  if (cer == CER_FAREWELL) {
    giveFound(IT_EGG, true);
    for (uint8_t i = 0; i < FAREWELL_LURES; i++) giveFound(IT_LURE, true);  // v3.27: dos Cebos de regalo
  }
  if (heir > 0) {
    // muerte con huevo (v1.60): el suyo va derecho a casa. El que esperaba en la incubadora, a la
    // mochila; si esta llena, se pierde y lo dice (como el premio de la despedida)
    if (eggHeldFlag) {
      eggHeldFlag = false;
      if (items[IT_EGG] < EGG_MAX) {
        items[IT_EGG]++;
        // v2.2: sigue siendo el de la captura; v4.14: o el heredero de una muerte (antes perdia la especie)
        uint8_t o = homeEggOrigin(eggTarget, eggCap, eggHeir); if (o) kegPush(eggTarget, eggShiny, o, true);
      } else {
        queueFound(IT_EGG, true, false);
      }
    }
    if (items[IT_EGG] != eggsBefore || items[IT_LURE] != luresBefore) saveBag();  // (el de la despedida no: aqui es una muerte)
    newEgg(true, heir);
    return;
  }
  if (eggHeldFlag) {
    if (items[IT_EGG] >= EGG_MAX) {
      if (items[IT_EGG] != eggsBefore || items[IT_LURE] != luresBefore) saveBag();  // (el de la despedida)
      newEgg();
      return;
    }
    items[IT_EGG]++;
    // v2.2: sigue siendo el de la captura; v4.14: o el heredero de una muerte (antes perdia la especie)
    uint8_t o = homeEggOrigin(eggTarget, eggCap, eggHeir); if (o) kegPush(eggTarget, eggShiny, o, true);
    eggHeldFlag = false;
  }
  // v3.0: el de regalo, solo si el otro hueco tambien esta vacio, no hay huevos tuyos (mochila,
  // incubadoras, envueltos) y la caja esta vacia
  if (other.isVacant() && !eggsOwned() && !giftEggs() && !boxHasAny()) giveFound(IT_EGG, true);  // v4.16: un huevo de la caja cuenta
  // el huevo que esperaba, el de la despedida o el de regalo: a la mochila en la NVS antes de que el
  // hueco quede vacio ("hm1" va antes que "bpack" en save(), y "uid" tambien): un corte, uno de mas
  if (items[IT_EGG] != eggsBefore || items[IT_LURE] != luresBefore) saveBag();
  vacate();
}

bool Pet::boxHasPets() const {
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (boxIsPet(k)) return true;
  return false;
}

bool Pet::boxHasAny() const {
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (boxSt[k] == BOX_OK) return true;
  return false;
}

bool Pet::hatchFromBag(int8_t pick) {
  if (!vacant || !items[IT_EGG] || busyEnding()) return false;
  return eggToHome(true, pick);
}

bool Pet::hatchFromBagTo(uint8_t s, int8_t pick) {
  if (!canHatchFromBagTo(s)) return false;
  kegFit();
  int8_t p = pick == EGG_PICK_FIRST ? (kegN ? 0 : EGG_PICK_MYSTERY) : pick;
  if (p == EGG_PICK_MYSTERY) {
    if (!mysteryEggs()) return false;
  } else if (p < 0 || p >= (int8_t)kegN) {
    return false;
  }
  if (!home(s).isVacant()) {
    int8_t k = boxFirstEmpty();
    if (k < 0 || !store((uint8_t)k, s)) return false;
  }
  bool ok = false;
  onSlot(s, [&] { ok = hatchFromBag(p); });
  return ok;
}

void Pet::vacate(bool saveNow) {
  resetHome();
  vacant = true;
  starterPick = false;
  eggTaps = 0;
  if (!eggHeldFlag) {  // (el de la incubadora conserva su hora)
    eggPlaced = 0;
    eggSaved = 0;
    eggCap = false;
    eggHeir = false;
  }
  persist(saveNow);
}

bool Pet::eggToHome(bool saveNow, int8_t pick) {
  if (!vacant || !items[IT_EGG]) return false;
  return bagEggOut(saveNow, pick);
}

void Pet::setBagEggs(uint8_t n) {
  items[IT_EGG] = n > EGG_MAX ? EGG_MAX : n;
  kegFit();  // v2.2: los conocidos son de los de la mochila
  save();  // v1.40: con la casa vacia se quedan en la mochila (el boton de la casa los abre)
}

// sorteo shiny del huevo, 1 entre N: 1/48 base, mejor con despedida y con
// racha/vinculo altos, y x3 con el amuleto; nunca mejor que 1/8
int Pet::shinyOdds(bool charm) const {
  int n = (lastEnd == CER_FAREWELL ? SHINY_ONE_IN_BLESSED : SHINY_ONE_IN) - careBonus();
  if (n < SHINY_BEST) n = SHINY_BEST;
  if (charm) {
    n /= CHARM_SHINY_MULT;
    if (n < SHINY_BEST) n = SHINY_BEST;
  }
  return n;
}

// progresion offline: el tiempo paso aunque estuviera apagado, pero con
// piedad — las barras bajan con suelo en 15 (vuelve hambriento, no muerto),
// sin descuidos ni escapadas en ausencia
static uint8_t dropTo(uint8_t v, uint8_t d, uint8_t fl) {
  if (v <= fl) return v;
  return (v - fl > d) ? v - d : fl;
}

void Pet::setClock(uint32_t nowEpoch) {
  gymSessRebase(lastSeenEpoch, nowEpoch);  // muebles a mano: hacia atras, la sesion sigue desde la hora nueva
  drinkRebase(lastSeenEpoch, nowEpoch);    // v3.33: y la Bebida energetica no se alarga
  lastSeenEpoch = nowEpoch;
  if (nowEpoch) save();  // persiste ya: un corte de luz no pierde la referencia
}

void Pet::syncClock(uint32_t nowEpoch) {
  uint32_t seen = prefs.getUInt("seen", 0);
  gymSessRebase(seen, nowEpoch);  // muebles a mano: el RTC fue hacia atras (p. ej. sin pila): la sesion sigue
  drinkRebase(seen, nowEpoch);    // v3.33: la Bebida energetica, igual
  lastSeenEpoch = nowEpoch;
  if (nowEpoch == 0) return;
  travelCheck();  // Y5: un viaje que acabo con la placa apagada vuelve ahora
  encCheck();     // v2.2: el encuentro de hoy (las tiradas que tocaban apagada, y el que ya se fue)
  uint32_t mins = (seen && nowEpoch > seen) ? (nowEpoch - seen) / 60 : 0;
  // v3.0: cada hueco de casa por su cuenta
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    FocusGuard g(*this, s);
    if (!g.ok) continue;  // (reentrada: nunca sobre el bicho equivocado)
    syncHome(seen, mins);
  }
  gymSessSweep();  // los muebles a mano: una sesion que ya no puede seguir (dormido, otro bicho...) se corta
  save();  // tambien la primera vez o sin tiempo que aplicar
}

// el tiempo apagado de un hueco (el del foco)
void Pet::syncHome(uint32_t seen, uint32_t mins) {
  // v1.64: la hora del Revivir es real: apagada tambien corre (el resto del tiempo esta parado)
  if (dying && ceremony == CER_NONE && mins) {
    uint32_t m = dyingMin + mins;
    dyingMin = m > REVIVE_LIMIT_MIN ? REVIVE_LIMIT_MIN : (uint8_t)m;
  }
  if (mins < 2 || busyEnding() || starterPick || vacant) return;  // aun eligiendo inicial o sin nadie
  if (mins > OFFLINE_MAX_MIN) mins = OFFLINE_MAX_MIN;  // tope: 2 semanas
  if (yardEgg()) eggClockStamp();  // puesto sin hora: cuenta desde la ultima vista

  uint32_t offlineAwake = 0;  // minutos despierto de este repaso (una caca cada OFFLINE_POOP_EVERY_MIN)
  for (uint32_t i = 0; i < mins; i++) {
    bool full = sated();  // la tarta (v1.54) tambien cuenta apagado
    ageMinutes++;
    if (isEgg()) {
      // el del patio (Y3): a su hora real; el inicial o uno del sistema de antes, a los 3 min
      if (yardEgg() ? eggMinutesLeft(seen + (i + 1) * 60) == 0 : ageMinutes >= STARTER_EGG_MIN) hatch();  // eclosiona en tu ausencia
      continue;
    }
    // la noche (v1.63) tambien pasa apagada: a las BED_HOUR se duerme y a las WAKE_HOUR se despierta
    // (sin sonido: no hay nadie mirando). La hora de este minuto sale de la ultima vista
    int h = hourAt(seen + (i + 1) * 60);
    nightMinute(h, false);
    if (growsNow(h)) growMin++;  // crece igual apagado que en vivo (v4.37: no durmiendo de noche)
    gymSessMinute(seen + (i + 1) * 60);  // los muebles a mano: la sesion de gimnasio, con la hora de este minuto
    if (sleeping) {  // descanso: baja lento y con suelo, igual que en vivo
      sleepMinute(full, h);
      continue;
    }
    // v3.20: el gimnasio y el juguete tambien apagada, con los topes del dia de ESTE minuto (no el de hoy)
    homeMinute(h, (seen + (i + 1) * 60) / 86400, false, seen + (i + 1) * 60);
    if (!full) fullness = dropTo(fullness, foodDrainAt(ageMinutes), OFFLINE_FLOOR);
    if (ageMinutes % ENE_DRAIN_EVERY == 0) eneDrop(ENE_DRAIN, OFFLINE_FLOOR, seen + (i + 1) * 60);  // (v3.33: la bebida)
    if (ageMinutes % JOY_DRAIN_EVERY == 0) joy = dropTo(joy, JOY_DRAIN, OFFLINE_FLOOR);
    if (fullness < JOY_HUNGRY_BELOW) joy = dropTo(joy, JOY_DRAIN_HUNGRY, OFFLINE_FLOOR);
    // v3.1: las cacas se hacen dentro del repaso (para que tengan su edad) y las viejas quitan felicidad
    // (con el mismo suelo). Durmiendo no ensucia ni pesa: el sueno ya hizo continue
    offlineAwake++;
    if (offlineAwake % OFFLINE_POOP_EVERY_MIN == 0 && poops < POOP_MAX) addPoop();
    uint8_t stale = stalePoops();
    if (stale && ageMinutes % POOP_JOY_EVERY == 0) joy = dropTo(joy, POOP_JOY_DRAIN[stale], OFFLINE_FLOOR);
  }
  if (!isEgg()) {
    // la evolucion NO se aplica offline: queda lista y la dispara el usuario
    // tocando al bicho cuando vuelve (para que vea la transformacion)
  }
  Serial.printf("offline: hueco %u, %u min aplicados (nv.%u)\n", focusSlot, mins, level());
}

void Pet::update(uint32_t nowMs) {
  // fin de ceremonia: la criatura se va y su hueco se queda vacio (v1.41, ver endLife). v3.0: el de cada hueco
  bool ended = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    if (home(s).ceremony == CER_NONE || timeLeft(home(s).ceremonyUntil)) continue;
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    endLife(ceremony);
    ended = true;
  }
  if (ended) return;
  while (nowMs - lastTick >= PET_TICK_MS) {
    lastTick += PET_TICK_MS;
    tick();
  }
}

void Pet::tick() {
  travelCheck();  // Y5: el viaje de un bicho de la caja (no depende de los de casa)
  encCheck();     // v2.2: el encuentro salvaje del dia (del jugador: tampoco depende de los de casa)
  bool counts = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {  // v3.0: cada hueco de casa, su minuto
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    counts |= tickHome();
  }
  gymSessSweep();  // los muebles a mano: una sesion que ya no puede seguir (dormido, un final, otro bicho) se corta
  // v3.4: las medallas del jugador (un nivel cruzado, el vinculo a 100...): se pagan en RAM y marcan el
  // guardado, sin escribir
  medalsUpdate();
  // autoguardado periodico: NO escribir a flash aqui (corre dentro del loop,
  // mientras se anima); solo marcar y dejar que el loop lo vuelque al atenuar
  if (counts && ++ticksSinceSave >= 5) pendingSave = true;
}

// el minuto de un hueco de casa (el del foco). true: cuenta para el autoguardado periodico
bool Pet::tickHome() {
  // muriendose (v1.64): solo corre la hora del Revivir; al acabarse, la UI dice que murio
  if (dying && ceremony == CER_NONE && dyingMin < REVIVE_LIMIT_MIN) {
    if (++dyingMin >= REVIVE_LIMIT_MIN) {
      diedNow = true;
      pendingSave = true;
      return false;
    }
    return true;
  }
  if (busyEnding()) return false;  // el tiempo se detiene en la despedida
  if (vacant) return false;        // hueco vacio: nadie que envejezca ni que eclosione
  if (starterPick) return false;   // la partida no empieza hasta elegir inicial: si el
                                   // tiempo corriera aqui, el huevo eclosionaria solo a
                                   // los 3 min con la especie sorteada y se perderia la
                                   // eleccion del jugador
  bool full = sated();  // la tarta (v1.54): este minuto la comida no baja
  ageMinutes++;

  if (isEgg()) {
    if (yardEgg()) {  // el del patio (Y3): a las 2 h reales menos lo que le quitaron las sacudidas
      eggClockStamp();
      if (eggMinutesLeft() == 0) hatch();
    } else if (ageMinutes >= STARTER_EGG_MIN) {
      hatch();  // si no lo tocas, eclosiona solo a los 3 min
    }
    return false;
  }
  int h = localHour();
  nightMinute(h, true);  // la noche (v1.63): se duerme o se despierta solo
  if (growsNow(h)) growMin++;  // el nivel sale de aqui (growth.h); v4.37: no durmiendo de noche
  gymSessMinute(lastSeenEpoch);  // los muebles a mano: la sesion de gimnasio (si se acaba de dormir, se corta)

  // el sueño es descanso: la energia se recupera y las necesidades bajan MUCHO
  // mas lento que despierto y con suelo (amanece pidiendo algo de mimo, no a
  // cero, sin descuidos ni escapadas). despierto: comida foodDrainAt, energia/joy cada *_EVERY min.
  // El peso aun se quema; la racha de buen cuidado (goodTicks) queda en pausa.
  if (sleeping) {
    sleepMinute(full, h);
    if (weight > 0 && ageMinutes % WEIGHT_BURN_SLEEP_MIN == 0) weight--;
    return true;  // (las medallas, al final de tick(): aun puede cruzar un nivel por edad mientras duerme)
  }
  homeMinute(h, today(), true, lastSeenEpoch);  // v3.20: el gimnasio y el juguete (con las necesidades de antes de este minuto)
  // la subida de nivel ya no suena aqui: la detecta la UI (fx.h) por cualquier via (minuto,
  // tiempo apagado, Caramelo Raro, LVL) y la anuncia con su propio sonido

  if (!full) fullness = clamp100(fullness - foodDrainAt(ageMinutes));
  if (fullness > POOP_MIN_FOOD && poops < POOP_MAX && random(100) < POOP_ODDS) addPoop();

  // la energia baja cada ENE_DRAIN_EVERY min; el sobrepeso da pereza: cae el doble (en el mismo toque)
  // (v3.33: las dos de una vez, por la Bebida energetica)
  if (ageMinutes % ENE_DRAIN_EVERY == 0)
    eneDrop(ENE_DRAIN + (weight > OVERWEIGHT_AT ? OVERWEIGHT_ENE_DRAIN : 0), 0);
  if (weight > 0 && ageMinutes % WEIGHT_BURN_AWAKE_MIN == 0) weight--;

  // la disciplina forja la defensa: 12 h seguidas bien cuidado = +1 DEF
  if (lowestStat() >= GOOD_CARE_MIN_NEED) {
    if (++goodTicks >= GOOD_CARE_MIN) {
      goodTicks = 0;
      if (trDef < 100) trDef++;
    }
  } else {
    goodTicks = 0;
  }

  int dJoy = ageMinutes % JOY_DRAIN_EVERY == 0 ? -JOY_DRAIN : 0;
  if (fullness < JOY_HUNGRY_BELOW) dJoy -= JOY_DRAIN_HUNGRY;
  // v3.1: las cacas viejas (mas de POOP_STALE_MIN min en el suelo) quitan felicidad; mas cacas, mas rapido
  uint8_t stale = stalePoops();
  if (stale && ageMinutes % POOP_JOY_EVERY == 0) dJoy -= POOP_JOY_DRAIN[stale];
  joy = clamp100(joy + dJoy);

  // Descuido: dejar una estadistica por los suelos cuenta como error de
  // cuidado (con enfriamiento para no contar el mismo descuido cada minuto)
  if (mistakeCooldown > 0) mistakeCooldown--;
  if (lowestStat() <= SLIP_AT && mistakeCooldown == 0) {
    careMistakes++;
    mistakeCooldown = SLIP_COOLDOWN_MIN;
    bond = bond > SLIP_BOND ? bond - SLIP_BOND : (bond > 1 ? 1 : bond);  // el descuido enfria el vinculo, pero sin arrasarlo:
                           // a -3 cada 30 min se perdia mucho mas de lo que se
                           // podia ganar en todo un dia y el vinculo se atascaba
  }

  // la evolucion la dispara el usuario (canEvolveNow + tap), no el tick. Las medallas, al final de tick()

  // abandono (v1.60): con TODO a cero el vinculo se apaga (10 cada 3 min: de 100 a 0 en 30) y, ya a
  // cero, en DEATH_MIN minutos mas se muere. Un solo cuidado para la cuenta; lo perdido no vuelve
  if (fullness == 0 && joy == 0 && energy == 0) {
    if (bond > 0) {
      uint8_t d = (neglectMin % 3 == 0) ? 4 : 3;
      bond = bond > d ? bond - d : 0;
      if (neglectMin < 255) neglectMin++;
    } else if (++deathMin >= DEATH_MIN) {
      startDying();
      return false;
    }
  } else {
    neglectMin = deathMin = dyingMin = 0;
  }

  // ciclo completo (forma final + 3 dias): la despedida NO salta sola; queda
  // lista (canFarewellNow) y salta al soltarlo (release() hace la despedida), para que la vea

  return true;
}

// vuelca el guardado periodico pendiente (lo llama el loop en un momento sin
// animacion para que el paron de la escritura a flash no se vea)
void Pet::flushSave() {
  if (pendingSave) save();
}

// quedan miembros sin registrar en la linea evolutiva de esta base?
// Recorre todas las ramas (EVO_BRANCH_TBL) y el Shedinja de Nincada.
bool Pet::lineHasUnregistered(int16_t base) const {
  if (base < 1 || base > DEX_COUNT) return false;
  int16_t q[12];
  uint8_t head = 0, tail = 0;
  q[tail++] = base;
  while (head < tail) {
    int16_t cur = q[head++];
    if (!isRegistered(cur)) return true;
    int16_t opts[EVO_BRANCH_MAX];
    uint8_t n = dexBoardEvoOptions(cur, opts);  // 1.75C: Crobat, que no puede salir, no deja la linea "incompleta"
    for (uint8_t i = 0; i < n && tail < 12; i++) q[tail++] = opts[i];
    if (cur == DEX_NINCADA && tail < 12) q[tail++] = DEX_SHEDINJA;
  }
  return false;
}

uint8_t PetLife::eggRarity() const {
  return (eggTarget >= 1 && eggTarget <= DEX_COUNT) ? dexBoardRarity(eggTarget) : (uint8_t)R_COMUN;
}

// elige la especie del huevo: tirada de rareza (mejorada por una despedida
// completa, castigada por una escapada) y sesgo hacia lineas incompletas
int16_t Pet::pickEggSpecies() {
  // primera partida: inicial clasico (si esta en esta placa; si no, el sorteo de siempre)
  if (registeredCount() == 0) {
    int16_t c = CLASSIC_DEX[random(NUM_CLASSIC_DEX)];
    if (speciesHasArt(c)) return c;
  }

  uint8_t tier = R_COMUN;
  if (lastEnd != CER_RUNAWAY && lastEnd != CER_DEATH) {  // tras una escapada o una muerte, solo comunes
    bool blessed = (lastEnd == CER_FAREWELL);
    int rare = (blessed ? EGG_RARE_PCT_BLESSED : EGG_RARE_PCT) + careBonus();
    int leg = (registeredCount() >= EGG_LEG_MIN_REG) ? (blessed ? EGG_LEG_PCT_BLESSED : EGG_LEG_PCT) + careBonus() / 3 : 0;
    int r = random(100);
    if (r < leg) tier = R_LEGENDARIO;
    else if (r < leg + rare) tier = R_RARO;
  }

  // candidatos del tier con linea incompleta; si no hay, baja de tier;
  // si la pokedex del tier esta completa, vale cualquiera del tier
  for (int pass = 0; pass < 2; pass++) {
    for (int t = tier; t >= R_COMUN; t--) {
      static int16_t cand[DEX_COUNT];  // v4.0: cabe la Pokedex entera (ningun tier se recorta); fuera de la pila
      int n = 0;
      for (int16_t d = 1; d <= DEX_COUNT; d++) {
        if (dexBoardRarity(d) != t) continue;  // 1.75C: Pikachu como comun, su base Pichu no esta (artset.h)
        if (!speciesHasArt(d)) continue;  // sin sprite en SpriteCollab (noart.h) o fuera de la flash: nunca de huevo
        if (pass == 0 && !lineHasUnregistered(d)) continue;
        cand[n++] = d;
      }
      if (n > 0) return cand[random(n)];
    }
  }
  return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];  // inalcanzable, por si acaso
}

void Pet::registerSpecies(int16_t dex, bool sh) {
  if (dex < 1 || dex > DEX_COUNT) return;
  dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (sh) dexShinyReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
}

// la racha y el vinculo mejoran el sorteo del huevo (0..~14)
int Pet::careBonus() const {
  int s = streak > CARE_BONUS_STREAK_CAP ? CARE_BONUS_STREAK_CAP : streak;
  return s / CARE_BONUS_STREAK_DIV + bond / CARE_BONUS_BOND_DIV;
}

// primer cuidado del dia: avanza la racha y afianza el vinculo. saveNow=false
// para los eventos del IMU (la meta de pasos): marca el guardado y no escribe.
void Pet::registerCare(bool saveNow) {
  if (isEgg() || busyEnding()) return;
  uint32_t d = today();
  if (d == 0) return;  // sin reloj
  bool changed = false;
  // v3.0: el primer cuidado de ESTE bicho hoy: su vinculo (cada uno el suyo, aunque la racha ya contara)
  if (careDay != d) {
    careDay = d;
    if (bondDay != d) {  // el tope diario de vinculo es por dia (ver addBond)
      bondDay = d;
      bondToday = 0;
    }
    bond = clamp100(bond + BOND_CARE_DAY);  // fuera del tope diario de addBond
    changed = true;
  }
  // la racha (del jugador): el primer cuidado del dia, de quien sea
  if (d != lastCareDay) {
    if (lastCareDay == 0 || d == lastCareDay + 1) {
      streak++;
    } else {
      streak = 1;        // hubo un hueco de dias
      lastMilestone = 0;
    }
    lastCareDay = d;
    if (streak > bestStreak) bestStreak = streak;
    uint16_t ms = (streak >= 100) ? 100 : (streak >= 30) ? 30
                : (streak >= 7)   ? 7   : (streak >= 3)  ? 3 : 0;
    if (ms > lastMilestone) {
      lastMilestone = ms;
      milestoneNew = streak;  // lo celebra la UI cuando se pueda ver
    }
    changed = true;
  }
  if (!changed) return;
  persist(saveNow);
}

void Pet::addBond(uint8_t amt) {
  // el tope diario vuelve a 0 a medianoche: antes solo lo reiniciaban
  // registerCare() y hatch(), y el de ayer seguia valiendo hasta el primer cuidado
  uint32_t d = today();
  if (d && d != bondDay) {
    bondDay = d;
    bondToday = 0;
  }
  if (bondToday >= BOND_DAY_CAP) return;  // tope diario: el vinculo no se farmea
  if (amt > BOND_DAY_CAP - bondToday) amt = BOND_DAY_CAP - bondToday;  // sin pasarse del tope
  bond = clamp100(bond + amt);
  bondToday += amt;
}

// ---------- medallas del jugador (v3.4, medals.h) ----------

// a que medallas de bicho llega un individuo ahora
static uint8_t petReach(const PetLife &l) {
  if (!l.hatched() || l.speciesId > DEX_COUNT) return 0;
  return medalPetBits(l.level(), l.bond, dexBoardFinal(l.speciesId), l.weight, l.careMistakes, l.berryKnown);
}
static uint8_t recReach(const PetRecord &r) {
  return medalPetBits(levelFor(r.growMin), r.bond, dexBoardFinal(r.speciesId), r.weight, r.careMistakes,
                      (r.flags & REC_FAV6) != 0);
}

uint32_t Pet::medalValue(uint8_t i) const {
  if (i >= MEDAL_COUNT) return 0;
  switch (i) {
    case MD_DEX: return registeredCount();
    case MD_SHINY: {
      uint32_t n = 0;
      for (uint8_t b : dexShinyReg) n += (uint32_t)__builtin_popcount(b);
      return n;
    }
    case MD_STREAK: return bestStreak > streak ? bestStreak : streak;
    case MD_WALKER: return stepsTotal;
    case MD_STAGES: return badgeCount();
    case MD_HARD: return hardBadgeCount();  // backlog #7: los gimnasios expertos (las normales no cuentan aqui)
    case MD_SOUV: return souvenirCount();
    default: return pm.cnt[i];  // de bicho y de evento
  }
}

uint16_t Pet::medalTiersTotal() const {
  uint16_t n = 0;
  for (uint8_t i = 0; i < MEDAL_COUNT; i++) n += pm.tier[i];
  return n;
}

bool Pet::takeMedalNews(MedalNews *out) {
  if (!medalNewsN) return false;
  if (out) *out = medalNewsQ[0];
  for (uint8_t i = 1; i < medalNewsN; i++) medalNewsQ[i - 1] = medalNewsQ[i];
  medalNewsN--;
  return true;
}

void Pet::dbgMedalCount(uint8_t i, uint16_t v) {
  if (i >= MEDAL_COUNT || medalSource(i) == MSRC_DERIVED) return;
  pm.cnt[i] = v;
  pendingSave = true;
  medalsUpdate();
}

// Cuenta a los dos de casa (lo que aun no tenian contado) y paga cada tramo nuevo, todo en RAM: no escribe
// nunca (corre en el tick y al principio de save()). Un tramo pagado queda en pm.tier y no se vuelve a pagar;
// si la cartera esta llena entra lo que quepa (el banner dice lo que entro)
void Pet::medalsUpdate() {
  if (!pmReady) return;  // (hasta la migracion del arranque)
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    PetLife &l = slotRef(s);
    if (!l.hatched() || !l.uid) continue;
    uint8_t fresh = pmCountPet(pm, l.counted, petReach(l));
    if (fresh) {
      Serial.printf("medals: hueco %u cuenta 0x%02X\n", s, fresh);
      pendingSave = true;
    }
  }
  for (uint8_t i = 0; i < MEDAL_COUNT; i++) {
    uint8_t t = medalTierOf(i, medalValue(i));
    if (t <= pm.tier[i]) continue;
    uint16_t want = medalPayout(pm.tier[i], t);
    pm.tier[i] = t;
    uint16_t got = addCoins(want, false);  // fuera del tope diario
    medalNewsPush(medalNewsQ, medalNewsN, MEDAL_COUNT, i, t, got);
    Serial.printf("medals: %u -> tramo %u, +%u monedas\n", i, t, got);
    pendingSave = true;
  }
}

// "pm" si cambio. Sin migrar aun no se escribe nada (true: no es un fallo)
bool Pet::savePm() {
  if (!pmReady) return true;
  pmSeal(pm);
  if (pmHave && memcmp(&pm, &pmSaved, sizeof(pm)) == 0) return true;
  if (prefs.putBytes("pm", &pm, sizeof(pm)) != sizeof(pm)) return false;
  pmSaved = pm;
  pmHave = true;
  return true;
}

// Primer arranque de la v3.4 (o "pm" danado): los dos de casa y cada bicho de la caja cuentan con lo que son
// ahora (nivel, vinculo, forma, en forma, favorita), las derivadas se leen del estado y las de evento empiezan
// a 0. Los de la caja apuntan sus bits en pm (pmLegacyAdd): al despertarlos no vuelven a contar. Despues, save()
// paga todos los tramos alcanzados de una vez (y deja sus banners). Un corte antes de "pm" lo repite entero
// desde cero (las monedas van detras: nunca se pagan dos veces)
void Pet::medalsMigrate() {
  pmClear(pm);
  medalNewsN = 0;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    PetLife &l = slotRef(s);
    if (!l.hatched() || !l.uid) continue;
    uint8_t bits = (uint8_t)((l.counted | petReach(l)) & PMB_ALL);  // (lo que ya trajera de otro intento, tambien)
    uint8_t none = 0;
    pmCountPet(pm, none, bits);
    l.counted = bits;
  }
  for (uint8_t k = 0; k < BOX_SLOTS; k++) {
    if (!boxIsPet(k)) continue;  // v4.16: un huevo no cuenta
    const PetRecord &r = boxRec[k];
    uint8_t bits = (uint8_t)((((r.flags & REC_V3) ? r.medals : 0) | recReach(r)) & PMB_ALL);
    uint8_t none = 0;
    pmCountPet(pm, none, bits);
    if (!pmLegacyAdd(pm, r.uid, bits)) Serial.printf("medals: sin sitio para el uid %08lx\n", (unsigned long)r.uid);
  }
  pmReady = true;
  pmMigrated = true;
  if (pmKeyBad) {
    // habia un "pm" pero no se pudo leer (danado o de otra version): se recuenta, pero lo ya alcanzado se da por
    // pagado (sin monedas ni banners). Solo una partida sin "pm" (la de antes de la v3.4) cobra lo atrasado
    for (uint8_t i = 0; i < MEDAL_COUNT; i++) pm.tier[i] = medalTierOf(i, medalValue(i));
    // v3.22: de un "pm" de la v1, los tramos que ya cobro se quedan aunque sus contadores de evento vuelvan a 0
    // (asi no se pagan otra vez al volver a alcanzarlos). Companeros de juego (nueva) empieza en 0
    if (pmV1Have)
      for (uint8_t i = 0; i < PM_V1_MEDALS; i++)
        if (pmV1Tier[i] > pm.tier[i]) pm.tier[i] = pmV1Tier[i];
    Serial.println(pmV1Have ? "medals: pm de la v1, recontado sin pagar" : "medals: pm danado, recontado sin pagar");
  }
  Serial.printf("medals: migracion, %u bichos de caja apuntados\n", pm.legN);
  save();  // medalsUpdate paga (sin "pm" antes); "pm" antes que "cn"
  // con "pm" ya escrito, las claves de las medallas de cada bicho (hasta la v3.3) sobran: se borran una vez
  if (pmHave) {
    pmKeyBad = false;
    pmV1Have = false;
    if (prefs.isKey("medal")) prefs.remove("medal");
    if (prefs.isKey("tmedal")) prefs.remove("tmedal");
  }
}

void Pet::rename(const char *name) {
  strncpy(nick, name, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;
  save();
}

void Pet::setTrainerName(const char *name) {
  size_t o = 0;
  if (name) {
    for (size_t i = 0; name[i] && o < sizeof(trainerName) - 1; i++) {
      char c = name[i];
      if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
      if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ' ')
        trainerName[o++] = c;
    }
  }
  while (o > 0 && trainerName[o - 1] == ' ') o--;
  trainerName[o] = 0;
  save();
}

void Pet::setTrainerAvatar(uint8_t avatar) {
  trainerAvatar = avatar ? 1 : 0;
  save();
}

void Pet::chooseStarter(int16_t dex) {
  const bool first = starterPick;
  eggTarget = dex;
  starterPick = false;
  if (first) {
    for (uint8_t i = 0; i < NEW_SAVE_GIFT_EGGS; i++) giveGift(IT_EGG);
    uint16_t nl = (uint16_t)items[IT_LURE] + NEW_SAVE_LURES;
    items[IT_LURE] = (uint8_t)(nl > itemCap(IT_LURE) ? itemCap(IT_LURE) : nl);
  }
  save();
}

static uint16_t calcStat(uint8_t base, uint8_t gene, uint16_t lvl, uint8_t tr) {
  return (uint16_t)base * gene / 100 + lvl + tr;
}

uint16_t PetLife::statAt(uint8_t which, uint16_t lv) const {
  if (isEgg()) return 0;
  const DexEntry &d = DEX_TBL[speciesId];
  if (which == 0) return calcStat(d.bAtk, geneAtk, lv, trAtk);
  if (which == 1) return calcStat(d.bDef, geneDef, lv, trDef);
  return calcStat(d.bSpe, geneSpe, lv, trSpe);
}

uint16_t PetLife::atkStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bAtk, geneAtk, level(), trAtk);
}
uint16_t PetLife::defStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bDef, geneDef, level(), trDef);
}
uint16_t PetLife::speStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bSpe, geneSpe, level(), trSpe);
}

uint16_t Pet::registeredCount() const {
  uint16_t n = 0;
  for (int i = 1; i <= DEX_COUNT; i++)
    if (isRegistered(i)) n++;
  return n;
}

// forma final que ya cumplio su ciclo (3 dias): soltarlo es una despedida (v3.27: ya no hay boton;
// release() lo decide). No salta sola, para que la vea. Dormido tambien vale.
bool PetLife::canFarewellNow() const {
  return !isEgg() && !busyEnding() &&
         dexBoardFinal(speciesId) && ageMinutes >= FAREWELL_AGE_MIN;  // 1.75C: Golbat, que alli no evoluciona, tambien
}

void Pet::startFarewell() {
  if (isEgg() || busyEnding()) return;
  lastEnd = CER_FAREWELL;
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;  // corazones durante toda la despedida
  sfxPlay(SFX_BYE);
  save();
}

// se muere de abandono (v1.60): el tiempo se para (tick) y la UI pregunta si usar un Revivir. El huevo
// que deja se sortea ya y se guarda: reiniciar no lo vuelve a tirar. Se guarda al momento: un corte de
// luz vuelve al dialogo, no al bicho vivo
void Pet::startDying() {
  if (isEgg() || busyEnding() || starterPick) return;
  dying = true;
  sleeping = false;
  wokeUp();
  neglectMin = deathMin = dyingMin = 0;
  deathEgg = 0;
  drinkClear(focusSlot);  // v3.33: la Bebida energetica se acaba (un Revivir no la devuelve)
  if (level() >= DEATH_EGG_LEVEL && random(100) < DEATH_EGG_ODDS) {
    int16_t b = dexBoardBase(speciesId);  // (1.75C: la primera de la placa, Pikachu y no Pichu)
    deathEgg = b ? b : speciesId;  // la primera forma de su linea: nace bebe
  }
  sfxPlay(SFX_BYE);
  save();
}

// un Revivir lo salva: las necesidades a la mitad, el vinculo sigue a cero (el precio del abandono) y
// cuenta como un descuido
bool Pet::revive() {
  if (!dying || ceremony != CER_NONE || reviveExpired()) return false;  // v1.64: paso la hora
  if (items[IT_REVIVE]) items[IT_REVIVE]--;
  else if (!takeGift(IT_REVIVE)) return false;  // uno que aun esperaba envuelto tambien vale
  dying = false;
  deathEgg = 0;
  neglectMin = deathMin = dyingMin = 0;
  fullness = joy = energy = REVIVE_NEEDS;
  if (careMistakes < 255) careMistakes++;
  mistakeCooldown = SLIP_COOLDOWN_MIN;
  heartUntil = millis() + HEART_MS;
  save();
  return true;
}

// sin Revivir (o sin querer usarlo): la ceremonia del final. dying sigue hasta endLife: un corte de
// luz durante la ceremonia (que no se guarda) vuelve al dialogo
void Pet::letGo() {
  if (!dying || ceremony != CER_NONE) return;
  ceremony = CER_DEATH;
  ceremonyUntil = millis() + CEREMONY_MS;
  sfxPlay(SFX_BYE);
}

void Pet::dbgNeglect(uint16_t m) {
  if (isEgg() || busyEnding()) return;
  fullness = joy = energy = 0;
  if (m <= BOND_FADE_MIN) {
    neglectMin = m;
    deathMin = 0;
    uint16_t lost = (m / 3) * 10 + ((m % 3) ? 4 : 0) + ((m % 3) == 2 ? 3 : 0);
    bond = 100 > lost ? 100 - lost : 0;
  } else {
    neglectMin = BOND_FADE_MIN;
    bond = 0;
    deathMin = (m - BOND_FADE_MIN) > DEATH_MIN ? DEATH_MIN : m - BOND_FADE_MIN;
  }
  save();
}

void Pet::release() {
  if (isEgg() || busyEnding()) return;
  if (canFarewellNow()) { startFarewell(); return; }  // v3.27: un bicho listo para despedirse se despide
  lastEnd = CER_RELEASE;
  ceremony = CER_RELEASE;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::hatch() {
  speciesId = eggTarget;
  eggCap = false;  // v2.2: ya nacio
  eggHeir = false;
  eggPlaced = 0;  // el huevo del patio ya no esta
  eggSaved = 0;
  shiny = eggShiny;
  if (speciesId == DEX_SHEDINJA) growMin = levelStart(SHEDINJA_EGG_LV);  // huevo especial de Nincada: nace al Lv 20
  // genes del individuo: 90-110% por stat (cada crianza es unica)
  geneAtk = GENE_MIN + random(GENE_MAX - GENE_MIN + 1);
  geneDef = GENE_MIN + random(GENE_MAX - GENE_MIN + 1);
  geneSpe = GENE_MIN + random(GENE_MAX - GENE_MIN + 1);
  trAtk = trDef = trSpe = 0;
  berryKnown = false;
  satedUntil = 0;    // la tarta es del individuo: la edad vuelve a empezar
  bond = 0;          // vinculo, medallas y nombre son del individuo
  bondToday = 0;
  bondDay = today();
  careDay = 0;       // v3.0: su primer cuidado de hoy aun no lo tuvo
  counted = 0;       // v3.4: aun no hizo subir ninguna medalla del jugador
  nick[0] = 0;
  uid = newUid();    // identidad del individuo (caja, v1.37)
  registerSpecies(speciesId, shiny);  // criado = registrado en la pokedex
  // (las medallas del jugador, en save(): por si nace ya en forma final, un legendario)
  // sin sonido aqui: la UI ve la eclosion y suena en el destello de su animacion (fx.h), o
  // al momento si la pantalla no estaba a la vista
  save();
}

// ¿se dan ya las condiciones para evolucionar? Cada descuido retrasa la
// evolucion 1 nivel, y ademas tiene que estar bien cuidado en ese momento
// (ninguna estadistica por debajo de 40). NO evoluciona sola: la dispara el
// usuario tocando al bicho (evolve()), para que vea la transformacion.
bool PetLife::canEvolveNow() const {
  if (isEgg() || sleeping || busyEnding()) return false;
  const DexEntry &d = DEX_TBL[speciesId];
  if (dexBoardFinal(speciesId)) return false;  // (2.16: evolvesTo == 0; 1.75C: tampoco si su evolucion no esta)
  return level() >= (uint16_t)d.evolveLevel + careMistakes && lowestStat() >= EVOLVE_MIN_NEED;
}

void Pet::evolve(int16_t target) {
  lastEvolveGaveShedinja = false;
  if (!canEvolveNow()) return;
  int16_t all[EVO_BRANCH_MAX];
  uint8_t total = dexBoardEvoOptions(speciesId, all);  // las de esta placa (artset.h)
  if (total == 0) return;
  int16_t next = all[0];
  if (target > 0) {
    if (!dexBoardCanEvolveTo(speciesId, target)) return;
    next = target;
  } else if (total > 1) {
    // sin destino explicito (pruebas / serie): prefiere una rama que falte en la pokedex
    int16_t opts[EVO_BRANCH_MAX];
    uint8_t n = 0;
    for (uint8_t i = 0; i < total; i++)
      if (!isRegistered(all[i]) && speciesHasArt(all[i])) opts[n++] = all[i];
    if (n == 0)  // todas registradas (o sin arte): cualquiera con sprite
      for (uint8_t i = 0; i < total; i++)
        if (speciesHasArt(all[i])) opts[n++] = all[i];
    next = n > 0 ? opts[random(n)] : all[random(total)];
  }
  prevSpeciesId = speciesId;
  speciesId = next;  // la baya favorita sale de la forma base (v3.2): no cambia al evolucionar
  registerSpecies(speciesId, shiny);
  // Nincada -> Ninjask: regala un huevo especial de Shedinja (Lv 20, 30 min, mismo shiny) si cabe en la mochila
  if (prevSpeciesId == DEX_NINCADA && items[IT_EGG] < EGG_MAX) {
    items[IT_EGG]++;
    kegPush(DEX_SHEDINJA, shiny, EGO_SHEDINJA, false);
    lastEvolveGaveShedinja = true;
  }
  sfxPlay(SFX_EVOLVE);
  evolveUntil = millis() + EVOLVE_ANIM_MS;
  pmBump(pm, MD_EVOLVE);  // v3.4: save() escribe la especie nueva antes que "pm" (un corte: no cuenta)
  save();
}

void Pet::feed() {
  feedFood(FOOD_PLAIN);
}

// v3.2: ¿puede comerse esa comida ahora? Despierto, no huevo, y con su objeto en la mochila (la baya normal, no)
bool Pet::canFeed(uint8_t food) const {
  if (food >= FOOD_COUNT || busyEnding() || isEgg() || sleeping) return false;
  uint8_t it = foodItem(food);
  return it == FOOD_NO_ITEM || items[it] > 0;
}

// da de comer: gasta el objeto SOLO si se aplica (sin bicho que coma, no se gasta nada). La comida del patio
// llega aqui cuando el bicho se la come, nunca al soltarla
bool Pet::feedFood(uint8_t food) {
  if (!canFeed(food)) return false;
  uint8_t it = foodItem(food);
  if (it != FOOD_NO_ITEM) items[it]--;
  FoodEffect e = foodEffect(food, foodIsBerry(food) && lovesBerry(food - FOOD_BERRY0));
  fullness = clamp100(fullness + e.fullness);
  if (food == FOOD_CAKE) {
    fullness = 100;
    satedUntil = ageMinutes + CAKE_SATED_MIN;  // lleno 3 h (tambien apagado: syncClock)
    weight = clamp100(weight + CAKE_WEIGHT);   // como la chuche a la que sustituye, pasa factura
  }
  if (e.joy) joy = clamp100(joy + e.joy);
  if (foodIsBerry(food) && e.heart) berryKnown = true;  // la favorita: descubierta, se muestra en la ficha
  if (e.bond) addBond(e.bond);
  eatUntil = millis() + EAT_ANIM_MS;
  if (e.heart) heartUntil = millis() + HEART_MS;  // "le encanta!"
  registerCare();
  save();
  return true;
}

bool Pet::eatCake() {
  return feedFood(FOOD_CAKE);
}

uint8_t Pet::playResult(uint8_t score) {
  if (busyEnding() || isEgg()) return 0;
  uint8_t antes = trSpe;
  uint8_t v = trSpe + score / BALL_SPE_DIV;  // jugar entrena la velocidad
  trSpe = v > 100 ? 100 : v;
  joy = clamp100(joy + BALL_JOY_BASE +
                 (score > BALL_JOY_BONUS_MAX / BALL_JOY_PER_POINT ? BALL_JOY_BONUS_MAX : score * BALL_JOY_PER_POINT));
  eneDrop(BALL_ENE_BASE + score / BALL_ENE_DIV, GAME_FLOOR);
  if (!sated()) fullness = dropTo(fullness, GAME_FOOD_COST, GAME_FLOOR);  // con tarta (v1.54) jugar no da hambre
  int burn = (int)weight - score / GAME_WEIGHT_DIV;  // el ejercicio quema peso
  weight = burn > 0 ? burn : 0;
  if (score >= 5) heartUntil = millis() + HEART_MS;
  if (score > gameHi) gameHi = score;  // nuevo record
  lastCoins = addCoins(coinsForGame(ECO_BALL, score), true);
  addBond(GAME_BOND);
  registerCare();
  save();
  return trSpe - antes;  // lo que subio VEL (tras el tope de 100), para la pantalla de resultado
}

// los juegos de fuerza (v3.29): el saco que se balancea (swinggame.h) y los combos (combogame.h). Los puntos
// entrenan la FUE (con el tope STR_GAIN_MAX por sesion), cansan y queman algo de peso. Devuelve la subida.
uint8_t Pet::trainStrength(uint8_t game, uint16_t score) {
  if (busyEnding() || isEgg()) return 0;
  bool combo = game == STR_COMBO;
  uint8_t raw = combo ? comboGain(score) : swingGain(score);  // ya con el tope por sesion: la FUE se forja a fuego lento
  uint8_t antes = trAtk;
  uint16_t v = (uint16_t)trAtk + raw;
  trAtk = v > 100 ? 100 : (uint8_t)v;
  uint8_t gain = trAtk - antes;     // lo que de verdad entro: al topar en 100 la
                                    // pantalla anunciaba +18 aunque cupieran menos
  eneDrop(STR_ENE_COST, GAME_FLOOR);   // cansa
  if (!sated()) fullness = dropTo(fullness, GAME_FOOD_COST, GAME_FLOOR);  // con tarta (v1.54) jugar no da hambre
  int burn = (int)weight - score / (combo ? COMBO_WEIGHT_DIV : SWING_WEIGHT_DIV);  // tambien quema peso
  weight = burn > 0 ? burn : 0;
  if (score > 0) {  // una sesion en blanco (puede acabar en menos de un segundo) no da alegria ni vinculo
    joy = clamp100(joy + STR_JOY);
    if (raw >= STR_HEART_GAIN) heartUntil = millis() + HEART_MS;
  }
  uint16_t &hi = combo ? comboHi : swingHi;  // cada juego, su record
  if (score > hi) hi = score;
  lastCoins = addCoins(coinsForGame(combo ? ECO_COMBO : ECO_SWING, score), true);
  if (score > 0) {
    addBond(GAME_BOND);
    registerCare();
  }
  save();
  return gain;
}

// cascada (ZEN, docs/NEW_GAMES.md FR-ZEN.12): solo se llama al acabar la sesion entera (abandonar
// no da nada). La concentracion entrena la defensa y el agua lava al bicho. Sentado no quema
// peso. Devuelve los puntos de DEF que de verdad entraron.
uint8_t Pet::zenResult(uint16_t focusTenths, uint16_t driftTenths) {
  if (busyEnding() || isEgg()) return 0;
  uint8_t antes = trDef;
  uint16_t v = (uint16_t)trDef + zenTotalGain(focusTenths, driftTenths);
  trDef = v > 100 ? 100 : (uint8_t)v;
  uint8_t gain = trDef - antes;
  eneDrop(ZEN_ENE_COST, GAME_FLOOR);
  if (!sated()) fullness = dropTo(fullness, ZEN_FOOD_COST, GAME_FLOOR);
  joy = clamp100(joy + ZEN_JOY);
  clearPoops();  // v3.1: la cascada lava: sin cacas (ya no hay limpieza que subir)
  if (focusTenths >= 200) heartUntil = millis() + HEART_MS;
  if (focusTenths > zenHi) zenHi = focusTenths;
  lastCoins = addCoins(coinsForGame(ECO_ZEN, zenTotalGain(focusTenths, driftTenths)), true);
  addBond(GAME_BOND);
  registerCare();
  save();
  return gain;
}

// bloqueo (DEF, v4.11, guardgame.h): los puntos entrenan la defensa (tope DEF_GAIN_MAX por sesion). Perder las vidas
// tambien paga lo ganado; salir con USER no llega aqui. Como los juegos de FUE, una sesion en blanco no da alegria ni
// vinculo (solo el coste). Sin peso (quieto no quema) y sin lavar (eso es de la cascada). Devuelve la subida real.
uint8_t Pet::guardResult(uint16_t score) {
  if (busyEnding() || isEgg()) return 0;
  uint8_t raw = guardGain(score);
  uint8_t antes = trDef;
  uint16_t v = (uint16_t)trDef + raw;
  trDef = v > 100 ? 100 : (uint8_t)v;
  uint8_t gain = trDef - antes;
  eneDrop(GUARD_ENE_COST, GAME_FLOOR);
  if (!sated()) fullness = dropTo(fullness, GUARD_FOOD_COST, GAME_FLOOR);  // con tarta jugar no da hambre
  if (score > 0) {
    joy = clamp100(joy + GUARD_JOY);
    if (raw >= GUARD_HEART_GAIN) heartUntil = millis() + HEART_MS;
  }
  if (score > guardHi) guardHi = score;
  lastCoins = addCoins(coinsForGame(ECO_GUARD, score), true);
  if (score > 0) {
    addBond(GAME_BOND);
    registerCare();
  }
  save();
  return gain;
}

// carrera en trineo (DASH, docs/NEW_GAMES.md FR-DASH.17): las filas esquivadas entrenan la
// velocidad (con el tope del saco) y queman algo de peso. Devuelve los puntos que de verdad entraron.
uint8_t Pet::dashResult(uint16_t dodged) {
  if (busyEnding() || isEgg()) return 0;
  uint8_t antes = trSpe;
  uint16_t v = (uint16_t)trSpe + dashGain(dodged);
  trSpe = v > 100 ? 100 : (uint8_t)v;
  uint8_t gain = trSpe - antes;
  eneDrop(DASH_ENE_COST, GAME_FLOOR);
  if (!sated()) fullness = dropTo(fullness, GAME_FOOD_COST, GAME_FLOOR);  // con tarta (v1.54) jugar no da hambre
  int burn = (int)weight - dodged / DASH_WEIGHT_DIV;
  weight = burn > 0 ? burn : 0;
  joy = clamp100(joy + DASH_JOY_BASE + (dodged > DASH_JOY_ROWS_MAX ? DASH_JOY_ROWS_MAX : dodged) * DASH_JOY_PER_ROW);
  if (dodged >= 10) heartUntil = millis() + HEART_MS;
  if (dodged > dashHi) dashHi = dodged;
  lastCoins = addCoins(coinsForGame(ECO_SLED, dodged), true);
  addBond(GAME_BOND);
  registerCare();
  save();
  return gain;
}

void Pet::play() {
  if (busyEnding()) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 25);
  eneDrop(10, 0);
  if (!sated()) fullness = clamp100(fullness - 5);
  heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
  save();
}

void Pet::toggleLight() {
  if (busyEnding()) return;
  if (isEgg()) return;
  if (sleeping) {
    sleeping = false;
    wokeUp();
    upgSleepReset();  // v3.20: despertarlo a mano no da los buenos dias
  } else {
    goToBed();
  }
  save();
}

// --- la noche (v1.63)
// un minuto dormido: la energia vuelve y las necesidades bajan lento y con suelo. De dia (una
// siesta) la comida baja NAP_FOOD_JOY_EVERY veces mas lento que despierto; de noche, NIGHT_FOOD_JOY_EVERY, con suelos mas altos
void Pet::sleepMinute(bool full, int h) {
  energy = clamp100(energy + BED_ENE_GAIN[upgTier(UPG_BED)]);  // v3.20: la cama (nivel 0 = SLEEP_ENE_GAIN)
  // v3.20: los minutos de esta noche, para los buenos dias de la cama (con tope: pasado el minimo ya no cambia)
  if (nightSleep)
    if (UpgSlot *u = upgSlotNow())
      if (u->sleptMin < BED_MORNING_MIN_SLEEP) u->sleptMin++;
  if (nightHour(h)) {
    if (ageMinutes % NIGHT_FOOD_JOY_EVERY == 0) {
      if (!full) fullness = dropTo(fullness, 1, NIGHT_FOOD_FLOOR);
      joy = dropTo(joy, 1, NIGHT_JOY_FLOOR);
    }
    return;
  }
  if (ageMinutes % NAP_FOOD_JOY_EVERY == 0) {
    if (!full) fullness = dropTo(fullness, 1, NAP_FOOD_FLOOR);
    joy = dropTo(joy, 1, NAP_JOY_FLOOR);
  }
}

// acostarlo a mano (la luz o boca abajo). Desde EVENING_HOUR es dormir de noche: se despertara solo
// a las WAKE_HOUR. Con sueño (desde SLEEPY_HOUR), la primera vez de esa noche da BED_BOND de vinculo
void Pet::goToBed() {
  sleeping = true;
  nightAwakeMin = 0;
  upgSleepReset();  // v3.20: la noche empieza a contar ahora
  int h = localHour();
  nightSleep = h >= EVENING_HOUR || (h >= 0 && h < WAKE_HOUR);
  uint32_t n = nightId(lastSeenEpoch);
  if (nightHour(h) && n && bedNight != n) {
    bedNight = n;
    bond = clamp100(bond + BED_BOND);  // fuera del tope diario de addBond, como BOND_CARE_DAY
  }
}

// un minuto de la noche, en vivo (tick) o apagado (syncClock, live = false). h = -1 sin reloj
void Pet::nightMinute(int h, bool live) {
  int prev = lastTickHour;
  lastTickHour = (int8_t)h;
  if (!sleeping) upgSleepReset();  // v3.20: despierto (por lo que sea), la noche de la cama no sigue contando
  if (h < 0 || isEgg() || busyEnding() || starterPick) {
    nightAwakeMin = 0;
    return;
  }
  if (sleeping) {
    nightAwakeMin = 0;
    if (bedHour(h)) nightSleep = true;  // una siesta que llega a la noche tambien amanece a las WAKE_HOUR
    // por la mañana: se despierta solo (una siesta de tarde no). Solo de WAKE_HOUR a EVENING_HOUR:
    // acostado a las 20-21 ya es dormir de noche y no debe despertarse al minuto siguiente
    if (nightSleep && h >= WAKE_HOUR && h < EVENING_HOUR) {
      // v3.20: los buenos dias de la cama, tras una noche entera (BED_MORNING_MIN_SLEEP), una vez: la cuenta
      // vuelve a 0. Despertado a mano o agitandolo no llega aqui
      uint8_t bt = upgTier(UPG_BED);
      UpgSlot *u = upgSlotNow();
      if (bt && u && u->sleptMin >= BED_MORNING_MIN_SLEEP) {
        uint8_t before = joy;
        joy = clamp100(joy + BED_MORNING_JOY[bt]);
        if (live) homeEvts.push(HE_MORNING, focusSlot & 1, (uint8_t)(joy - before));
      }
      if (u) u->sleptMin = 0;
      sleeping = false;
      nightSleep = false;
      if (live) morningWake = true;
      pendingSave = true;
    }
    return;
  }
  if (!bedHour(h)) {
    nightAwakeMin = 0;
    return;
  }
  // al llegar las BED_HOUR (o al encender la placa en esa hora), ya; despertado de noche, a los
  // NIGHT_RESLEEP_MIN minutos despierto. Con un juego abierto (nightHold) espera a que acabe
  if (h == BED_HOUR && prev != BED_HOUR) nightAwakeMin = NIGHT_RESLEEP_MIN;
  else if (nightAwakeMin < NIGHT_RESLEEP_MIN) nightAwakeMin++;
  if (nightHold || nightAwakeMin < NIGHT_RESLEEP_MIN) return;
  sleeping = true;
  nightSleep = true;
  nightAwakeMin = 0;
  upgSleepReset();     // v3.20: la noche empieza a contar ahora
  pendingSave = true;  // sin vinculo: no lo acostaste tu
}

void Pet::addPoop() {
  if (poops >= POOP_MAX) return;
  uint8_t m = poopSlots();
  uint8_t i = 0;
  while (m & (1 << i)) i++;  // el primer hueco libre
  poopMask = m | (1 << i);
  poopAt[i] = ageMinutes;  // v3.1: su edad: de ella sale lo vieja que es (stalePoops)
  poops++;
}

// v1.58: una caca, de una en una. Cuenta como cuidado del dia (racha), pero sin vinculo; no escribe en flash a cada toque
bool Pet::cleanPoop(uint8_t slot) {
  if (busyEnding() || isEgg() || slot >= POOP_MAX) return false;
  uint8_t m = poopSlots();
  if (!(m & (1 << slot))) return false;
  poopMask = m & ~(1 << slot);
  poops--;
  poopAt[slot] = ageMinutes;
  registerCare(false);
  pendingSave = true;
  return true;
}

// v3.1: sin cacas (la cascada entera): cuenta, mascara y marcas de edad
void Pet::clearPoops() {
  poops = 0;
  poopMask = 0;
  for (uint8_t i = 0; i < POOP_MAX; i++) poopAt[i] = ageMinutes;
}

void Pet::caress() {
  if (busyEnding()) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + CARESS_JOY);
  heartUntil = millis() + HEART_MS;
  // un toque en el bicho es gratis: sin enfriamiento, 10 toques llenaban el tope del dia
  if (!timeLeft(petBondUntil)) {
    addBond(CARESS_BOND);
    petBondUntil = millis() + PET_BOND_COOLDOWN_MS;
  }
  pendingSave = true;  // la felicidad (v2.3: el mimo del panel Cuidar)
  registerCare();
}

void Pet::eggTap() {
  if (!isEgg() || vacant) return;
  if (yardEgg()) return;  // el del patio no se abre a toques (Y3): solo se tambalea (la UI)
  if (++eggTaps >= STARTER_EGG_TAPS) hatch();
  else save();
}

// ---------- pasos, hallazgos y mochila (docs/FEATURES.md, Tarea 1) ----------

// dia nuevo: los contadores de hoy vuelven a 0 (el total no)
void Pet::rollStepDay(uint32_t day) {
  if (!day || day == stepDay) return;
  stepDay = day;
  stepsToday = 0;
  findsToday = 0;
  bonusFindsToday = 0;
  stepJoyToday = 0;
  pendingSave = true;
}

static uint16_t nextFindAt() { return FIND_MIN_STEPS + random(FIND_MAX_STEPS - FIND_MIN_STEPS + 1); }
static uint16_t nextEggAt() { return EGG_MIN_STEPS + random(EGG_MAX_STEPS - EGG_MIN_STEPS + 1); }

// Pasos contados por el IMU (o el comando STEPS). Se suman siempre a hoy y al
// total; los premios (FR-1.3) y los hallazgos solo con el bicho nacido y
// despierto. Caminar no gasta energia: una bajada a 10 contaria como descuido.
// Los restos se guardan, asi que da igual en cuantos trozos lleguen los pasos.
void Pet::addSteps(uint32_t n, uint32_t day) {
  rollStepDay(day);
  if (!n) return;
  stepsToday += n;
  stepsTotal += n;
  if (day) {  // v4.8: 1 moneda por cada STEP_COIN_EVERY pasos de los primeros STEP_COIN_MAX_STEPS del dia (sin estado: sale de stepsToday)
    uint32_t prev = stepsToday - n;
    uint32_t a = (stepsToday < STEP_COIN_MAX_STEPS ? stepsToday : STEP_COIN_MAX_STEPS) / STEP_COIN_EVERY;
    uint32_t b = (prev < STEP_COIN_MAX_STEPS ? prev : STEP_COIN_MAX_STEPS) / STEP_COIN_EVERY;
    if (a > b) addCoins((uint16_t)(a - b), false);
  }
  pendingSave = true;  // nunca save(): la escritura a flash congela ~1 s

  // v3.0: lo de caminar llega a cada bicho de casa nacido y despierto (los dos con lo mismo, cada uno con
  // su tope de vinculo); el tope diario de felicidad y los hallazgos son del jugador (una vez)
  bool rewarded[HOME_SLOTS];
  bool anyRewarded = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    const PetLife &l = home(s);
    rewarded[s] = !l.isEgg() && !l.sleeping && !l.busyEnding() && !starterPick;
    anyRewarded |= rewarded[s];
  }
  if (anyRewarded) {
    uint32_t j = joyRem + n;
    joyRem = j % STEPS_PER_JOY;
    uint32_t gain = j / STEPS_PER_JOY;
    uint32_t room = stepJoyToday < STEP_JOY_DAY_CAP ? STEP_JOY_DAY_CAP - stepJoyToday : 0;
    if (gain > room) gain = room;
    stepJoyToday += gain;

    uint32_t w = weightRem + n;
    weightRem = w % STEPS_PER_WEIGHT;
    uint32_t burn = w / STEPS_PER_WEIGHT;

    uint32_t b = bondRem + n;
    bondRem = b % STEPS_PER_BOND;
    uint32_t bonds = b / STEPS_PER_BOND;

    for (uint8_t s = 0; s < HOME_SLOTS; s++) {
      if (!rewarded[s]) continue;
      FocusGuard g(*this, s);
      if (!g.ok) continue;
      joy = clamp100(joy + (int)gain);
      weight = burn >= weight ? 0 : weight - burn;
      for (uint32_t k = bonds; k > 0; k--) addBond(1);  // el tope diario lo pone addBond (el de cada uno)
    }

    if (!findAt) findAt = nextFindAt();
    uint32_t f = (uint32_t)findRem + n;
    while (f >= findAt && randomFindsToday() < FINDS_PER_DAY) {
      f -= findAt;
      findItem();
      findAt = nextFindAt();
    }
    if (randomFindsToday() >= FINDS_PER_DAY) f = 0;  // tope del dia: lo que se ande despues no cuenta para el dia siguiente
    findRem = (uint16_t)f;
  }

  // huevos (v1.39): con todos los pasos, esten como esten los bichos, y sin tope diario. v3.0: con los dos
  // huecos de casa vacios, el huevo encontrado va derecho al primero (sin escribir aun: el loop guarda con
  // la pantalla atenuada); si no, envuelto. v1.40: solo el encontrado; los de la mochila esperan al boton
  if (!eggAt) eggAt = nextEggAt();
  uint32_t e = (uint32_t)eggRem + n;
  while (e >= eggAt) {
    e -= eggAt;
    eggAt = nextEggAt();
    if (home(0).isVacant() && home(1).isVacant()) {
      queueFound(IT_EGG, false, false);
      FocusGuard g(*this, 0);
      if (!g.ok) continue;
      newEgg(false);
    } else {
      giveGift(IT_EGG);  // envuelto en casa (v1.55); con la cola llena, a la mochila con aviso
    }
  }
  eggRem = (uint16_t)e;

  // metas diarias (FR-1.4, v1.25): 3000, 6000 y 10000, cada una una vez al dia y en orden.
  // Si unos pasos cruzan varias, saltan todas y el banner muestra la mas alta.
  if (day) {
    uint8_t tier = goalTierOn(day);
    while (tier < STEP_GOAL_TIERS && stepsToday >= STEP_GOALS[tier]) {
      tier++;
      goalDay = day;
      goalTier = tier;
      goalBanner = tier;
      goalBannerCoins += addCoins(coinsForGoal(tier), false);  // fuera del tope diario; con el bicho dormido tambien
      if (tier == STEP_GOAL_TIERS) pmBump(pm, MD_MARATHON);   // v3.4: un dia de 10000 pasos (del jugador, una vez al dia)
      goalReward(tier, rewarded);
    }
    encCheck();  // v2.2: los umbrales ENC_WALK_AT de pasos del dia dan otra tirada de encuentro
  }
  medalsUpdate();  // v3.4: los pasos y los niveles de las metas (sin escribir: marca el guardado)
}

// premio de cada meta. El banner y la racha (la primera) se dan siempre; lo demas, a cada bicho
// nacido y despierto, como el resto de premios de caminar. Los regalos (una vez) no cuentan
// para el tope de hallazgos al azar, y el vinculo va fuera del tope diario de addBond.
// v1.36: cada meta sube niveles (STEP_GOAL_LEVELS: +1, +1, +2), con la barra igual de llena.
void Pet::goalReward(uint8_t tier, const bool *rewarded) {
  uint8_t bestLv = 0;
  bool any = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    if (!rewarded[s]) continue;
    any = true;
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    uint16_t before = level();
    growMin = addLevels(growMin, STEP_GOAL_LEVELS[tier - 1]);
    uint16_t gained = level() - before;  // menos en el tope (LEVEL_MAX)
    if (gained > bestLv) bestLv = (uint8_t)gained;
    if (tier == 1) {
      joy = clamp100(joy + GOAL_JOY);
    } else if (tier == 2) {
      joy = clamp100(joy + GOAL2_JOY);
      bond = clamp100(bond + GOAL2_BOND);
    } else {  // 10000: +2 niveles (arriba) en vez del Caramelo Raro de la v1.25
      joy = clamp100(joy + GOAL3_JOY);
      bond = clamp100(bond + GOAL3_BOND);
    }
  }
  goalBannerLv = (uint8_t)(goalBannerLv + bestLv);  // el banner: lo del que mas subio
  if (any && tier <= 2) {  // el regalo de la meta, una vez
    bonusFindsToday++;
    findItem();
  }
  // v4.19: meta de 10000 pasos: pequena probabilidad de Cebo Legendario si T1 esta desbloqueado
  if (tier == STEP_GOAL_TIERS && (unlocks & UNLK_LEG1) && random(100) < LEGEND_LURE_GOAL3_PCT) {
    giveFound(IT_LEGEND_LURE, true);
  }
  // cuenta como dia de cuidado para la racha (y como primer cuidado de cada bicho)
  if (tier == 1)
    for (uint8_t s = 0; s < HOME_SLOTS; s++) {
      FocusGuard g(*this, s);
      if (!g.ok) continue;
      registerCare(false);
    }
}

// el bicho encuentra algo por el camino (FR-1.5 / FR-1.6)
void Pet::findItem() {
  findsToday++;
  long r = random(100);
  uint8_t it;
  if (r < ODDS_GOLDEN) it = IT_GOLDEN;
  else if ((r -= ODDS_GOLDEN) < ODDS_CAKE) it = IT_CAKE;
  else if ((r -= ODDS_CAKE) < ODDS_VITAMIN) it = IT_PROTEIN + random(3);
  else if ((r -= ODDS_VITAMIN) < ODDS_CHARM) it = IT_CHARM;
  else if ((r -= ODDS_CHARM) < ODDS_REVIVE) it = IT_REVIVE;
  else if ((r -= ODDS_REVIVE) < ODDS_COLORED) it = IT_BERRY_R + berryOffered(random(BERRY_OFFERED));  // v3.2 (v4.9: sin la amarilla)
  else if ((r -= ODDS_COLORED) < ODDS_EDRINK) it = IT_EDRINK;  // v3.33
  else it = IT_LURE;  // v4.8
  if (it == IT_CHARM && items[IT_CHARM]) it = IT_GOLDEN;  // solo se lleva un amuleto
  giveGift(it);  // v1.55: llega envuelto, se abre en casa
  // v4.19: probabilidad extra de encontrar un Fragmento Fosil al caminar (se forja solo al llegar a 5)
  if (random(100) < SHARD_WALK_PCT) addFossilShard(false);
}

// ---------- regalos (v1.55) ----------
void Pet::giveGift(uint8_t it) {
  if (!addGift(it)) {
    Serial.printf("regalo %u: cola llena, a la mochila\n", it);
    giveFound(it);
  }
}

bool Pet::addGift(uint8_t it) {
  if (it >= IT_COUNT || giftN >= GIFT_MAX) return false;
  gifts[giftN++] = it;
  pendingSave = true;  // como los pasos: el loop guarda con la pantalla atenuada
  return true;
}

uint8_t Pet::revivesOwned() const {
  uint8_t n = items[IT_REVIVE];
  for (uint8_t i = 0; i < giftN; i++) n += gifts[i] == IT_REVIVE;
  return n;
}

bool Pet::takeGift(uint8_t it) {
  for (uint8_t i = 0; i < giftN; i++) {
    if (gifts[i] != it) continue;
    for (uint8_t j = i + 1; j < giftN; j++) gifts[j - 1] = gifts[j];
    giftN--;
    return true;
  }
  return false;
}

uint8_t Pet::giftEggs() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < giftN; i++) n += gifts[i] == IT_EGG;
  return n;
}

// el primero que quepa (v1.57, revision): uno que no cabe no tapa a los de detras. Si no cabe ninguno,
// se ve el primero ("mochila llena") y todos siguen envueltos
static bool giftFits(const uint8_t *items, uint8_t it) {
  if (it == IT_CHARM && items[IT_CHARM]) it = IT_GOLDEN;  // dos amuletos: solo se lleva uno
  return items[it] < itemCap(it);
}

uint8_t Pet::openGift(bool *full) {
  if (full) *full = false;
  if (!canOpenGift()) return IT_COUNT;
  uint8_t k = 0;
  while (k < giftN && !giftFits(items, gifts[k])) k++;
  if (k == giftN) {  // no cabe ninguno: se ve lo que es el primero y se queda envuelto
    uint8_t it = gifts[0];
    if (it == IT_CHARM && items[IT_CHARM]) it = IT_GOLDEN;
    if (full) *full = true;
    queueFound(it, true, true);
    return it;
  }
  uint8_t it = gifts[k];
  if (it == IT_CHARM && items[IT_CHARM]) it = IT_GOLDEN;
  items[it]++;
  for (uint8_t i = k + 1; i < giftN; i++) gifts[i - 1] = gifts[i];
  giftN--;
  heartUntil = millis() + HEART_MS;  // se alegra (sin premio: abrir no sube nada)
  queueFound(it, false, true);
  save();  // un toque: se guarda ya. La mochila va antes que "gifts": un corte deja uno de mas, nunca de menos
  return it;
}

void Pet::unwrapGifts() {
  uint8_t k = 0;
  for (uint8_t i = 0; i < giftN; i++) {
    uint8_t it = gifts[i];
    if (it == IT_CHARM && items[IT_CHARM]) it = IT_GOLDEN;
    uint8_t cap = itemCap(it);
    if (items[it] < cap) items[it]++;
    else gifts[k++] = gifts[i];  // no cabe: sigue envuelto
  }
  giftN = k;
}

void Pet::giveFound(uint8_t it, bool gift) {
  uint8_t cap = itemCap(it);
  bool full = items[it] >= cap;
  if (!full) items[it]++;
  queueFound(it, full, gift);
}

void Pet::queueFound(uint8_t it, bool full, bool gift) {
  // cola llena (muchos sin ver con la pantalla apagada): se pierde el aviso mas antiguo, no
  // el nuevo, que puede ser el regalo de una meta. El objeto ya esta en la mochila.
  if (foundN == FOUND_QUEUE) popFound();
  foundQ[foundN] = it;
  foundFull[foundN] = full;
  foundGift[foundN] = gift;
  foundN++;
}

void Pet::popFound() {
  if (!foundN) return;
  for (uint8_t i = 1; i < foundN; i++) {
    foundQ[i - 1] = foundQ[i];
    foundFull[i - 1] = foundFull[i];
    foundGift[i - 1] = foundGift[i];
  }
  foundN--;
}

uint16_t Pet::itemCount() const {
  uint16_t n = 0;
  for (uint8_t i = 0; i < IT_COUNT; i++) n += items[i];
  return n;
}

bool Pet::canUseItem(uint8_t it) const {
  // el amuleto, el huevo y el Revivir no se usan a mano: uno se lleva, otro va a casa cuando queda
  // libre, y el Revivir se ofrece cuando el bicho se muere (v1.59)
  // (v2.2) la Poke Ball tampoco: se lanza al ganar a un bicho salvaje. (v3.14) el Cebo no se usa en un bicho: es
  // del patio (useLure)
  if (it >= IT_COUNT || it == IT_CHARM || it == IT_EGG || it == IT_REVIVE || it == IT_BALL || itemIsLure(it) ||
      it == IT_SHARD || !items[it])
    return false;
  if (it == IT_EDRINK) return drinkWhy(focusSlot) == DRW_OK;  // v3.33: con hora; tambien entrenando
  if (isEgg() || sleeping || busyEnding()) return false;
  if (it == IT_PROTEIN) return trAtk < 100;
  if (it == IT_IRON) return trDef < 100;
  if (it == IT_CARBOS) return trSpe < 100;
  if (it == IT_RARECANDY) return level() < LEVEL_MAX;
  return true;
}

bool Pet::useItem(uint8_t it) {
  if (!canUseItem(it)) return false;
  if (foodOfItem(it) != FOOD_COUNT) return feedFood(foodOfItem(it));  // tarta, baya dorada y bayas de colores (v3.2)
  items[it]--;
  if (it == IT_EDRINK) {
    // v3.33: la ENE al maximo y la bebida empieza ahora (otra con una activa vuelve a empezar las 3 h)
    uint8_t s = focusSlot & 1;
    energy = DRINK_ENE;
    drinkSlots[s].uid = uid;
    drinkSlots[s].start = lastSeenEpoch;
    drinkAcc[s] = 0;
    heartUntil = millis() + HEART_MS;
  } else if (it == IT_RARECANDY) {
    // +1 nivel (v1.35): salta el crecimiento, no la edad, y la barra conserva lo que llevaba.
    // Puede abrir la evolucion y las medallas de nivel (en el save() de abajo).
    growMin = addLevels(growMin, RARE_CANDY_LEVELS);
    heartUntil = millis() + HEART_MS;
  } else {
    uint8_t &tr = (it == IT_PROTEIN) ? trAtk : (it == IT_IRON) ? trDef : trSpe;
    tr = clamp100(tr + VITAMIN_TRAIN);
  }
  registerCare();
  save();  // un toque en la pantalla, no un evento del IMU: se guarda ya
  return true;
}

// ---------- trucos del IMU (docs/FEATURES.md, Tarea 2) ----------

// agitarlo dormido con la pantalla encendida: se despierta de mal humor. Sin
// credito de cuidado; un segundo despertar en menos de 60 s no resta mas.
void Pet::wakeGrumpy() {
  bool any = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {  // v3.0: los dos de casa
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    if (isEgg() || !sleeping || busyEnding()) continue;
    sleeping = false;
    wokeUp();
    upgSleepReset();  // v3.20: agitarlo tampoco
    uint32_t now = millis();
    if (!grumpied || now - lastGrumpy >= GRUMPY_COOLDOWN_MS) {
      joy = clamp100(joy - GRUMPY_JOY);
      grumpied = true;
      lastGrumpy = now;
    }
    startEmote(EMOTE_ANGRY);
    any = true;
  }
  if (!any) return;
  sfxPlay(SFX_DENY);  // uno solo aunque se despierten los dos
  pendingSave = true;
}

// agitarlo despierto: se marea. 3 sacudidas en 2 min restan felicidad, como
// mucho una vez cada 10 min. El huevo solo se tambalea. v3.0: los dos de casa (los dormidos, no: eso es
// wakeGrumpy, que la UI llama despues)
bool Pet::shaken() {
  bool counted = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    if (busyEnding() || vacant) continue;
    if (isEgg()) {
      startEmote(EMOTE_WOBBLE);
      // el del patio (Y3): la sacudida le quita minutos (una cada EGG_SHAKE_COOLDOWN_MS, hasta el tope).
      // Solo se marca el guardado: lo vuelca el loop con la pantalla atenuada
      if (yardEgg() && eggShake(&eggSaved, &eggShakeMs, &eggShakeHave, millis(), eggShakeCapFor(eggCap))) {
        pendingSave = true;
        counted = true;
      }
      continue;
    }
    if (sleeping) continue;  // dormido es wakeGrumpy()
    startEmote(EMOTE_DIZZY);
    uint32_t now = millis();
    if (shakeN == DIZZY_SHAKES) {
      for (uint8_t i = 1; i < DIZZY_SHAKES; i++) shakeAt[i - 1] = shakeAt[i];
      shakeN--;
    }
    shakeAt[shakeN++] = now;
    if (shakeN == DIZZY_SHAKES && now - shakeAt[0] <= DIZZY_WINDOW_MS &&
        (!dizzyPenalized || now - lastDizzyPenalty >= DIZZY_COOLDOWN_MS)) {
      joy = clamp100(joy - DIZZY_JOY);
      dizzyPenalized = true;
      lastDizzyPenalty = now;
      shakeN = 0;
      pendingSave = true;
    }
  }
  return counted;
}

// ---------- combate: felicidad y botin ----------

bool Pet::practiceRewardReady() const {
  return !practiceRewarded || millis() - lastPracticeReward >= PRACTICE_EVERY_MS;
}

uint8_t Pet::rollBattleItem() {
  long r = random(100);
  uint8_t it;
  if (r < BDROP_CAKE) it = IT_CAKE;
  else if ((r -= BDROP_CAKE) < BDROP_GOLDEN) it = IT_GOLDEN;
  else if ((r -= BDROP_GOLDEN) < BDROP_VITAMIN) it = IT_PROTEIN + random(3);
  else if ((r -= BDROP_VITAMIN) < BDROP_RARECANDY) it = IT_RARECANDY;
  else if ((r -= BDROP_RARECANDY) < BDROP_CHARM) it = IT_CHARM;
  else if ((r -= BDROP_CHARM) < BDROP_REVIVE) it = IT_REVIVE;
  else if ((r -= BDROP_REVIVE) < BDROP_BALL) it = IT_BALL;  // v2.2
  else if ((r -= BDROP_BALL) < BDROP_COLORED) it = IT_BERRY_R + berryOffered(random(BERRY_OFFERED));  // v3.2 (v4.9: sin la amarilla)
  else if ((r -= BDROP_COLORED) < BDROP_LURE) it = IT_LURE;  // v3.14
  else it = IT_EGG;
  if (it == IT_CHARM && items[IT_CHARM]) it = IT_CAKE;  // solo se lleva un amuleto
  return it;
}

// v3.0: a los dos de casa (la hora es del jugador: se marca si alguno la recibio). Devuelve la mayor subida
uint8_t Pet::practiceJoy() {
  if (!practiceRewardReady()) return 0;
  uint8_t best = 0;
  bool any = false;
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    if (isEgg() || busyEnding()) continue;
    any = true;
    uint8_t before = joy;
    joy = clamp100(joy + PRACTICE_JOY);
    if (joy - before > best) best = joy - before;
  }
  if (any) {
    practiceRewarded = true;
    lastPracticeReward = millis();
  }
  return best;
}

// ---------- estadios ----------

uint8_t Pet::badgeCount() const {
  uint8_t n = 0;
  for (uint8_t m = badges; m; m &= (uint8_t)(m - 1)) n++;
  return n;
}

uint8_t Pet::hardBadgeCount() const {
  uint8_t n = 0;
  for (uint8_t m = badges2; m; m &= (uint8_t)(m - 1)) n++;
  return n;
}

void Pet::setTeam(const uint32_t *uids, uint8_t n) {
  if (n > TEAM_MAX) n = TEAM_MAX;
  for (uint8_t i = 0; i < TEAM_MAX; i++) team[i] = (uids && i < n) ? uids[i] : 0;
  pendingSave = true;
}

int8_t Pet::teamSlotOf(uint32_t id) const {
  if (!id) return -1;
  int8_t s = slotOfUid(id);  // v3.0: uno de los dos de casa
  if (s >= 0) return (int8_t)(TEAM_HOME0 + s);
  return slotOf(id);
}

bool Pet::teamCanFight(uint32_t id) const {
  int8_t k = teamSlotOf(id);
  if (teamIsHome(k)) return homeCanFight(teamHomeSlot(k));  // (muebles a mano: entrenando, no)
  return k >= 0 && !slotTravelling((uint8_t)k);  // de viaje (Y5): no
}

// ---------- monedas (Y4) ----------
static_assert(FOOD_ITEM_BERRY0 == IT_BERRY_R && FOOD_ITEM_CAKE == IT_CAKE && FOOD_ITEM_GOLDEN == IT_GOLDEN,
              "food.h: los ids de objeto son los de pet.h");
static_assert(PACK_OLD == IT_BERRY_R, "\"bpack\" guarda los objetos de antes de las bayas");
static_assert(PACK_OLD + PACK2_LEN == IT_BERRY_O + 1 && PACK3_FIRST == IT_LURE, "\"bpk2\" las bayas, \"bpk3\" desde el Cebo");
static_assert(IT_EDRINK == ECO_ITEM_EDRINK && IT_EDRINK == PACK3_FIRST + 1, "economy.h / travel.h: la Bebida energetica es el 17 (2.o de \"bpk3\")");
static_assert(ENERGY_DRINK_MAX <= 255 && DRINK_ENE <= 100, "items[] es de un byte; la ENE llega a 100");
static_assert(IT_COUNT - PACK3_FIRST <= PACK3_LEN, "\"bpk3\" no se alarga: un objeto nuevo usa uno de sus huecos libres");
static_assert(IT_GOLDEN == 0 && IT_CHARM == 4 && IT_EGG == 6 && IT_BERRY_R == 10 && IT_BERRY_O == 15, "economy.h: itemCap / shopPackOf usan los ids a mano");
static_assert(IT_BERRY_R + BERRY_GONE == IT_BERRY_Y && IT_BERRY_R + BERRY_GONE_TO == IT_BERRY_O,
              "food.h: la baya que sale del juego (v4.9) y la que la sustituye");
static_assert(BERRY_MAX <= 255, "items[] es de un byte");
static_assert(IT_COUNT == ECO_ITEMS, "economy.h: un precio por objeto de pet.h");

uint16_t Pet::coinsEarnedToday() const { return coinDay == today() ? coinToday : 0; }

uint16_t Pet::addCoins(uint16_t n, bool capped) {
  if (capped) {
    uint32_t d = today();
    if (coinDay != d) {  // dia nuevo: el contador vuelve a 0
      coinDay = d;
      coinToday = 0;
    }
    uint16_t room = coinToday >= ECO_DAILY_CAP ? 0 : ECO_DAILY_CAP - coinToday;
    if (n > room) n = room;
  }
  uint16_t room2 = coins >= COIN_MAX ? 0 : COIN_MAX - coins;
  if (n > room2) n = room2;
  if (!n) return 0;
  coins += n;
  if (capped) coinToday += n;
  pendingSave = true;  // como los pasos: el que llama guarda, o el loop con la pantalla atenuada
  return n;
}

bool Pet::spendCoins(uint16_t n) {
  if (n > coins) return false;
  coins -= n;
  save();
  return true;
}

bool Pet::buyItem(uint8_t itemId) {
  uint16_t p = priceOfItem(itemId);
  uint8_t pack = shopPackOf(itemId);
  if (!p || itemId >= IT_COUNT || p > coins || items[itemId] + pack > itemCap(itemId)) return false;
  items[itemId] += pack;
  coins -= p;
  save();
  return true;
}

bool Pet::ownsMap(uint8_t n) const {
  if (n < 1 || n > YARD_MAPS) return false;
  return (yardOwned & (1u << n)) || n == YARD_MAP_START;
}

bool Pet::buyMap(uint8_t n) {
  uint16_t p = priceOfMap(n);
  if (!p || ownsMap(n) || p > coins) return false;
  coins -= p;
  yardOwned |= (uint32_t)(1u << n);
  save();
  return true;
}

// ---------- mejoras de casa (v3.20, upgrade.h, docs/HOME_AND_PALS.md) ----------
// el siguiente nivel de una linea: primero lo que no se arregla (linea mala, al maximo), luego las monedas. save()
// escribe "cn" antes que "upg": un corte entre las dos pierde el nivel, nunca lo regala
bool Pet::buyUpgrade(uint8_t line) {
  if (upgCheck(line, upgTier(line), coins) != UB_OK) return false;
  coins -= upgPriceNext(line, upgTiers[line]);
  upgTiers[line]++;
  save();
  return true;
}

// v4.20: comprar el siguiente espacio de la caja (4 -> BOX_SLOTS). save() escribe "cn" antes que "bcap"
bool Pet::buyBoxSlot() {
  if (boxSlotCheck(boxCap, badges, badges2, coins) != BSB_OK) return false;
  coins -= boxNextPrice(boxCap);
  boxCap++;
  save();
  return true;
}

void Pet::setBoxSlots(uint8_t n) {
  if (n < BOX_START_SLOTS) n = BOX_START_SLOTS;
  if (n > BOX_SLOTS) n = BOX_SLOTS;
  boxCap = n;
  prefs.putUChar("bcap", boxCap);
}

bool Pet::takeHomeEvt(HomeEvt &e) {
  return homeEvts.pop(e);
}

// ---------- los dos bichos juntos (v3.22) ----------
// Premios sin bono de vinculo, ni cuidado, ni monedas: solo JOY, con tope diario por bicho (uid + dia). Se actua
// sobre el hueco con slotRef (sin mover el foco: nunca anida un FocusGuard)
uint8_t Pet::palPerk(uint8_t slot, uint8_t joyGain, uint8_t dayMax, bool cheer) {
  uint32_t day = today();
  PetLife &l = slotRef(slot);
  if (!day || l.vacant || !l.uid || l.isEgg() || l.sleeping || l.busyEnding()) return 0;
  PalSlot &c = palSlots[slot & 1];
  palRoll(c, l.uid, day);
  uint8_t &paid = cheer ? c.cheersPaid : c.playsPaid;
  if (paid >= dayMax) return 0;
  uint8_t before = l.joy;
  l.joy = clamp100(l.joy + joyGain);
  if (paid < 255) paid++;
  pendingSave = true;
  return (uint8_t)(l.joy - before);
}

uint8_t Pet::palPlayPerk(uint8_t slot) { return palPerk(slot, PAL_PLAY_JOY, PAL_PLAY_PAY_DAY, false); }

uint8_t Pet::palCheerPerk(uint8_t slot) { return palPerk(slot, PAL_CHEER_JOY, PAL_CHEER_DAY, true); }

// una escena de juego o un animo vistos (cuenten o no para el premio): la medalla Companeros de juego
void Pet::palSceneSeen() {
  pmBump(pm, MD_PLAYMATES);
  pendingSave = true;
}

// "pal" si cambio (los contadores diarios de cada hueco)
bool Pet::savePal() {
  PalSave u;
  memset(&u, 0, sizeof(u));
  memcpy(u.slot, palSlots, sizeof(u.slot));
  palSeal(u);
  if (palHave && memcmp(&u, &palSaved, sizeof(u)) == 0) return true;
  static const PalSlot zero[PAL_SLOTS] = {};
  if (!palHave && !memcmp(u.slot, zero, sizeof(zero))) return true;  // nada que contar y nada escrito
  if (prefs.putBytes("pal", &u, sizeof(u)) != sizeof(u)) return false;
  palSaved = u;
  palHave = true;
  return true;
}

void Pet::dbgSetUpgTier(uint8_t line, uint8_t tier) {
  if (line >= UPG_LINES) return;
  upgTiers[line] = tier > UPG_TIERS ? UPG_TIERS : tier;
  pendingSave = true;
}

// los contadores del hueco del foco. Son de un bicho (su uid): si el hueco tiene otro, empiezan de cero
UpgSlot *Pet::upgSlotNow() {
  if (isEgg() || !uid) return nullptr;
  uint8_t s = focusSlot & 1;
  UpgSlot &u = upgSlots[s];
  if (u.uid != uid) {
    memset(&u, 0, sizeof(u));
    u.uid = uid;
    gymMin[s] = 0;
  }
  return &u;
}

// la cuenta de la noche vuelve a 0: se duerme, o se despierta (sin tocar los contadores de otro bicho)
void Pet::upgSleepReset() {
  UpgSlot &u = upgSlots[focusSlot & 1];
  if (uid && u.uid == uid) u.sleptMin = 0;
}

// un minuto despierto del foco con el gimnasio y el juguete (FR-HOME.2 y .3), en vivo (tick) o apagado (syncHome,
// live = false: sin eventos). day = el dia de ese minuto (0 sin reloj: nada). No es cuidado: ni racha, ni
// vinculo, ni monedas
void Pet::homeMinute(int h, uint32_t day, bool live, uint32_t epoch) {
  uint8_t g = upgTier(UPG_GYM), t = upgTier(UPG_TOY);
  if (!g && !t) return;
  if (!day || h < 0 || nightHour(h)) return;  // ni sin reloj ni de noche (de SLEEPY_HOUR a WAKE_HOUR)
  if (isEgg() || vacant || sleeping || busyEnding() || evolving() || starterPick) return;
  if (live && nightHold) return;  // un juego, combate, encuentro o movimiento de la caja abierto
  UpgSlot *u = upgSlotNow();
  if (!u) return;
  if (u->day != day) {  // dia nuevo: los topes vuelven a 0
    u->day = day;
    u->gymGains = 0;
    u->toyPlays = 0;
  }
  uint8_t s = focusSlot & 1;
  // gimnasio: cuenta los minutos con todo >= GYM_NEED_MIN; cada GYM_EVERY_MIN, +1 al mas bajo bajo el techo
  if (g && u->gymGains < GYM_DAY_MAX[g] && lowestStat() >= GYM_NEED_MIN && !gymsRunning(gymSess[s], uid)) {  // (en pausa con sesion)
    int8_t st = gymPick(trAtk, trDef, trSpe, GYM_CAP[g]);
    if (st >= 0 && ++gymMin[s] >= GYM_EVERY_MIN[g]) {
      gymMin[s] = 0;
      uint8_t &tr = st == 0 ? trAtk : st == 1 ? trDef : trSpe;
      uint16_t v = (uint16_t)tr + 1;
      tr = v > 100 ? 100 : (uint8_t)v;
      eneDrop(GYM_ENE_COST, GAME_FLOOR, epoch);  // (v3.33: la bebida)
      u->gymGains++;
      pendingSave = true;
      if (live) homeEvts.push(HE_GYM, s, (uint8_t)st);  // (el "+1 ATK" ya lo pone fxTrainW)
    }
  }
  // juguete: con poca alegria, de vez en cuando juega solo
  if (t && u->toyPlays < TOY_DAY_MAX[t] && joy < TOY_JOY_BELOW && random(100) < TOY_PLAY_CHANCE) {
    uint8_t before = joy;
    joy = clamp100(joy + TOY_JOY[t]);
    u->toyPlays++;
    pendingSave = true;
    if (live) homeEvts.push(HE_TOY, s, (uint8_t)(joy - before));
  }
}

// "upg" si cambio (los niveles y los contadores de cada hueco)
bool Pet::saveUpg() {
  UpgSave u;
  memset(&u, 0, sizeof(u));
  memcpy(u.tier, upgTiers, sizeof(u.tier));
  memcpy(u.slot, upgSlots, sizeof(u.slot));
  upgSeal(u);
  if (upgHave && memcmp(&u, &upgSaved, sizeof(u)) == 0) return true;
  if (prefs.putBytes("upg", &u, sizeof(u)) != sizeof(u)) return false;
  upgSaved = u;
  upgHave = true;
  return true;
}

// ---------- usar los muebles a mano (furn_use.h) ----------
// el bicho del hueco s puede usar un mueble: nacido, despierto, sin final ni evolucion y sin otra sesion
uint8_t Pet::furnPetWhy(uint8_t s) const {
  const PetLife &l = home(s);
  if (l.isVacant() || !l.hatched()) return FU_NOPET;
  if (l.busyEnding() || l.evolving()) return FU_BUSY;
  if (l.sleeping) return FU_ASLEEP;
  if (gymSessOn(s)) return FU_TRAINING;
  return FU_OK;
}

// el juguete tocado: +TOY_TAP_JOY[nivel] y la espera de TOY_TAP_WAIT_MIN (de ese bicho, solo RAM). No es cuidado
uint8_t Pet::toyTap(uint8_t s, uint32_t ms, uint8_t *joyOut) {
  s &= 1;
  if (joyOut) *joyOut = 0;
  uint8_t t = upgTier(UPG_TOY);
  if (!t) return FU_NONE;
  uint8_t w = furnPetWhy(s);
  if (w != FU_OK) return w;
  PetLife &l = slotRef(s);
  if (toyTapUid[s] == l.uid && toyTapWaiting(toyTapHave[s], toyTapMs[s], ms)) return FU_WAIT;
  uint8_t before = l.joy;
  l.joy = clamp100(l.joy + toyTapJoy(t));
  toyTapHave[s] = true;
  toyTapUid[s] = l.uid;
  toyTapMs[s] = ms;
  pendingSave = true;
  if (joyOut) *joyOut = (uint8_t)(l.joy - before);
  return FU_OK;
}

uint8_t Pet::gymSessCan(uint8_t s) const {
  uint8_t t = upgTier(UPG_GYM);
  if (!t) return FU_NONE;
  uint8_t w = furnPetWhy(s);
  if (w != FU_OK) return w;
  if (!lastSeenEpoch) return FU_NOCLOCK;
  const PetLife &l = home(s);
  uint8_t c = gymsCheck(t, l.trAtk, l.trDef, l.trSpe, l.energy);
  if (c != FU_OK) return c;
  return gymsTooLate(gymsMinToBed(lastSeenEpoch)) ? (uint8_t)FU_LATE : (uint8_t)FU_OK;  // casi a la hora de dormir
}

void Pet::gymSessRebase(uint32_t oldNow, uint32_t now) {
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    GymSess &g = gymSess[s];
    uint32_t t = g.lastTick, e = g.endEpoch;
    gymsRebase(g, oldNow, now);
    if (g.lastTick != t || g.endEpoch != e) pendingSave = true;
  }
}

uint8_t Pet::gymSessStart(uint8_t s, uint8_t hours) {
  s &= 1;
  if (!gymsHoursOk(hours)) return FU_BAD;
  uint8_t w = gymSessCan(s);
  if (w != FU_OK) return w;
  if (!gymHourFits(hours)) return FU_LATE;  // pasaria de la hora de dormirse
  gymsBegin(gymSess[s], home(s).uid, lastSeenEpoch, hours);
  pendingSave = true;
  return FU_OK;
}

// la sesion del hueco s hasta epoch, sobre su bicho (sin mover el foco). Se corta si ya no puede seguir
void Pet::gymSessStepOf(uint8_t s, uint32_t epoch) {
  GymSess &g = gymSess[s & 1];
  if (g.state != GS_RUN || !epoch) return;
  PetLife &l = slotRef(s);
  uint8_t t = upgTier(UPG_GYM);
  if (!t || l.isVacant() || !l.hatched() || l.uid != g.uid || l.sleeping || l.busyEnding()) {
    gymsEnd(g, GSE_CANCEL);
    pendingSave = true;
    return;
  }
  uint8_t *tr[3] = { &l.trAtk, &l.trDef, &l.trSpe };
  DrinkRef dk = drinkRefOf(s);  // v3.33: con la Bebida energetica, los cobros del toque bajan menos (o nada)
  uint8_t pts = gymsAdvance(g, epoch, GYM_CAP[t], tr, l.energy, &dk);
  if (pts || g.state != GS_RUN) pendingSave = true;
}

void Pet::gymSessMinute(uint32_t epoch) { gymSessStepOf(focusSlot, epoch); }

bool Pet::gymSessStop(uint8_t s) {
  s &= 1;
  if (!gymSessOn(s)) return false;
  gymSessStepOf(s, lastSeenEpoch);  // lo que ya tocaba cuenta
  gymsEnd(gymSess[s], GSE_STOP);
  pendingSave = true;
  return true;
}

bool Pet::gymSessOn(uint8_t s) const {
  const PetLife &l = home(s);
  return gymsRunning(gymSess[s & 1], l.uid) && l.hatched() && !l.sleeping && !l.busyEnding() && upgTier(UPG_GYM);
}

uint16_t Pet::gymSessMinLeft(uint8_t s) const {
  return gymSessOn(s) && lastSeenEpoch ? gymsMinLeft(gymSess[s & 1], lastSeenEpoch) : 0;
}

bool Pet::takeGymSummary(uint8_t s, GymSess *out) {
  GymSess &g = gymSess[s & 1];
  if (g.state != GS_DONE) return false;
  g.state = GS_NONE;
  pendingSave = true;
  if (home(s).uid != g.uid) return false;  // (ya no es su bicho: se olvida)
  if (out) *out = g;
  return true;
}

void Pet::gymSessSweep() {
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    GymSess &g = gymSess[s];
    const PetLife &l = home(s);
    if (g.state == GS_RUN && (!upgTier(UPG_GYM) || l.isVacant() || !l.hatched() || l.uid != g.uid || l.sleeping ||
                              l.busyEnding())) {
      gymsEnd(g, GSE_CANCEL);
      pendingSave = true;
    }
    if (g.state == GS_DONE && l.uid != g.uid) {  // el resumen de un bicho que ya no esta
      g.state = GS_NONE;
      pendingSave = true;
    }
  }
}

// "gyms" si cambio. Sin nada escrito y sin sesiones, ni se crea
bool Pet::saveGyms() {
  GymsSave u;
  memset(&u, 0, sizeof(u));
  memcpy(u.s, gymSess, sizeof(u.s));
  gymsSeal(u);
  if (gymsHave && memcmp(&u, &gymsSaved, sizeof(u)) == 0) return true;
  if (!gymsHave && gymSess[0].state == GS_NONE && gymSess[1].state == GS_NONE) return true;
  if (prefs.putBytes("gyms", &u, sizeof(u)) != sizeof(u)) return false;
  gymsSaved = u;
  gymsHave = true;
  return true;
}

// ---------- la Bebida energetica (v3.33, drink.h) ----------
// el bicho del hueco s puede tomarla: nacido, sin final, despierto y con hora (entrenando, si: es para eso)
uint8_t Pet::drinkWhy(uint8_t s) const {
  const PetLife &l = home(s);
  if (!items[IT_EDRINK]) return DRW_NONE;
  if (l.isVacant() || !l.hatched()) return DRW_NOPET;
  if (l.busyEnding()) return DRW_BUSY;
  if (l.sleeping) return DRW_ASLEEP;
  if (!eggClockKnown(lastSeenEpoch)) return DRW_NO_CLOCK;
  return DRW_OK;
}

// la bebida del bicho del hueco s (la de otro bicho que estuvo en el hueco no cuenta)
DrinkRef Pet::drinkRefOf(uint8_t s) {
  s &= 1;
  const PetLife &l = home(s);
  const DrinkSlot &d = drinkSlots[s];
  bool mine = d.start && l.uid && d.uid == l.uid && l.hatched();
  return DrinkRef{ mine ? d.start : 0u, &drinkAcc[s] };
}

uint8_t Pet::drinkPhaseOf(uint8_t s) const {
  const PetLife &l = home(s);
  const DrinkSlot &d = drinkSlots[s & 1];
  if (!d.start || !l.uid || d.uid != l.uid || !l.hatched()) return DRK_NONE;
  return drinkPhase(d.start, lastSeenEpoch);
}

uint16_t Pet::drinkMinLeftOf(uint8_t s) const {
  return drinkPhaseOf(s) == DRK_NONE ? 0 : drinkMinLeft(drinkSlots[s & 1].start, lastSeenEpoch);
}

uint16_t Pet::drinkPhaseMinLeftOf(uint8_t s) const {
  return drinkPhaseOf(s) == DRK_NONE ? 0 : drinkPhaseMinLeft(drinkSlots[s & 1].start, lastSeenEpoch);
}

// lo que baja de verdad la ENE del foco por una bajada d a la hora now: nada en la 1.a hora, un tercio (con su
// resto) en las 2 siguientes, d sin bebida
uint8_t Pet::eneCut(uint8_t d, uint32_t now) {
  DrinkRef r = drinkRefOf(focusSlot);
  return drinkCut(drinkPhase(r.start, now ? now : lastSeenEpoch), *r.acc, d);
}

// TODA bajada de ENE de un bicho de casa pasa por aqui (el foco): la bebida y luego el suelo fl
void Pet::eneDrop(uint8_t d, uint8_t fl, uint32_t now) {
  energy = dropTo(energy, eneCut(d, now), fl);
}

void Pet::drinkClear(uint8_t s) {
  s &= 1;
  if (!drinkSlots[s].start && !drinkSlots[s].uid) return;
  memset(&drinkSlots[s], 0, sizeof(drinkSlots[s]));
  drinkAcc[s] = 0;
  pendingSave = true;
}

void Pet::drinkRebase(uint32_t oldNow, uint32_t now) {
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    uint32_t st = drinkSlots[s].start, n = ::drinkRebase(st, oldNow, now);
    if (n != st) {
      drinkSlots[s].start = n;
      pendingSave = true;
    }
  }
}

// "edrk" si cambio. Sin nada escrito y sin bebidas, ni se crea. Una bebida acabada se queda escrita tal cual
// (es solo una hora pasada): se borra al tomar otra, al ir a la caja o al morirse
bool Pet::saveDrink() {
  DrinkSave u;
  memset(&u, 0, sizeof(u));
  memcpy(u.s, drinkSlots, sizeof(u.s));
  drinkSeal(u);
  if (drinkHave && memcmp(&u, &drinkSaved, sizeof(u)) == 0) return true;
  if (!drinkHave && !drinkSlots[0].start && !drinkSlots[1].start) return true;
  if (prefs.putBytes("edrk", &u, sizeof(u)) != sizeof(u)) return false;
  drinkSaved = u;
  drinkHave = true;
  return true;
}

void Pet::chooseMap(uint8_t n) {
  if (n && !ownsMap(n)) return;
  yardChosen = n;
  save();
}

// ---------- viajes y coleccion (Y5) ----------
static_assert(TRV_DESTS <= YARD_MAPS, "travel.h: los destinos de viaje salen de los mapas del patio");
static_assert(TRV_POOL_ID[0] == IT_GOLDEN && TRV_POOL_ID[1] == IT_CAKE && TRV_POOL_ID[2] == IT_PROTEIN &&
                TRV_POOL_ID[3] == IT_IRON && TRV_POOL_ID[4] == IT_CARBOS && TRV_POOL_ID[5] == IT_RARECANDY &&
                TRV_POOL_ID[6] == IT_REVIVE && TRV_POOL_ID[7] == IT_BALL && TRV_POOL_ID[8] == IT_BERRY_R &&
                TRV_POOL_ID[9] == IT_LURE && TRV_POOL_ID[10] == IT_EDRINK && TRV_POOL_N == 11 &&
                TRV_POOL_BERRY == IT_BERRY_R && TRV_BERRY_COLORS == 6 && IT_BERRY_O == IT_BERRY_R + 5,
              "travel.h: los ids de objeto son los de pet.h");

uint8_t Pet::souvenirCount() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < SOUV_COUNT; i++) n += (uint8_t)((souvOwned >> i) & 1);
  return n;
}

void Pet::setSouvenirMask(uint64_t mask) {
  mask &= SOUV_ALL;
  for (uint8_t i = 0; i < SOUV_COUNT; i++) {
    bool had = (souvOwned >> i) & 1, want = (mask >> i) & 1;
    if (want && !had) souvDate[i] = lastSeenEpoch;
    if (!want) souvDate[i] = 0;
  }
  souvOwned = mask;
  save();
}

bool Pet::canTravel(uint8_t slot, uint8_t dest, uint8_t tier) const {
  return slot < BOX_SLOTS && boxIsPet(slot) && trvSlot == TRV_NONE && tier < TRV_TIERS && ownsMap(dest) &&
         eggClockKnown(lastSeenEpoch);  // sin hora no se sabe cuando vuelve
}

// la entrada "trv" entera, de una vez (un solo putBytes: o esta o no esta)
bool Pet::travelPersist() {
  uint8_t t[16] = { trvSlot, trvDest, trvTier, 1 };
  memcpy(t + 4, &trvUid, 4);
  memcpy(t + 8, &trvStart, 4);
  memcpy(t + 12, &trvSeed, 4);
  return prefs.putBytes("trv", t, sizeof(t)) == sizeof(t);
}

bool Pet::startTravel(uint8_t slot, uint8_t dest, uint8_t tier) {
  if (!canTravel(slot, dest, tier)) return false;
  trvSlot = slot;
  trvDest = dest;
  trvTier = tier;
  trvUid = boxRec[slot].uid;
  trvStart = lastSeenEpoch;
  trvSeed = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
  if (!travelPersist()) {
    trvSlot = TRV_NONE;
    return false;
  }
  Serial.printf("travel: slot %u -> map %u tier %u seed %08lx\n", slot, dest, tier, (unsigned long)trvSeed);
  return true;
}

void Pet::travelCancel() {
  trvSlot = TRV_NONE;
  prefs.remove("trv");
}

void Pet::travelCheck() {
  if (trvSlot == TRV_NONE || travelTimeLeft(trvStart, trvTier, lastSeenEpoch) > 0) return;
  travelComplete();
}

// Volver. Orden de escritura para un corte de luz (nunca se duplican monedas):
//   1. el registro del bicho con su crecimiento (writeSlot, sellado);
//   2. se borra "trv" (el viaje deja de existir);
//   3. save(): monedas, mochila, coleccion y, al final, el resultado sin ver ("trvR").
// Corte entre 1 y 2: al arrancar el viaje sigue y se completa otra vez: el bicho gana el crecimiento DOS
// veces (peor caso aceptado; el sorteo es el mismo y el premio del jugador solo se cobra una vez).
// Corte entre 2 y 3: el jugador pierde el premio de ese viaje (monedas, objeto, recuerdo), nunca lo cobra
// dos veces. Corte dentro de 3: parte del premio (cada clave es atomica) y quiza sin aviso.
void Pet::travelComplete() {
  uint8_t k = trvSlot;
  if (k >= BOX_SLOTS || !boxIsPet(k) || boxRec[k].uid != trvUid) {  // el bicho ya no esta (BOXCLR)
    travelCancel();
    return;
  }
  TravelResult r = travelRoll(trvSeed, trvDest, trvTier, souvOwned);
  PetRecord rec = boxRec[k];
  r.valid = 1;
  r.speciesId = rec.speciesId;
  r.shiny = (rec.flags & REC_SHINY) ? 1 : 0;
  memcpy(r.nick, rec.nick, sizeof(r.nick));
  r.nick[sizeof(r.nick) - 1] = 0;
  r.lvBefore = levelFor(rec.growMin);
  rec.growMin += r.growMin;  // la evolucion no se mira: hiberna y se mira al despertarlo (como cualquiera de la caja)
  r.lvAfter = levelFor(rec.growMin);
  Serial.printf("travel: back slot %u map %u tier %u seed %08lx rolls item=%u souv=%u -> item=%d souv=%d dup=%d coins=%u grow=+%u lv %u->%u\n",
                k, r.dest, r.tier, (unsigned long)r.seed, r.rollItem, r.rollSouv,
                r.item == TRV_NONE ? -1 : r.item, r.souvenir == TRV_NONE ? -1 : r.souvenir, r.dup, r.coins, r.growMin,
                r.lvBefore, r.lvAfter);
  if (!writeSlot(k, rec)) return;  // 1. (no se pudo: el viaje sigue y se reintenta en el siguiente minuto)
  travelCancel();                  // 2.
  r.coins = addCoins(r.coins, false);
  if (r.dupCoins > r.coins) r.dupCoins = r.coins;
  if (r.item != TRV_NONE) {
    if (items[r.item] >= itemCap(r.item)) r.itemLost = 1;
    else items[r.item]++;
  }
  if (r.souvenir != TRV_NONE && !r.dup) {
    souvOwned |= souvBit(r.souvenir);
    souvDate[r.souvenir] = lastSeenEpoch;
  }
  // v4.19: huevo de viaje del tipo del destino (10 / 25 / 50 %)
  uint32_t ts = r.seed ^ 0x4E99A71Bu;
  if ((trvNext(&ts) % 100) < TRV_EGG_PCT[r.tier]) {
    int16_t ed = pickTravelEggSpecies(r.dest);
    if (ed > 0) {
      r.eggDex = ed;
      if (items[IT_EGG] >= EGG_MAX) {
        r.eggLost = 1;
      } else {
        items[IT_EGG]++;
        bool sh = (trvNext(&ts) % shinyOdds(false)) == 0;
        kegPush(ed, sh, EGO_TRAVEL, false);
      }
    }
  }
  // v4.19: Fragmento Fosil (10 / 20 / 35 %)
  if ((trvNext(&ts) % 100) < TRV_SHARD_PCT[r.tier]) {
    r.shard = 1;
    addFossilShard(false);
  }
  // v4.19: desbloqueos por recuerdos nuevos antes de tirar cebos extra de viajes de 6 h
  checkUnlocks();
  if (r.tier == TRV_TIERS - 1) {
    if ((unlocks & UNLK_LEG1) && (trvNext(&ts) % 100) < LEGEND_LURE_TRIP6_PCT) {
      if (items[IT_LEGEND_LURE] < itemCap(IT_LEGEND_LURE)) {
        items[IT_LEGEND_LURE]++;
        r.bonusLure = IT_LEGEND_LURE;
      }
    } else if ((unlocks & UNLK_PSEUDO) && (trvNext(&ts) % 100) < DRAGON_LURE_TRIP6_PCT) {
      if (items[IT_DRAGON_LURE] < itemCap(IT_DRAGON_LURE)) {
        items[IT_DRAGON_LURE]++;
        r.bonusLure = IT_DRAGON_LURE;
      }
    }
  }
  trvResult = r;
  trvResPending = true;
  pmBump(pm, MD_TRIPS);  // v3.4 ("trv" ya se borro en 2: un corte no lo repite)
  save();  // 3.
  encTravelRoll(TRV_MIN[trvTier < TRV_TIERS ? trvTier : 0] / 60, r.dest);  // v4.19: usa el mapa del destino
}

bool Pet::takeTravelResult(TravelResult *out) {
  if (!trvResPending) return false;
  if (out) *out = trvResult;
  trvResPending = false;
  trvResult.valid = 0;
  pendingSave = true;  // el loop lo borra de la NVS con la pantalla atenuada (un corte antes: el aviso vuelve)
  return true;
}

void Pet::dbgTravelElapsed(uint32_t min) {
  if (trvSlot == TRV_NONE) return;
  uint32_t back = min * 60;
  trvStart = trvStart > back + EGG_EPOCH_MIN ? trvStart - back : EGG_EPOCH_MIN;
  travelPersist();
  travelCheck();
}

void Pet::travelFinishNow() {
  if (trvSlot == TRV_NONE) return;
  dbgTravelElapsed(TRV_MIN[trvTier]);
}

// el premio del jefe de hoy, a la NVS antes que nada de lo que paga. Un dia nuevo empieza con las
// mascaras a 0 y despues el dia ("stM" y "stH" antes que "stD"): un corte entre ellas deja el dia de ayer con
// alguna mascara ya vacia (como mucho se pierde un premio de hoy), nunca la mascara de ayer con el dia de hoy
// (que dejaria sin pagar) ni la de hoy con el dia de ayer (que se volveria a pagar). Si la escritura no llega,
// no se paga. stage es el indice unico: 0-7 marca "stM", 8-15 (backlog #7) marca "stH"
bool Pet::payStageDay(uint8_t stage) {
  if (stage >= STAGE_ALL) return false;
  uint32_t d = today();
  if (stageDay != d) {
    if (stageMask && !prefs.putUChar("stM", 0)) return false;
    stageMask = 0;
    if (stageMaskH && !prefs.putUChar("stH", 0)) return false;
    stageMaskH = 0;
    if (!prefs.putUInt("stD", d)) return false;
    stageDay = d;
  }
  bool hard = stage >= STAGE_COUNT;
  uint8_t mask = (uint8_t)((hard ? stageMaskH : stageMask) | (1u << (hard ? stage - STAGE_COUNT : stage)));
  if (!prefs.putUChar(hard ? "stH" : "stM", mask)) return false;
  (hard ? stageMaskH : stageMask) = mask;
  return true;
}

// Fin de un estadio. Orden de escritura (corte de luz): 1. la medalla ("bdg", o "bdg2" en un experto),
// 2. el premio de hoy marcado ("stD"/"stM", o "stH" en un experto), 3. cada bicho de la caja del equipo, sellado en su hueco (writeSlot: la copia
// en RAM solo cambia si la escritura llego), 4. save(): el de casa y el objeto envuelto. Un corte
// puede dejar parte del premio sin dar (un bicho de la caja si y el siguiente no), nunca pagarlo dos
// veces el mismo dia ni dejar un hueco danado.
StageReward Pet::stageDone(uint8_t stage, bool cleared, const uint32_t *uids, uint8_t n) {
  StageReward res = { false, false, (uint8_t)IT_COUNT, (uint8_t)IT_COUNT, 0, 0, 0 };
  res.joy = practiceJoy();  // gane o pierda, una vez por hora (0 con huevo, casa vacia o final)
  if (cleared && stage < STAGE_ALL) {
    // backlog #7: un gimnasio experto (8-15) guarda su medalla en "bdg2" y paga con sus numeros de tuning.h
    const bool hard = stage >= STAGE_COUNT;
    const uint16_t growAdd = hard ? HARD_GROW_MIN : STAGE_GROW_MIN;
    const uint8_t bondAdd = hard ? HARD_BOND : STAGE_BOND;
    if (!hasBadge(stage)) {
      res.newBadge = true;
      if (hard) {
        badges2 |= (uint8_t)(1u << (stage - STAGE_COUNT));
        prefs.putUChar("bdg2", badges2);  // 1. la medalla: abre el siguiente experto
      } else {
        badges |= (uint8_t)(1u << stage);
        prefs.putUChar("bdg", badges);  // 1. la medalla: abre el siguiente estadio
      }
    }
    // monedas (Y4): la primera vez, fuera del tope; las repeticiones, una por estadio y dia (la marca
    // del premio del jefe) y dentro del tope. Si la marca no se pudo escribir, no se paga
    bool repeat = !res.newBadge && stageRewardReady(stage);
    if (res.newBadge) res.coins = addCoins(hard ? ECO_HARD_FIRST : ECO_STAGE_FIRST, false);
    if (stageRewardReady(stage) && payStageDay(stage)) {  // 2.
      res.paid = true;
      if (repeat) res.coins = addCoins(hard ? ECO_HARD_REPEAT : ECO_STAGE_REPEAT, true);
      if (n > TEAM_MAX) n = TEAM_MAX;
      for (uint8_t i = 0; uids && i < n; i++) {
        uint32_t id = uids[i];
        bool dup = false;
        for (uint8_t j = 0; j < i; j++) dup |= (uids[j] == id);
        if (!id || dup) continue;
        int8_t k = teamSlotOf(id);
        if (teamIsHome(k)) {  // v3.0: el de ese hueco de casa
          FocusGuard g(*this, teamHomeSlot(k));
          if (!g.ok) continue;
          if (busyEnding()) continue;  // se esta muriendo o despidiendo: nada que crecer
          growMin += growAdd;          // las subidas de nivel las ve la UI (fx.h); la evolucion, el boton
          bond = clamp100(bond + bondAdd);  // fuera del tope diario de addBond (las medallas, en el save())
          res.pets++;
        } else if (k >= 0) {
          // 3. hiberna, pero el premio lo recibe igual: crece y su nivel puede pasar el de su
          // evolucion. Evoluciona al despertar (canEvolveNow mira el nivel; fromRecord borra el
          // "mantener forma") y cuenta para las medallas del jugador al despertar (medalsUpdate)
          PetRecord r = boxRec[k];
          r.growMin += growAdd;
          r.bond = clamp100(r.bond + bondAdd);
          if (writeSlot((uint8_t)k, r)) res.pets++;
        }
      }
      // el objeto del jefe (seguro: sale siempre); un experto da HARD_LOOT_N, cada uno con su tirada.
      // Con los huecos de casa vacios no hay quien abra un regalo: a la mochila con su aviso (como
      // unwrapGifts). Con un huevo, espera envuelto a que nazca
      uint8_t loot = hard ? HARD_LOOT_N : 1;
      for (uint8_t i = 0; i < loot; i++) {
        uint8_t it = rollBattleItem();
        if (i == 0) res.item = it;
        else res.item2 = it;
        if (homeVacant() == HOME_SLOTS) giveFound(it);
        else giveGift(it);
      }
      // v4.19: cebos especiales extra al vencer el Gimnasio Dragon o gimnasios expertos (una vez desbloqueados)
      if ((stage == PSEUDO_GYM_IDX || hard) && (unlocks & UNLK_PSEUDO) && random(100) < DRAGON_LURE_GYM_PCT) {
        giveFound(IT_DRAGON_LURE, true);
      }
      if (hard && (unlocks & UNLK_LEG1) && random(100) < LEGEND_LURE_HARD_PCT) {
        giveFound(IT_LEGEND_LURE, true);
      }
    }
    checkUnlocks();  // v4.19: Gimnasio Dragon (UNLK_PSEUDO) y tramos de legendarios (UNLK_LEG1/2/3)
  }
  save();              // 4. fin de una pantalla de juego: se guarda ya
  return res;
}

static_assert(PD_IT_GOLDEN == IT_GOLDEN && PD_IT_PROTEIN == IT_PROTEIN && PD_IT_IRON == IT_IRON &&
                  PD_IT_CARBOS == IT_CARBOS && PD_IT_CAKE == IT_CAKE && PD_IT_BERRY0 == IT_BERRY_R &&
                  PD_IT_EDRINK == IT_EDRINK,
              "playdate.h: PD_IT_* deben coincidir con IT_* de pet.h");

bool Pet::saveLinkDay() {
  linkDaySeal(linkDay);
  return prefs.putBytes("lnk", &linkDay, sizeof(linkDay)) == sizeof(linkDay);
}

// Fin de una cita de juego 1v1 (docs/LINK.md §4). Orden seguro ante corte de luz:
// 1. marca el tope diario en "lnk" (9 B) antes de pagar; si falla, no paga.
// 2. aplica +JOY (si casa), +BOND y +GROW_MIN al bicho elegido (escribiendo el hueco si es de la caja).
// 3. regala 1 objeto gratis (envuelto en casa o directo a mochila si casa vacia/cola llena).
// 4. tirada de Huevo de amistad (EGO_FRIEND) segun el vinculo del bicho amigo.
// 5. save() o pendingSave si deferSave (mientras la radio ESP-NOW sigue activa).
Pet::PlaydateReward Pet::playdateDone(uint32_t petUid, int16_t friendDex, uint8_t friendBond, uint8_t friendFavBerry,
                                      uint32_t rollSeed, bool deferSave) {
  PlaydateReward res = { false, 0, 0, 0, (uint8_t)IT_COUNT, 0, false };
  uint32_t day = today();
  linkDayRollover(linkDay, day);
  if (linkDay.playdatesToday >= PLAYDATE_REWARD_CAP_DAY) return res;

  LinkDaySave nextDay = linkDay;
  nextDay.playdatesToday++;
  linkDaySeal(nextDay);
  if (prefs.putBytes("lnk", &nextDay, sizeof(nextDay)) != sizeof(nextDay)) return res;
  linkDay = nextDay;
  res.rewarded = true;

  // premio al bicho elegido (casa o caja)
  int8_t k = petUid ? teamSlotOf(petUid) : -1;
  if (teamIsHome(k)) {
    FocusGuard g(*this, teamHomeSlot(k));
    if (g.ok && !busyEnding()) {
      joy = clamp100(joy + PLAYDATE_JOY);
      bond = clamp100(bond + PLAYDATE_BOND);
      growMin += PLAYDATE_GROW_MIN;
      res.joy = PLAYDATE_JOY;
      res.bond = PLAYDATE_BOND;
      res.growMin = PLAYDATE_GROW_MIN;
    }
  } else if (k >= 0) {
    PetRecord r = boxRec[k];
    r.bond = clamp100(r.bond + PLAYDATE_BOND);
    r.growMin += PLAYDATE_GROW_MIN;
    if (writeSlot((uint8_t)k, r)) {
      res.bond = PLAYDATE_BOND;
      res.growMin = PLAYDATE_GROW_MIN;
    }
  }

  uint32_t rng = rollSeed ? rollSeed : 0x51A7BEEFu;
  uint32_t r1 = linkNextRng(rng);
  uint32_t r2 = linkNextRng(rng);
  uint32_t r3 = linkNextRng(rng);
  uint32_t r4 = linkNextRng(rng);
  uint32_t r5 = linkNextRng(rng);

  // regalo gratis (sin gastar mochila)
  uint8_t it = pdRollGift(friendFavBerry, r1 % 100u, r2);
  res.giftItem = it;
  if (homeVacant() == HOME_SLOTS) giveFound(it);
  else giveGift(it);

  // tirada de Huevo de amistad (lineal con el vinculo del bicho amigo)
  if ((r3 % 100u) < pdFriendEggChance(friendBond)) {
    int16_t eggDex = pdFriendEggSpecies(friendDex, r4);
    if (items[IT_EGG] < EGG_MAX) {
      items[IT_EGG]++;
      bool sh = (r5 % shinyOdds(false)) == 0;
      kegPush(eggDex, sh, EGO_FRIEND, false);
      res.friendEggDex = eggDex;
    } else {
      res.friendEggFull = true;
    }
  }

  if (deferSave) pendingSave = true;
  else save();
  return res;
}

// Fin de un combate multijugador 4v4 (docs/LINK.md §5). Orden seguro ante corte de luz:
// 1. marca el tope diario en "lnk" (9 B) antes de pagar; si falla, no paga.
// 2. aplica +GROW_MIN, +BOND a cada bicho del equipo (casa o caja) y +JOY a los de casa.
// 3. suma las monedas (fuera del tope de pasos/estadios; el combate ya tiene su tope de 3/dia).
// 4. save() o pendingSave si deferSave (mientras la radio ESP-NOW sigue activa).
Pet::PvpReward Pet::pvpBattleDone(bool won, const uint32_t *uids, uint8_t n, bool deferSave) {
  PvpReward res = { false, 0, 0, 0, 0, 0 };
  uint32_t day = today();
  linkDayRollover(linkDay, day);
  if (linkDay.battlesToday >= PVP_REWARD_CAP_DAY) return res;

  LinkDaySave nextDay = linkDay;
  nextDay.battlesToday++;
  linkDaySeal(nextDay);
  if (prefs.putBytes("lnk", &nextDay, sizeof(nextDay)) != sizeof(nextDay)) return res;
  linkDay = nextDay;
  res.rewarded = true;

  const uint16_t growAdd = won ? PVP_WIN_GROW_MIN : PVP_LOSS_GROW_MIN;
  const uint8_t bondAdd = won ? PVP_WIN_BOND : PVP_LOSS_BOND;
  const uint8_t joyAdd = won ? PVP_WIN_JOY : PVP_LOSS_JOY;
  const uint16_t coinAdd = won ? PVP_WIN_COINS : PVP_LOSS_COINS;

  if (n > TEAM_MAX) n = TEAM_MAX;
  for (uint8_t i = 0; uids && i < n; i++) {
    uint32_t id = uids[i];
    bool dup = false;
    for (uint8_t j = 0; j < i; j++) dup |= (uids[j] == id);
    if (!id || dup) continue;
    int8_t k = teamSlotOf(id);
    if (teamIsHome(k)) {
      FocusGuard g(*this, teamHomeSlot(k));
      if (!g.ok || busyEnding()) continue;
      growMin += growAdd;
      bond = clamp100(bond + bondAdd);
      joy = clamp100(joy + joyAdd);
      res.pets++;
      res.joy = joyAdd;
    } else if (k >= 0) {
      PetRecord r = boxRec[k];
      r.growMin += growAdd;
      r.bond = clamp100(r.bond + bondAdd);
      if (writeSlot((uint8_t)k, r)) res.pets++;
    }
  }
  res.bond = bondAdd;
  res.growMin = growAdd;
  res.coins = addCoins(coinAdd, false);

  if (deferSave) pendingSave = true;
  else save();
  return res;
}

// ---------- encuentros salvajes (v2.2, encounter.h) ----------
//
// "enc" (16 bytes, una entrada: o esta o no): dia de las tiradas, cuando salio, el salvaje (especie, nivel,
// entrenamiento), la mascara de tiradas del dia y sus flags (shiny, exclusivo, ganado). Las tiradas solo
// marcan el guardado (pasan en el tick o al contar pasos: save() congela ~1 s); pelear y lanzar la Poke Ball
// son toques y guardan al momento. Backlog #18: al salir un salvaje (encStart) y al fallar una tirada se escribe
// solo "enc" al momento (16 bytes, unas pocas veces al dia): un reinicio antes del guardado diferido no lo pierde
// ni repite la tirada base (las de pasear fallidas no escriben: pasan al contar pasos, que no escribe nunca). "enc" lleva a la vez el salvaje y la mascara de tiradas: una escritura, sin orden que cuidar.
// El fin (se fue a las 6 h) se recalcula del reloj al arrancar, y ganar/huir/capturar ya guardan al momento.

void Pet::encPersist() {
  uint8_t e[16] = { 0 };
  memcpy(e, &encDay, 4);
  memcpy(e + 4, &encSpawnAt, 4);
  memcpy(e + 8, &encDexV, 2);
  e[10] = encLv;
  e[11] = encRolled;
  e[12] = encFlags;
  memcpy(e + 13, encTr, 3);
  prefs.putBytes("enc", e, sizeof(e));
}

bool Pet::encActive() const { return encSpawnAt && !(encFlags & ENCF_WON) && encAlive(encSpawnAt, lastSeenEpoch); }

uint16_t Pet::encMinutesLeft() const { return encActive() ? ::encMinutesLeft(encSpawnAt, lastSeenEpoch) : 0; }

// alguien con quien pelear: el de casa nacido o alguien en la caja (dormido o de viaje tambien: el encuentro
// espera 6 h). Sin eso no se tira (la tirada se queda para luego)
bool Pet::encCanRoll() const { return !starterPick && (homeHatched() || boxHasPets()); }  // v3.0: cualquiera de casa

// v4.19: especie normal (comun o rara) del tipo del destino de viaje, con sesgo a lineas sin registrar
int16_t Pet::pickTravelEggSpecies(uint8_t dest) {
  static int16_t cand[DEX_COUNT];
  for (int pass = 0; pass < 2; pass++) {
    int n = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      if (!encBaseMatchesMap(d, dest)) continue;
      if (pass == 0 && !lineHasUnregistered(d)) continue;
      cand[n++] = d;
    }
    if (n > 0) return cand[random(n)];
  }
  return pickEggSpecies();  // respaldo si el mapa no tiene especies del tipo
}

// v4.19: suma un Fragmento Fosil; al llegar a SHARD_FORGE_N se consumen, se desbloquean los fosiles (1.a vez)
// y se forja 1 Cebo Fosil automaticamente
bool Pet::addFossilShard(bool saveNow) {
  if (items[IT_SHARD] < itemCap(IT_SHARD)) items[IT_SHARD]++;
  bool forged = false;
  if (items[IT_SHARD] >= SHARD_FORGE_N) {
    items[IT_SHARD] -= SHARD_FORGE_N;
    if (!(unlocks & UNLK_FOSSIL)) {
      unlocks |= UNLK_FOSSIL;
      unlockNewsMask |= UNLK_FOSSIL;
      prefs.putUChar("unlk", unlocks);
    }
    if (items[IT_FOSSIL_LURE] < itemCap(IT_FOSSIL_LURE)) items[IT_FOSSIL_LURE]++;
    shardForgedNews = true;
    forged = true;
    Serial.printf("shard: forjado Cebo Fosil (quedan %u fragmentos, %u cebos)\n",
                  items[IT_SHARD], items[IT_FOSSIL_LURE]);
  }
  if (saveNow) save();
  else pendingSave = true;
  return forged;
}

// v4.19: comprueba los hitos de desbloqueo de pseudo-legendarios y legendarios (T1/T2/T3) y regala 1 cebo al
// desbloquear cada tramo por primera vez
void Pet::checkUnlocks() {
  uint8_t before = unlocks;
  if (!(unlocks & UNLK_PSEUDO) && hasBadge(PSEUDO_GYM_IDX)) {
    unlocks |= UNLK_PSEUDO;
    unlockNewsMask |= UNLK_PSEUDO;
    if (items[IT_DRAGON_LURE] < itemCap(IT_DRAGON_LURE)) items[IT_DRAGON_LURE]++;
  }
  uint8_t souv = souvenirCount();
  uint8_t bdg = badgeCount();
  uint8_t hbdg = hardBadgeCount();
  if (!(unlocks & UNLK_LEG1) && souv >= LEG_T1_SOUV && bdg >= LEG_T1_BADGES) {
    unlocks |= UNLK_LEG1;
    unlockNewsMask |= UNLK_LEG1;
    if (items[IT_LEGEND_LURE] < itemCap(IT_LEGEND_LURE)) items[IT_LEGEND_LURE]++;
  }
  if (!(unlocks & UNLK_LEG2) && souv >= LEG_T2_SOUV && bdg >= LEG_T2_BADGES) {
    unlocks |= UNLK_LEG2;
    unlockNewsMask |= UNLK_LEG2;
    if (items[IT_LEGEND_LURE] < itemCap(IT_LEGEND_LURE)) items[IT_LEGEND_LURE]++;
  }
  if (!(unlocks & UNLK_LEG3) && souv >= LEG_T3_SOUV && hbdg >= LEG_T3_HARD) {
    unlocks |= UNLK_LEG3;
    unlockNewsMask |= UNLK_LEG3;
    if (items[IT_LEGEND_LURE] < itemCap(IT_LEGEND_LURE)) items[IT_LEGEND_LURE]++;
  }
  if (unlocks != before) {
    prefs.putUChar("unlk", unlocks);
    pendingSave = true;
    Serial.printf("unlocks: %02x -> %02x\n", before, unlocks);
  }
}

// countsAsDaily: la base, el viaje y ENC cierran esas tiradas del dia; los de pasear no (v3.11)
void Pet::encStart(int16_t dex, uint32_t rng, bool countsAsDaily, uint8_t mapOverride, uint8_t mapMatchPct,
                   uint8_t forceSpecial, bool useUnlockMask) {
  uint8_t map = (mapOverride >= 1 && mapOverride <= YARD_MAPS) ? mapOverride : yardMapWanted();
  uint8_t mask = useUnlockMask ? unlocks : 0;
  bool unreg[ENC_SPECIAL_MAX] = { false };
  const bool *unregPtr = nullptr;
  if (forceSpecial != ENC_SP_NONE) {
    int16_t list[ENC_SPECIAL_MAX];
    uint8_t n = encListSpecial(forceSpecial, mask, list, ENC_SPECIAL_MAX);
    for (uint8_t i = 0; i < n; i++) unreg[i] = lineHasUnregistered(list[i]);
    unregPtr = unreg;
  }
  EncWild w = encRollWild(map, badges, rng, badges2, mask, mapMatchPct, forceSpecial, unregPtr);
  if (dex >= 1 && dex <= DEX_COUNT) {  // serie ENC <dex>: esa especie, al nivel del sorteo
    w.dex = dex;
    w.exclusive = DEX_TBL[DEX_TBL[dex].base].rarity == R_ENCUENTRO;
    // v4.13: el nivel, otra vez con el tope de ESA especie (80 normal, 90 legendario), no el de la sorteada
    w.level = encRollLevel(encLevelCenter(badges, badges2), rng, encLevelCap(DEX_TBL[dex].base));
  }
  encDexV = w.dex;
  encLv = w.level;
  encTr[0] = w.tAtk;
  encTr[1] = w.tDef;
  encTr[2] = w.tSpe;
  encFlags = (w.exclusive ? ENCF_EXCL : 0) | (random(shinyOdds(false)) == 0 ? ENCF_SHINY : 0);
  // la medalla de "vencido"/"capturado" se guarda por su hora de salida: dos salvajes en el mismo reloj no la repiten
  encSpawnAt = lastSeenEpoch;
  uint32_t lastId = pm.wildId > pm.catchId ? pm.wildId : pm.catchId;
  if (encSpawnAt <= lastId) encSpawnAt = lastId + 1;
  if (countsAsDaily) encRolled |= ENC_ROLL_SPAWNED;
  encSound = true;
  pendingSave = true;
  encPersist();  // backlog #18: el salvaje y la tirada del dia (ENC_ROLL_SPAWNED) en una sola escritura, ya
  Serial.printf("enc: sale #%d nv.%u%s%s ent.%u/%u/%u\n", encDexV, encLv, encShiny() ? " shiny" : "",
                encExclusive() ? " exclusivo" : "", encTr[0], encTr[1], encTr[2]);
}

void Pet::encEnd() {
  encSpawnAt = 0;
  encFlags = 0;
  encSound = false;
  pendingSave = true;
}

void Pet::encCheck() {
  uint32_t now = lastSeenEpoch;
  if (!eggClockKnown(now)) return;  // sin hora no hay dias ni 6 h
  if (encSpawnAt && !(encFlags & ENCF_WON) && !encAlive(encSpawnAt, now)) {
    Serial.println("enc: se fue (6 h)");
    encEnd();
  }
  uint32_t d = today();
  if (d != encDay) {
    encDay = d;
    encRolled = 0;
    pendingSave = true;
  }
  if (encSpawnAt || !encCanRoll()) return;  // solo uno a la vez (tambien el ganado con la bola pendiente)
  uint32_t rng = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
  if (!(encRolled & (ENC_ROLL_BASE | ENC_ROLL_SPAWNED)) && (now / 60) % 1440 >= encBaseMinute(d)) {
    encRolled |= ENC_ROLL_BASE;
    pendingSave = true;
    bool hit = encHit(ENC_BASE_PERMIL, rng);
    Serial.printf("enc: tirada base %s\n", hit ? "SI" : "no");
    if (hit) {
      encStart(0, rng);
      return;
    }
    encPersist();  // backlog #18: la tirada fallada tampoco se repite tras un reinicio
  }
  // v3.11: una tirada por umbral de pasos (el bit solo se marca al tirar de verdad)
  for (uint8_t i = 0; i < ENC_WALK_TIERS; i++) {
    uint8_t bit = (uint8_t)(ENC_ROLL_WALK0 << i);
    if ((encRolled & bit) || stepsOn(d) < ENC_WALK_AT[i]) continue;
    encRolled |= bit;
    pendingSave = true;
    bool hit = encHit(ENC_WALK_PERMIL, rng);
    Serial.printf("enc: tirada de pasear (%u pasos) %s\n", (unsigned)ENC_WALK_AT[i], hit ? "SI" : "no");
    if (hit) {
      encStart(0, rng, false);
      return;
    }
    rng = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
  }
}

void Pet::encTravelRoll(uint16_t hours, uint8_t dest) {
  encCheck();  // el dia al dia (y el que ya se fue, fuera) antes de tirar
  if (!eggClockKnown(lastSeenEpoch) || encSpawnAt || (encRolled & ENC_ROLL_SPAWNED) || !encCanRoll()) return;
  uint32_t rng = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
  bool hit = encHit(encTravelPermil(hours), rng);
  Serial.printf("enc: tirada del viaje (%u h, mapa %u) %s\n", hours, dest, hit ? "SI" : "no");
  if (hit) encStart(0, rng, true, dest);
}

bool Pet::encSpawnNow(int16_t dex) {
  if (!eggClockKnown(lastSeenEpoch)) return false;
  encCheck();
  if (encDay != today()) {
    encDay = today();
    encRolled = 0;
  }
  uint32_t rng = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
  encStart(dex, rng);
  return true;
}

void Pet::encClear() {
  encEnd();
  save();
}

static uint8_t lureSpecialKind(uint8_t it) {
  if (it == IT_FOSSIL_LURE) return ENC_SP_FOSSIL;
  if (it == IT_DRAGON_LURE) return ENC_SP_PSEUDO;
  if (it == IT_LEGEND_LURE) return ENC_SP_LEGEND;
  return ENC_SP_NONE;
}

// el Cebo (v3.14) y los cebos especiales (v4.19). Alguien que pueda pelear YA: uno de casa o de la caja
uint8_t Pet::lureBlock(uint8_t it) const {
  if (!itemIsLure(it) || !items[it]) return LURE_NONE;
  uint8_t sp = lureSpecialKind(it);
  if (sp == ENC_SP_FOSSIL && !(unlocks & UNLK_FOSSIL)) return LURE_LOCKED;
  if (sp == ENC_SP_PSEUDO && !(unlocks & UNLK_PSEUDO)) return LURE_LOCKED;
  if (sp == ENC_SP_LEGEND && !(unlocks & UNLK_LEG_ANY)) return LURE_LOCKED;
  if (starterPick || home(0).busyEnding() || home(1).busyEnding()) return LURE_BUSY;
  if (!eggClockKnown(lastSeenEpoch)) return LURE_NO_CLOCK;
  bool fighter = homeCanFight(0) || homeCanFight(1);  // (muebles a mano: el que entrena no pelea)
  for (uint8_t k = 0; k < BOX_SLOTS && !fighter; k++) fighter = boxIsPet(k) && !slotTravelling(k);
  if (!encCanRoll() || !fighter) return LURE_NO_FIGHTER;
  if (encShown()) return LURE_ENC;  // uno a la vez (tambien el vencido con la Poke Ball pendiente)
  return LURE_OK;
}

// Orden de escritura (corte de luz): "enc" primero (el salvaje), luego save() con la mochila. Un corte entre los dos
// deja el salvaje y el Cebo sin gastar (uno de mas, nunca uno gastado sin salvaje)
bool Pet::useLure(uint8_t it) {
  uint8_t b = lureBlock(it);
  if (b != LURE_OK) {
    Serial.printf("enc: cebo %u no (%u)\n", it, b);
    return false;
  }
  uint32_t rng = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
  uint8_t sp = lureSpecialKind(it);
  if (sp != ENC_SP_NONE) {
    // cebos especiales: siempre del grupo especial, priorizando especies no registradas
    encStart(0, rng, false, 0, ENC_MAP_MATCH_PCT, sp, true);
  } else {
    // cebo normal (v4.19): 100 % tipo del mapa del patio (sin mezclar grupos especiales)
    encStart(0, rng, false, 0, ENC_LURE_MAP_MATCH_PCT, ENC_SP_NONE, false);
  }
  encSound = false;         // la UI abre su pantalla ya, con su sonido (encStart ya escribio "enc")
  items[it]--;
  save();
  Serial.printf("enc: cebo %u -> sale #%d (quedan %u)\n", it, encDexV, items[it]);
  return true;
}

uint8_t Pet::rollWildItem() {
  long r = random(100);
  uint8_t it;
  if (r < WDROP_CAKE) it = IT_CAKE;
  else if ((r -= WDROP_CAKE) < WDROP_GOLDEN) it = IT_GOLDEN;
  else if ((r -= WDROP_GOLDEN) < WDROP_VITAMIN) it = IT_PROTEIN + random(3);
  else if ((r -= WDROP_VITAMIN) < WDROP_RARECANDY) it = IT_RARECANDY;
  else if ((r -= WDROP_RARECANDY) < WDROP_REVIVE) it = IT_REVIVE;
  else if ((r -= WDROP_REVIVE) < WDROP_CHARM) it = IT_CHARM;
  else if ((r -= WDROP_CHARM) < WDROP_COLORED) it = IT_BERRY_R + berryOffered(random(BERRY_OFFERED));  // v3.2 (v4.9: sin la amarilla)
  else if ((r -= WDROP_COLORED) < WDROP_EDRINK) it = IT_EDRINK;  // v3.33
  else it = IT_LURE;  // v4.8
  if (it == IT_CHARM && items[IT_CHARM]) it = IT_CAKE;  // solo se lleva un amuleto
  return it;
}

// Fin del combate. Orden de escritura (corte de luz): 1. el que peleo, si es de la caja (writeSlot); 2. save():
// el de casa, el objeto y "enc" ganado. Un corte entre 1 y 2 deja el encuentro sin pelear y el de la caja con
// su hora: se puede volver a pelear (peor caso aceptado: una hora de mas), nunca se pierde el salvaje
EncReward Pet::encounterDone(bool won, uint32_t fighter, uint32_t fighter2) {
  EncReward r = { false, (uint8_t)IT_COUNT, false, 0, 0, 0 };
  if (!encActive()) return r;
  if (!won) {
    Serial.printf("enc: #%d se escapa\n", encDexV);
    encEnd();
    save();
    return r;
  }
  r.won = true;
  uint32_t fids[2] = { fighter, fighter2 };
  for (uint8_t fi = 0; fi < 2; fi++) {
    uint32_t fid = fids[fi];
    if (!fid || (fi == 1 && fid == fighter)) continue;
    int8_t k = teamSlotOf(fid);
    if (teamIsHome(k)) {  // v3.0: el de ese hueco de casa (crece y se alegra)
      FocusGuard g(*this, teamHomeSlot(k));
      if (g.ok && !isEgg() && !busyEnding()) {
        uint16_t lb = level();
        growMin += ENC_WIN_GROW_MIN;  // las subidas de nivel las ve la UI (fx.h); la evolucion, el boton
        uint16_t la = level();
        if (fi == 0) { r.lvBefore = lb; r.lvAfter = la; }
        uint8_t before = joy;
        joy = clamp100(joy + ENC_WIN_JOY);
        if (fi == 0 || joy - before > r.joy) r.joy = joy - before;
      }
    } else if (k >= 0 && k < BOX_SLOTS) {
      PetRecord rec = boxRec[k];
      uint16_t lb = levelFor(rec.growMin);
      rec.growMin += ENC_WIN_GROW_MIN;  // hiberna: evoluciona al despertar (como el premio de un estadio)
      uint16_t la = levelFor(rec.growMin);
      if (fi == 0) { r.lvBefore = lb; r.lvAfter = la; }
      writeSlot((uint8_t)k, rec);  // 1.
    }
  }
  if (random(100) < ENC_DROP_PCT) {
    r.item = rollWildItem();
    uint8_t cap = itemCap(r.item);
    if (items[r.item] < cap) items[r.item]++;
    else r.itemLost = true;
  }
  encFlags |= ENCF_WON;
  // v3.4: una vez por encuentro (su hora de salida va en "pm"): un corte antes de "enc" deja volver a pelearlo y
  // repetir el objeto, pero no cuenta otra victoria
  if (!encSpawnAt || pm.wildId != encSpawnAt) {
    pmBump(pm, MD_WILD);
    pm.wildId = encSpawnAt;
  }
  save();  // 2.
  Serial.printf("enc: #%d vencido, nv %u->%u, objeto %d%s\n", encDexV, r.lvBefore, r.lvAfter,
                r.item == IT_COUNT ? -1 : r.item, r.itemLost ? " (perdido)" : "");
  return r;
}

uint8_t Pet::captureBlock() const {
  if (!encWonPending()) return CAP_NONE;
  if (!items[IT_BALL]) return CAP_NO_BALL;
  // v4.17: el unico tope es la mochila (EGG_MAX); la lista de conocidos la cubre entera (KEGG_MAX, pet.h)
  if (items[IT_EGG] >= EGG_MAX) return CAP_NO_ROOM;
  return CAP_OK;
}

// la Poke Ball: el salvaje (en su forma base) a la cola de los huevos de captura y un huevo mas en la mochila.
// Todo en un save(): la mochila (bola gastada, huevo nuevo) antes que la lista ("cegg4") y "enc"
bool Pet::captureWild() {
  if (captureBlock() != CAP_OK) return false;
  int16_t base = dexBoardBase(encDexV);  // (1.75C: la primera forma de la placa)
  items[IT_BALL]--;
  items[IT_EGG]++;
  kegPush(base, encShiny(), EGO_CAP, false);
  if (!encSpawnAt || pm.catchId != encSpawnAt) {  // v3.4: una vez por encuentro (como la victoria)
    pmBump(pm, MD_CATCH);
    pm.catchId = encSpawnAt;
  }
  Serial.printf("enc: #%d capturado -> huevo de #%d%s (%u en cola)\n", encDexV, base, encShiny() ? " shiny" : "", captureEggs());
  encEnd();
  save();
  return true;
}

void Pet::releaseWild() {
  if (!encWonPending()) return;
  Serial.printf("enc: #%d vuelve a la hierba\n", encDexV);
  encEnd();
  save();
}

// boca abajo de noche: a dormir, como el boton de luz pero sin escribir ya en flash (v3.0: los dos)
void Pet::sleepDeferred() {
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    if (busyEnding() || isEgg() || sleeping) continue;
    goToBed();
    pendingSave = true;
  }
}

// v3.0: el hueco 0 va a las claves de siempre y el 1 a "hm1", tenga quien tenga el foco
void Pet::save() {
  medalsUpdate();  // v3.4: cuenta y paga en RAM lo nuevo; "pm" va mas abajo, antes que "cn"
  ticksSinceSave = 0;
  pendingSave = false;
  // muebles a mano: las sesiones de gimnasio ANTES que los entrenamientos y la ENE de los bichos (aqui y en "hm1"):
  // un corte entre las dos pierde los puntos del ultimo toque, nunca los paga dos veces. Si no llega, se reintenta
  if (!saveGyms()) {
    Serial.println("save: gyms no se pudo escribir");
    pendingSave = true;
  }
  // v3.33: la Bebida energetica ANTES que la mochila y la ENE: un corte entre las dos deja la bebida activa con la
  // lata sin gastar (una de mas), nunca una lata gastada sin efecto
  if (!saveDrink()) {
    Serial.println("save: edrk no se pudo escribir");
    pendingSave = true;
  }
  const PetLife &h = home(0);
  prefs.putUChar("full", h.fullness);
  prefs.putUChar("joy", h.joy);
  prefs.putUChar("ene", h.energy);
  prefs.putUChar("hyg", 100);  // v3.1: la limpieza ya no existe; la clave se queda por compatibilidad
  prefs.putUChar("poop", h.poops);
  {  // v3.1: la edad de cada caca (seguidas desde el primer hueco: al cargar se ocupan los primeros)
    uint32_t st[POOP_MAX];
    h.poopStamps(st);
    prefs.putBytes("poopA", st, sizeof(st));
  }
  prefs.putUChar("wgt", h.weight);
  prefs.putUInt("cake", h.satedUntil);
  prefs.putUChar("gatk", h.geneAtk);
  prefs.putUChar("gdef", h.geneDef);
  prefs.putUChar("gspe", h.geneSpe);
  prefs.putUChar("tatk", h.trAtk);
  prefs.putUChar("tdef", h.trDef);
  prefs.putUChar("tspe", h.trSpe);
  prefs.putBool("fk", h.berryKnown);  // v3.2: la favorita nueva (el "bk" de antes se ignora)
  prefs.putBool("shy", h.shiny);
  prefs.putBool("eshy", h.eggShiny);
  prefs.putBool("stpk", starterPick);
  prefs.putUInt("age", h.ageMinutes);
  prefs.putUInt("grow", h.growMin);
  prefs.putShort("dexn", h.speciesId);
  prefs.putShort("eggT2", h.eggTarget);
  prefs.putUChar("crack", h.eggTaps);
  prefs.putUInt("yegg", h.eggPlaced);  // el huevo del patio (Y3)
  prefs.putUChar("ysav", h.eggSaved);
  prefs.putUChar("mist", h.careMistakes);
  prefs.putBool("sleep", h.sleeping);
  prefs.putBool("nslp", h.nightSleep);  // la noche (v1.63)
  prefs.putUInt("bedn", h.bedNight);
  prefs.putUChar("lend", lastEnd);
  // abandono (v1.60): la cuenta y el dialogo de la muerte sobreviven a un reinicio
  prefs.putUChar("ngl", h.neglectMin);
  prefs.putUChar("dth", h.deathMin);
  prefs.putBool("dying", h.dying);
  prefs.putUChar("dym", h.dyingMin);  // v1.64: la hora del Revivir
  prefs.putShort("degg", h.deathEgg);
  if (lastSeenEpoch) prefs.putUInt("seen", lastSeenEpoch);
  saveDexBits();  // v4.0: "dexs2" y "dexr2" (los de 19 bytes de antes se borran)
  prefs.putUShort("strk", streak);
  prefs.putUShort("bstrk", bestStreak);
  prefs.putUInt("cday", lastCareDay);
  prefs.putUChar("bond", h.bond);
  {  // v3.4: lo que el bicho del hueco 0 ya conto para las medallas del jugador, con su uid (antes que "pm").
     // ("medal" y "tmedal", las medallas de antes, ya no se escriben)
    uint32_t pc[2] = { h.uid, h.counted };
    prefs.putBytes("pmc", pc, sizeof(pc));
  }
  prefs.putUShort("mstone", lastMilestone);
  prefs.putUShort("ghi", gameHi);
  prefs.putUShort("shi", strHi);
  prefs.putUShort("swh", swingHi);  // v3.29: claves nuevas (sin ellas, 0)
  prefs.putUShort("cbh", comboHi);
  prefs.putUShort("zhi", zenHi);
  prefs.putUShort("gdh", guardHi);  // v4.11: clave nueva (sin ella, 0)
  prefs.putUShort("dhi", dashHi);
  prefs.putString("nick", h.nick);
  if (trainerName[0] || prefs.isKey("tname")) prefs.putString("tname", trainerName);
  if (trainerAvatar || prefs.isKey("tava")) prefs.putUChar("tava", trainerAvatar);
  // pasos y mochila (v1.20)
  prefs.putUInt("stpT", stepsToday);
  prefs.putUInt("stpA", stepsTotal);
  prefs.putUInt("stpD", stepDay);
  prefs.putUChar("fndT", findsToday);
  prefs.putUChar("sjoy", stepJoyToday);
  prefs.putUInt("goalD", goalDay);
  prefs.putUChar("goalN", goalTier);
  prefs.putUChar("fndB", bonusFindsToday);
  prefs.putUShort("jRem", joyRem);
  prefs.putUShort("wRem", weightRem);
  prefs.putUShort("bRem", bondRem);
  prefs.putUShort("fRem", findRem);
  prefs.putUShort("fAt", findAt);
  prefs.putUShort("eRem", eggRem);  // huevos (v1.39)
  prefs.putUShort("eAt", eggAt);
  prefs.putUInt("bondD", h.bondDay);
  prefs.putUChar("bondT", h.bondToday);
  prefs.putBool("vac", h.vacant);
  prefs.putUInt("pcd", h.careDay);  // v3.0: el primer cuidado de hoy del hueco 0 (su vinculo)
  // estadios (del jugador). Antes del bloque del uid: no tocan nada de los movimientos de la caja, y
  // asi la ventana entre el uid y "eggH" no se alarga. stageDone ya los escribe por su cuenta antes de
  // pagar (aqui solo repiten el mismo valor). "stD" antes que "stM" y "stH", como en payStageDay
  // la coleccion (Y5). v3.15: 64 bits en "souv2"; la vieja "souv" (u32) se borra una vez escrita la nueva (un
  // corte entre las dos deja ambas, y la carga prefiere "souv2"). "souvD" crece de 25 a 45 fechas con la misma clave
  if (prefs.putULong64("souv2", souvOwned) == sizeof(uint64_t) && prefs.isKey("souv")) prefs.remove("souv");
  prefs.putBytes("souvD", souvDate, sizeof(souvDate));
  prefs.putUChar("bdg", badges);
  if (badges2 || prefs.isKey("bdg2")) prefs.putUChar("bdg2", badges2);  // backlog #7 (sin expertos, sin clave)
  if (unlocks || prefs.isKey("unlk")) prefs.putUChar("unlk", unlocks);  // v4.19: desbloqueos especiales
  prefs.putUInt("stD", stageDay);
  prefs.putUChar("stM", stageMask);
  if (stageMaskH || prefs.isKey("stH")) prefs.putUChar("stH", stageMaskH);
  prefs.putBytes("team", team, sizeof(team));
  // caja (v1.37). El uid (del hueco 0; "hm1" es el del hueco 1) va el ULTIMO: la NVS escribe en orden,
  // asi que si un corte de luz deja el uid nuevo, todo lo demas del bicho ya esta escrito. boxBoot() se fia de eso para
  // saber si un movimiento llego a cambiar el bicho activo. "eggH" va despues: un corte entre
  // los dos deja un huevo activo con eggH puesto, y boxBoot() lo quita.
  // La mochila va justo despues del uid (v1.39): guardar en la caja puede sacar un huevo de ella, y
  // un corte antes del uid devuelve al bicho desde su hueco con la mochila sin tocar. Entre el uid y
  // la mochila un corte deja el huevo en casa y el de la mochila aun contado: como mucho uno de mas,
  // nunca uno perdido.
  prefs.putUInt("uid", h.uid);
  // v3.0: el hueco 1, entero en una entrada (si cambio). Despues del uid del 0 y antes de la mochila: un
  // movimiento de la caja con el hueco 1 se decide aqui (como con el uid para el 0), y un huevo que sale de
  // la mochila hacia el se cuenta como mucho dos veces, nunca ninguna
  saveOk = saveHome1();
  if (!saveOk) {
    // no se pudo escribir "hm1": lo de despues (la mochila sobre todo) no se escribe, para no apuntar un
    // huevo que salio de ella hacia el hueco 1 sin que el hueco lo tenga. Se reintenta en el siguiente
    Serial.println("save: hm1 no se pudo escribir");
    pendingSave = true;
    return;
  }
  // v3.4: las medallas del jugador ("pm", una entrada) despues de todo lo que cuentan (los dos huecos de casa,
  // la Pokedex, la racha, los pasos, las insignias, los recuerdos) y ANTES que las monedas: un corte entre las
  // dos pierde el pago, nunca lo repite. Si "pm" no llega, tampoco se escriben las monedas (ni lo de despues)
  if (!savePm()) {
    Serial.println("save: pm no se pudo escribir");
    pendingSave = true;
    return;
  }
  // monedas (Y4): aqui desde la v3.4 (antes, entre los del jugador), y solo si cambiaron (asi la ventana entre
  // el uid / "hm1" y la mochila no se alarga cuando no hay nada que pagar). Antes que la mochila y los mapas:
  // comprar nunca sale gratis
  if (!cnHave || coins != cnSaved || coinDay != cnDSaved || coinToday != cnTSaved) {
    // si alguna no llega, no se apunta como escrita y no se escribe la mochila (comprar nunca sale gratis)
    if (prefs.putUShort("cn", coins) != 2 || prefs.putUInt("cnD", coinDay) != 4 || prefs.putUShort("cnT", coinToday) != 2) {
      Serial.println("save: cn no se pudo escribir");
      cnHave = false;
      pendingSave = true;
      return;
    }
    cnSaved = coins;
    cnDSaved = coinDay;
    cnTSaved = coinToday;
    cnHave = true;
  }
  // v4.14: si salio un huevo conocido de la mochila desde el ultimo guardado, la lista va ANTES que "bpack":
  // un corte entre las dos deja un huevo misterioso de mas (la cuenta vieja), nunca quita de la lista uno que no
  // salio. Si solo entraron, "bpack" primero (como siempre): un corte deja un huevo sin su especie, no al reves
  bool kegFirst = kegOut;
  if (kegFirst) saveKnownEggs();
  putPack();
  // los mapas comprados (u32 en "ybgO2", migrado desde el viejo "ybgO" u16; despues que "cn": un corte pierde el mapa, no las monedas)
  if (prefs.putUInt("ybgO2", yardOwned) == sizeof(uint32_t) && prefs.isKey("ybgO")) prefs.remove("ybgO");
  prefs.putUChar("ybg", yardChosen);
  // v3.20: las mejoras de casa, despues de las monedas (comprar un nivel nunca sale gratis) y de la mochila (la
  // ventana uid / "hm1" -> mochila no se alarga cada minuto de noche). Si no llega, se reintenta pero lo de
  // despues se guarda igual
  if (!saveUpg()) {
    Serial.println("save: upg no se pudo escribir");
    pendingSave = true;
  }
  // v4.20: espacios de caja comprados, despues de "cn" (comprar nunca sale gratis)
  if (boxCap != BOX_START_SLOTS || prefs.isKey("bcap")) prefs.putUChar("bcap", boxCap);
  // v3.22: los contadores diarios de los premios de la pareja, como "upg": si no llega, se reintenta
  if (!savePal()) {
    Serial.println("save: pal no se pudo escribir");
    pendingSave = true;
  }
  {  // regalos (v1.55), despues de la mochila: [cuantos, objetos...]
    uint8_t g[GIFT_MAX + 1] = { giftN };
    memcpy(g + 1, gifts, giftN);
    prefs.putBytes("gifts", g, sizeof(g));
  }
  prefs.putBool("eggH", h.eggHeldFlag);
  // encuentros (v2.2), despues de la mochila: los huevos de captura son de los de la mochila (un corte
  // entre las dos deja un huevo de mas sin su especie, nunca una especie sin huevo: load los ajusta)
  if (!kegFirst) saveKnownEggs();  // v4.17: los espejos "cegg2"/"cegg3" y luego "cegg4"
  kegOut = false;
  prefs.putBool("ecap", h.eggCap);
  prefs.putBool("eheir", h.eggHeir);  // v4.14: el huevo de casa es el heredero de una muerte
  encPersist();
  // el resultado de un viaje sin ver (Y5), lo ultimo: un corte antes lo deja sin aviso, pero con el premio
  if (trvResPending) prefs.putBytes("trvR", &trvResult, sizeof(trvResult));
  else if (prefs.isKey("trvR")) prefs.remove("trvR");
}

// v4.17: los huevos conocidos de la mochila van en tres blobs, en este orden (saveKnownEggs):
// 1. "cegg2" [n | CEGG_MIRROR, (dex int16 LE, shiny) x CAP_EGG_MAX]: los de captura de las CEGG3_N primeras
//    entradas, en orden (los CAP_EGG_MAX primeros). Es lo que lee un firmware de v4.0-v4.13
// 2. "cegg3" [n | CEGG_MIRROR, (dex int16 LE, shiny, origen) x CEGG3_N]: las CEGG3_N primeras. Lo que lee v4.14-v4.16
//    (con "cegg2", una partida suya coherente: su "cegg2" eran los de captura de su lista)
// 3. "cegg4" [n, (dex int16 LE, shiny, origen) x KEGG_MAX]: la lista entera, la que manda
// Los espejos van ANTES (como "cegg2" antes que "cegg3" en v4.14): la lista cambia de verdad al escribir "cegg4". Un
// corte entre un espejo y "cegg4" deja espejos con la marca que no coinciden con "cegg4": la carga los ignora (manda
// "cegg4", el estado de antes de ese save, lo mismo que un corte antes de escribir la lista) y los reescribe. Un
// firmware de antes los lee igual (su bucle para en CAP_EGG_MAX / su KEGG_MAX 9) y los reescribe sin la marca: asi
// sabe la carga de este que lo que dicen es mas nuevo (loadKnownEggs). El "cegg" de antes (el dex en un byte) se
// borra al final
void Pet::kegBlobs(uint8_t *c2, uint8_t *c3, uint8_t *c4) const {
  memset(c2, 0, CEGG2_LEN);
  memset(c3, 0, CEGG3_LEN);
  memset(c4, 0, CEGG4_LEN);
  uint8_t n = kegN < KEGG_MAX ? kegN : KEGG_MAX;
  uint8_t n3 = n < CEGG3_N ? n : CEGG3_N, n2 = 0;
  for (uint8_t i = 0; i < n; i++) {
    uint8_t *e = c4 + 1 + 4 * i;
    e[0] = (uint8_t)(kegDex[i] & 0xFF);
    e[1] = (uint8_t)((uint16_t)kegDex[i] >> 8);
    e[2] = kegShiny[i] ? 1 : 0;
    e[3] = kegOrigin[i];
    if (i >= n3) continue;
    memcpy(c3 + 1 + 4 * i, e, 4);
    if (kegOrigin[i] == EGO_CAP && n2 < CAP_EGG_MAX) {
      memcpy(c2 + 1 + 3 * n2, e, 3);
      n2++;
    }
  }
  c4[0] = n;
  c3[0] = CEGG_MIRROR | n3;
  c2[0] = CEGG_MIRROR | n2;
}

bool Pet::saveKnownEggs() {
  uint8_t c2[CEGG2_LEN], c3[CEGG3_LEN], c4[CEGG4_LEN];
  kegBlobs(c2, c3, c4);
  if (prefs.putBytes("cegg2", c2, sizeof(c2)) != sizeof(c2)) return false;
  if (prefs.putBytes("cegg3", c3, sizeof(c3)) != sizeof(c3)) return false;
  if (prefs.putBytes("cegg4", c4, sizeof(c4)) != sizeof(c4)) return false;
  if (prefs.isKey("cegg")) prefs.remove("cegg");
  return true;
}

// lee "cegg2" (los de captura validos, en orden) en dex/sh; mirror = lo escribio v4.17+ (CEGG_MIRROR). -1 = no esta
// o mal tamano
static int readCegg2(Preferences &pr, int16_t *dex, bool *sh, bool *mirror) {
  if (!pr.isKey("cegg2")) return -1;
  uint8_t c[CEGG2_LEN] = { 0 };
  if (pr.getBytes("cegg2", c, sizeof(c)) != sizeof(c)) return -1;
  *mirror = (c[0] & CEGG_MIRROR) != 0;
  uint8_t n = c[0] & (uint8_t)~CEGG_MIRROR;
  int k = 0;
  for (uint8_t i = 0; i < n && i < CAP_EGG_MAX; i++) {
    int16_t d = (int16_t)(c[1 + 3 * i] | (c[2 + 3 * i] << 8));
    if (d < 1 || d > DEX_COUNT) continue;
    dex[k] = d;
    sh[k++] = c[3 + 3 * i] != 0;
  }
  return k;
}

// lee una lista [n, (dex int16 LE, shiny, origen) x cap] ("cegg3" o "cegg4"), sin las entradas con una especie fuera
// de 1..DEX_COUNT o un origen desconocido; mirror = CEGG_MIRROR en su n. -1 = no esta o mal tamano
static int readKegBlob(Preferences &pr, const char *key, uint8_t cap, int16_t *dex, bool *sh, uint8_t *org,
                       bool *mirror) {
  if (!pr.isKey(key)) return -1;
  uint8_t c[CEGG4_LEN] = { 0 };
  size_t len = 1 + 4 * (size_t)cap;
  if (len > sizeof(c) || pr.getBytes(key, c, len) != len) return -1;
  if (mirror) *mirror = (c[0] & CEGG_MIRROR) != 0;
  uint8_t n = c[0] & (uint8_t)~CEGG_MIRROR;
  int k = 0;
  for (uint8_t i = 0; i < n && i < cap; i++) {
    int16_t d = (int16_t)(c[1 + 4 * i] | (c[2 + 4 * i] << 8));
    uint8_t o = c[4 + 4 * i];
    if (d < 1 || d > DEX_COUNT || !eggOriginValid(o)) continue;
    dex[k] = d;
    sh[k] = c[3 + 4 * i] != 0;
    org[k++] = o;
  }
  return k;
}

// el blob key ya es want (len bytes)
static bool blobIs(Preferences &pr, const char *key, const uint8_t *want, size_t len) {
  uint8_t r[CEGG4_LEN];
  return len <= sizeof(r) && pr.isKey(key) && pr.getBytes(key, r, len) == len && memcmp(r, want, len) == 0;
}

// los huevos conocidos (v4.17): "cegg4" manda. Un espejo SIN la marca CEGG_MIRROR lo reescribio despues un firmware
// de antes (v4.17 -> v4.16 / v4.13 -> v4.17), y lo que dice es mas nuevo para la parte de la lista que ese firmware
// veia; lo demas (para el, huevos misteriosos) se queda:
// - "cegg3" sin marca (v4.14-v4.16): sus entradas ocupan el sitio de las CEGG3_N primeras de "cegg4"; las de "cegg4"
//   desde CEGG3_N van detras
// - "cegg2" sin marca (v4.0-v4.16): los de captura que veia (los CAP_EGG_MAX primeros de esa ventana: las entradas de
//   su "cegg3", o las CEGG3_N primeras) se cambian por los suyos en orden; si tiene menos sobran los ultimos de esos,
//   si tiene mas van al final. Los herederos y los demas de captura se quedan
// Un espejo CON la marca lo escribio este firmware: con "cegg4" se ignora (un corte antes de "cegg4"). Sin "cegg4"
// (una partida de v4.14-v4.16, o un corte en su migracion) manda "cegg3"; sin el, "cegg2" (v4.0-v4.13) o el "cegg" de
// antes (el dex en un byte), como EGO_CAP. Despues kegFit; si lo guardado no es lo que escribiria saveKnownEggs
// (migracion, mezcla, espejos de un corte o de un firmware de antes) se reescribe ya
void Pet::loadKnownEggs() {
  kegN = 0;
  bool old1 = prefs.isKey("cegg");
  int16_t d2[CAP_EGG_MAX];
  bool s2[CAP_EGG_MAX], m2 = false;
  int n2 = readCegg2(prefs, d2, s2, &m2);
  int16_t d3[CEGG3_N];
  bool s3[CEGG3_N], m3 = false;
  uint8_t o3[CEGG3_N];
  int n3 = readKegBlob(prefs, "cegg3", CEGG3_N, d3, s3, o3, &m3);
  int n4 = readKegBlob(prefs, "cegg4", KEGG_MAX, kegDex, kegShiny, kegOrigin, nullptr);
  bool any = old1 || n2 >= 0 || n3 >= 0 || n4 >= 0;
  uint8_t win = 0;  // las primeras entradas de la lista que veia quien escribio "cegg2"
  if (n4 >= 0) {
    kegN = (uint8_t)n4;
    win = kegN < CEGG3_N ? kegN : CEGG3_N;
    if (n3 >= 0 && !m3) {
      bool same = n3 == win;
      for (int i = 0; same && i < n3; i++)
        same = d3[i] == kegDex[i] && s3[i] == kegShiny[i] && o3[i] == kegOrigin[i];
      if (!same) {
        uint8_t tail = kegN > CEGG3_N ? kegN - CEGG3_N : 0;  // n3 <= CEGG3_N: la cola se mueve hacia delante
        memmove(kegDex + n3, kegDex + CEGG3_N, tail * sizeof(int16_t));
        memmove(kegShiny + n3, kegShiny + CEGG3_N, tail * sizeof(bool));
        memmove(kegOrigin + n3, kegOrigin + CEGG3_N, tail);
        memcpy(kegDex, d3, n3 * sizeof(int16_t));
        memcpy(kegShiny, s3, n3 * sizeof(bool));
        memcpy(kegOrigin, o3, n3);
        kegN = (uint8_t)(n3 + tail);
      }
      win = (uint8_t)n3;
    }
  } else if (n3 >= 0) {
    memcpy(kegDex, d3, n3 * sizeof(int16_t));
    memcpy(kegShiny, s3, n3 * sizeof(bool));
    memcpy(kegOrigin, o3, n3);
    kegN = win = (uint8_t)n3;
  } else if (n2 >= 0) {
    for (int i = 0; i < n2; i++) {
      kegDex[kegN] = d2[i];
      kegShiny[kegN] = s2[i];
      kegOrigin[kegN++] = EGO_CAP;
    }
    n2 = -1;  // (ya es la lista: nada que comparar)
  } else if (old1) {
    uint8_t o[CEGG_OLD_LEN] = { 0 };
    if (prefs.getBytes("cegg", o, sizeof(o)) == sizeof(o))
      for (uint8_t i = 0; i < o[0] && i < CAP_EGG_MAX; i++) {
        int16_t d = o[1 + 2 * i];
        if (d < 1 || d > DEX_COUNT) continue;
        kegDex[kegN] = d;
        kegShiny[kegN] = o[2 + 2 * i] != 0;
        kegOrigin[kegN++] = EGO_CAP;
      }
  }
  if (n2 >= 0 && !m2) {
    // los de captura que veia (los CAP_EGG_MAX primeros de la ventana) frente a "cegg2"
    int v = 0;
    bool same = true;
    for (uint8_t i = 0; i < win && v < CAP_EGG_MAX; i++) {
      if (kegOrigin[i] != EGO_CAP) continue;
      same &= v < n2 && kegDex[i] == d2[v] && kegShiny[i] == s2[v];
      v++;
    }
    same &= v == n2;
    if (!same) {
      int16_t nd[KEGG_MAX];
      bool ns[KEGG_MAX];
      uint8_t no[KEGG_MAX], nn = 0;
      int k = 0;
      for (uint8_t i = 0; i < kegN; i++) {
        if (i < win && kegOrigin[i] == EGO_CAP && k < v) {  // uno de los que veia: el suyo, en orden
          if (k >= n2) {
            k++;
            continue;
          }
          nd[nn] = d2[k];
          ns[nn] = s2[k++];
        } else {
          nd[nn] = kegDex[i];
          ns[nn] = kegShiny[i];
        }
        no[nn++] = kegOrigin[i];
      }
      for (k = v; k < n2 && nn < KEGG_MAX; k++) {  // los que sobren, al final
        nd[nn] = d2[k];
        ns[nn] = s2[k];
        no[nn++] = EGO_CAP;
      }
      kegN = nn;
      memcpy(kegDex, nd, sizeof(int16_t) * nn);
      memcpy(kegShiny, ns, sizeof(bool) * nn);
      memcpy(kegOrigin, no, nn);
    }
  }
  kegFit();
  if (!any) return;  // una partida nueva: lo escribe el primer save()
  uint8_t c2[CEGG2_LEN], c3[CEGG3_LEN], c4[CEGG4_LEN];
  kegBlobs(c2, c3, c4);
  if (old1 || !blobIs(prefs, "cegg4", c4, CEGG4_LEN) || !blobIs(prefs, "cegg3", c3, CEGG3_LEN) ||
      !blobIs(prefs, "cegg2", c2, CEGG2_LEN))
    saveKnownEggs();  // migracion, mezcla tras una version de antes, o limpieza tras un corte
}

// la Pokedex (v4.0): "dexr2" (criados) y "dexs2" (shinies), DEX_BYTES cada una. Sin la nueva (una partida de antes
// de v4.0) se copian los bits del blob viejo de 19 bytes ("dexreg" / "dexsh", los 151 primeros). Cada par se migra
// por separado y el viejo solo se borra una vez escrita la nueva (saveDexBits): un corte entre las dos deja ambas y
// manda la nueva. Una partida nueva empieza vacia y no escribe nada aqui (lo hace el primer save())
static const char *const DEXK_NEW[2] = { "dexr2", "dexs2" };
static const char *const DEXK_OLD[2] = { "dexreg", "dexsh" };

void Pet::loadDexBits() {
  uint8_t *bits[2] = { dexReg, dexShinyReg };
  bool old = false;
  for (uint8_t k = 0; k < 2; k++) {
    memset(bits[k], 0, DEX_BYTES);
    dexKeep[k] = false;
    if (prefs.isKey(DEXK_OLD[k])) old = true;
    if (prefs.isKey(DEXK_NEW[k])) {
      // uno mas largo (un firmware futuro con mas especies) se lee recortado a las de este
      uint8_t tmp[128] = { 0 };
      size_t n = prefs.getBytesLength(DEXK_NEW[k]);
      bool ok = n && n <= sizeof(tmp) && prefs.getBytes(DEXK_NEW[k], tmp, n) == n;
      if (ok) memcpy(bits[k], tmp, n < DEX_BYTES ? n : DEX_BYTES);
      // una lectura fallida o corta (menos de DEX_BYTES): lo guardado vale mas que los ceros de aqui, asi que
      // saveDexBits no lo pisa en esta sesion
      dexKeep[k] = !ok || n < DEX_BYTES;
    } else if (old && prefs.isKey(DEXK_OLD[k])) {
      uint8_t tmp[DEX_OLD_BYTES] = { 0 };
      if (prefs.getBytes(DEXK_OLD[k], tmp, sizeof(tmp))) memcpy(bits[k], tmp, sizeof(tmp));
      bits[k][DEX_OLD_BYTES - 1] &= 0x7F;  // el bit 152 no existia: el de antes solo llegaba a 151
    }
    // nada por encima de DEX_COUNT en el ultimo byte
    if (DEX_COUNT % 8) bits[k][DEX_BYTES - 1] &= (uint8_t)((1u << (DEX_COUNT % 8)) - 1);
  }
  if (old) saveDexBits();  // migracion (o limpieza tras un corte): las nuevas y fuera las viejas
}

void Pet::saveDexBits() {
  const uint8_t *bits[2] = { dexReg, dexShinyReg };
  for (int k = 1; k >= 0; k--)  // la de shinies primero, como antes "dexsh" antes que "dexreg"
    if (!dexKeep[k] && prefs.putBytes(DEXK_NEW[k], bits[k], DEX_BYTES) == DEX_BYTES && prefs.isKey(DEXK_OLD[k]))
      prefs.remove(DEXK_OLD[k]);
}

// la mochila (y sus huevos de captura) ya, antes que el hueco: un huevo que pasa de casa a la mochila
// (endLife) queda escrito antes de que el hueco deje de tenerlo. Un corte entre los dos: un huevo de mas
// la mochila a la NVS: "bpack" (10), justo despues "bpk2" (las bayas) y "bpk3" (v3.14: el Cebo y los que vengan,
// 8 bytes fijos). Un corte entre ellas solo desfasa lo de los blobs de detras (lo de antes del corte ya esta)
void Pet::putPack() {
  prefs.putBytes("bpack", items, PACK_OLD);
  prefs.putBytes("bpk2", items + PACK_OLD, PACK2_LEN);
  memcpy(pack3Raw, items + PACK3_FIRST, IT_COUNT - PACK3_FIRST);  // los de despues (de otro firmware), tal cual
  prefs.putBytes("bpk3", pack3Raw, PACK3_LEN);
}

void Pet::saveBag() {
  putPack();
  saveKnownEggs();
}

void Pet::load() {
  PetLife &h = slotRef(0);  // v3.0: las claves de siempre son el hueco 0
  h.fullness = prefs.getUChar("full", 80);
  h.joy = prefs.getUChar("joy", 80);
  h.energy = prefs.getUChar("ene", 80);
  h.hygiene = 100;  // v3.1: ya no se usa (la clave "hyg" se ignora)
  h.poops = prefs.getUChar("poop", 0);
  h.weight = prefs.getUChar("wgt", 0);
  h.satedUntil = prefs.getUInt("cake", 0);
  h.geneAtk = prefs.getUChar("gatk", 0);
  h.geneDef = prefs.getUChar("gdef", 0);
  h.geneSpe = prefs.getUChar("gspe", 0);
  if (h.geneAtk == 0) {  // mascota anterior a los genes: tirada unica ahora
    h.geneAtk = 90 + random(21);
    h.geneDef = 90 + random(21);
    h.geneSpe = 90 + random(21);
  }
  h.trAtk = prefs.getUChar("tatk", 0);
  h.trDef = prefs.getUChar("tdef", 0);
  h.trSpe = prefs.getUChar("tspe", 0);
  h.berryKnown = prefs.getBool("fk", false);
  h.shiny = prefs.getBool("shy", false);
  h.eggShiny = prefs.getBool("eshy", false);
  starterPick = prefs.getBool("stpk", false);
  h.ageMinutes = prefs.getUInt("age", 0);
  // v3.1: la edad de las cacas. Sin la clave (un guardado anterior) o mal: recien hechas
  h.poopMask = (1 << (h.poops > POOP_MAX ? POOP_MAX : h.poops)) - 1;
  {
    uint32_t st[POOP_MAX];
    bool ok = prefs.getBytes("poopA", st, sizeof(st)) == sizeof(st);
    for (uint8_t i = 0; i < POOP_MAX; i++) h.poopAt[i] = (ok && st[i] <= h.ageMinutes) ? st[i] : h.ageMinutes;
  }
  if (prefs.isKey("dexn")) {
    h.speciesId = prefs.getShort("dexn", -1);
    h.eggTarget = prefs.getShort("eggT2", 4);
  } else {
    // migracion desde la version con indices de flash (0-8)
    static const uint8_t OLD2DEX[9] = { 4, 5, 6, 1, 2, 3, 7, 8, 9 };
    int8_t old = prefs.getChar("spec", -1);
    h.speciesId = (old >= 0 && old < 9) ? OLD2DEX[old] : -1;
    int8_t oldT = prefs.getChar("eggT", 0);
    h.eggTarget = (oldT >= 0 && oldT < 9) ? OLD2DEX[oldT] : 4;
  }
  h.eggTaps = prefs.getUChar("crack", 0);
  // el huevo del patio (Y3). Sin la clave (un guardado anterior) no lo es: un huevo a medias del sistema
  // de toques lo termina asi (3 toques, o solo a los 3 min de edad)
  h.eggPlaced = prefs.isKey("yegg") ? prefs.getUInt("yegg", 0) : 0;
  h.eggSaved = prefs.isKey("ysav") ? prefs.getUChar("ysav", 0) : 0;
  if (h.eggSaved > EGG_SHAKE_CAP) h.eggSaved = EGG_SHAKE_CAP;
  h.careMistakes = prefs.getUChar("mist", 0);
  h.sleeping = prefs.getBool("sleep", false);
  h.nightSleep = h.sleeping && prefs.getBool("nslp", false);
  h.bedNight = prefs.getUInt("bedn", 0);
  lastEnd = prefs.getUChar("lend", CER_NONE);
  h.neglectMin = prefs.getUChar("ngl", 0);
  h.deathMin = prefs.getUChar("dth", 0);
  if (h.deathMin > DEATH_MIN) h.deathMin = DEATH_MIN;
  h.dying = prefs.getBool("dying", false);
  h.dyingMin = prefs.getUChar("dym", 0);
  if (h.dyingMin > REVIVE_LIMIT_MIN) h.dyingMin = REVIVE_LIMIT_MIN;
  h.deathEgg = prefs.getShort("degg", 0);
  if (h.deathEgg < 0 || h.deathEgg > DEX_COUNT) h.deathEgg = 0;
  loadDexBits();  // v4.0: "dexr2"/"dexs2" (migra los "dexreg"/"dexsh" de 19 bytes)
  streak = prefs.getUShort("strk", 0);
  bestStreak = prefs.getUShort("bstrk", 0);
  lastCareDay = prefs.getUInt("cday", 0);
  h.bond = prefs.getUChar("bond", 0);
  lastMilestone = prefs.getUShort("mstone", 0);
  gameHi = prefs.getUShort("ghi", 0);
  strHi = prefs.getUShort("shi", 0);
  swingHi = prefs.getUShort("swh", 0);
  comboHi = prefs.getUShort("cbh", 0);
  zenHi = prefs.getUShort("zhi", 0);
  guardHi = prefs.getUShort("gdh", 0);
  dashHi = prefs.getUShort("dhi", 0);
  prefs.getString("nick", h.nick, sizeof(h.nick));
  trainerName[0] = 0;
  if (prefs.isKey("tname")) prefs.getString("tname", trainerName, sizeof(trainerName));
  trainerAvatar = prefs.getUChar("tava", 0) ? 1 : 0;
  // pasos y mochila (v1.20): un guardado anterior no trae las claves y quedan a 0
  stepsToday = prefs.getUInt("stpT", 0);
  stepsTotal = prefs.getUInt("stpA", 0);
  stepDay = prefs.getUInt("stpD", 0);
  findsToday = prefs.getUChar("fndT", 0);
  stepJoyToday = prefs.getUChar("sjoy", 0);
  goalDay = prefs.getUInt("goalD", 0);
  // v1.25: hasta entonces habia una sola meta; un guardado con goalD la tiene alcanzada
  goalTier = prefs.getUChar("goalN", goalDay ? 1 : 0);
  if (goalTier > STEP_GOAL_TIERS) goalTier = STEP_GOAL_TIERS;
  bonusFindsToday = prefs.getUChar("fndB", 0);
  if (bonusFindsToday > findsToday) bonusFindsToday = findsToday;
  joyRem = prefs.getUShort("jRem", 0) % STEPS_PER_JOY;
  weightRem = prefs.getUShort("wRem", 0) % STEPS_PER_WEIGHT;
  bondRem = prefs.getUShort("bRem", 0) % STEPS_PER_BOND;
  findAt = prefs.getUShort("fAt", 0);
  if (findAt && (findAt < FIND_MIN_STEPS || findAt > FIND_MAX_STEPS)) findAt = 0;
  findRem = prefs.getUShort("fRem", 0);
  if (findAt && findRem >= findAt) findRem = findAt - 1;
  eggAt = prefs.getUShort("eAt", 0);  // huevos (v1.39): un guardado anterior empieza a contar ahora
  if (eggAt && (eggAt < EGG_MIN_STEPS || eggAt > EGG_MAX_STEPS)) eggAt = 0;
  eggRem = prefs.getUShort("eRem", 0);
  if (eggAt && eggRem >= eggAt) eggRem = eggAt - 1;
  memset(items, 0, sizeof(items));
  // v3.2: "bpack" sigue con los 10 primeros objetos (un firmware anterior lo lee en un buffer de 10 y un blob mas
  // largo le daria una mochila vacia); las 6 bayas de colores van en "bpk2". Sin "bpk2": 0 bayas
  prefs.getBytes("bpack", items, PACK_OLD);
  if (prefs.isKey("bpk2")) prefs.getBytes("bpk2", items + PACK_OLD, PACK2_LEN);
  // v3.14: "bpk3" (8 bytes) desde IT_LURE. Sin ella (un guardado anterior): 0 Cebos
  memset(pack3Raw, 0, sizeof(pack3Raw));
  if (prefs.isKey("bpk3") && prefs.getBytes("bpk3", pack3Raw, PACK3_LEN) == PACK3_LEN)
    memcpy(items + PACK3_FIRST, pack3Raw, IT_COUNT - PACK3_FIRST);
  else memset(pack3Raw, 0, sizeof(pack3Raw));
  {
    uint8_t g[GIFT_MAX + 1] = { 0 };
    giftN = 0;
    // isKey: un guardado anterior a la v1.55 no lo tiene, y getBytes lo anotaria como error en el log
    if (prefs.isKey("gifts") && prefs.getBytes("gifts", g, sizeof(g)) == sizeof(g))
      for (uint8_t i = 0; i < g[0] && i < GIFT_MAX; i++)
        if (g[1 + i] < IT_COUNT) gifts[giftN++] = g[1 + i];
  }
  for (uint8_t i = 0; i < IT_COUNT; i++) {
    uint8_t cap = itemCap(i);
    if (items[i] > cap) items[i] = cap;
  }
  // v4.9 (backlog #21): la baya amarilla ya no existe. Las que se tenian pasan a naranjas (hasta el tope; lo que no
  // cabe se pierde) y los regalos envueltos con una amarilla traen una naranja. Sin bandera: una vez convertidas no
  // queda ninguna, asi que repetirlo no hace nada. Se escribe ya, la mochila antes que "gifts" (como save()): un
  // corte entre las dos deja el regalo amarillo, que se convierte en el siguiente arranque
  {
    bool moved = false;
    if (items[IT_BERRY_Y]) {
      uint16_t n = items[IT_BERRY_O] + items[IT_BERRY_Y];
      uint8_t cap = itemCap(IT_BERRY_O);
      items[IT_BERRY_O] = n > cap ? cap : (uint8_t)n;
      items[IT_BERRY_Y] = 0;
      putPack();
      moved = true;
    }
    bool g = false;
    for (uint8_t i = 0; i < giftN; i++)
      if (gifts[i] == IT_BERRY_Y) {
        gifts[i] = IT_BERRY_O;
        g = true;
      }
    if (g) {
      uint8_t b[GIFT_MAX + 1] = { giftN };
      memcpy(b + 1, gifts, giftN);
      prefs.putBytes("gifts", b, sizeof(b));
      moved = true;
    }
    if (moved) Serial.println("load: bayas amarillas -> naranjas (v4.9)");
  }
  // v1.59: una partida de antes del Revivir recibe los 3 de una partida nueva, una sola vez. La mochila
  // se escribe antes que "rvg": un corte entre las dos los da otra vez, nunca se quedan sin darse
  if (!prefs.isKey("rvg")) {
    uint16_t n = items[IT_REVIVE] + REVIVE_START;
    items[IT_REVIVE] = n > ITEM_MAX ? ITEM_MAX : n;
    putPack();
    prefs.putBool("rvg", true);
  }
  // v2.2: una partida de antes de la Poke Ball recibe las 3 de una partida nueva, una vez (como "rvg")
  if (!prefs.isKey("ballg")) {
    uint16_t n = items[IT_BALL] + BALL_START;
    items[IT_BALL] = n > ITEM_MAX ? ITEM_MAX : n;
    putPack();
    prefs.putBool("ballg", true);
  }
  // encuentros (v2.2): un guardado anterior no trae las claves (sin encuentro, sin huevos de captura)
  loadKnownEggs();  // v4.17: "cegg4" (migra "cegg3", "cegg2" y el "cegg" con el dex en un byte)
  h.eggCap = prefs.getBool("ecap", false);
  h.eggHeir = prefs.getBool("eheir", false) && !h.eggCap;  // (y abajo, tras "vac", solo con un huevo en el hueco)
  encDay = 0;
  encRolled = 0;
  encSpawnAt = 0;
  encFlags = 0;
  if (prefs.isKey("enc")) {
    uint8_t e[16] = { 0 };
    if (prefs.getBytes("enc", e, sizeof(e)) == sizeof(e)) {
      memcpy(&encDay, e, 4);
      memcpy(&encSpawnAt, e + 4, 4);
      memcpy(&encDexV, e + 8, 2);
      encLv = e[10];
      encRolled = e[11];
      encFlags = e[12];
      memcpy(encTr, e + 13, 3);
      if (encDexV < 1 || encDexV > DEX_COUNT || !encLv) {
        encSpawnAt = 0;
        encFlags = 0;
      }
    }
  }
  coins = prefs.getUShort("cn", 0);  // un guardado anterior no trae las claves: 0
  if (coins > COIN_MAX) coins = COIN_MAX;
  coinDay = prefs.getUInt("cnD", 0);
  coinToday = prefs.getUShort("cnT", 0);
  cnHave = prefs.isKey("cn");  // v3.4: lo que hay en la NVS (save() no lo repite)
  cnSaved = coins;
  cnDSaved = coinDay;
  cnTSaved = coinToday;
  // v3.20: las mejoras de casa. Sin "upg", o con uno de otra version o danado: nada comprado (sin migraciones)
  memset(upgTiers, 0, sizeof(upgTiers));
  memset(upgSlots, 0, sizeof(upgSlots));
  upgHave = false;
  if (prefs.isKey("upg")) {
    UpgSave u;
    memset(&u, 0, sizeof(u));
    if (prefs.getBytes("upg", &u, sizeof(u)) == sizeof(u) && upgValid(u)) {
      memcpy(upgTiers, u.tier, sizeof(upgTiers));
      memcpy(upgSlots, u.slot, sizeof(upgSlots));
      upgSaved = u;
      upgHave = true;
    } else {
      Serial.println("upg: danado, sin mejoras de casa");
    }
  }
  // v3.22: los contadores diarios de los premios de la pareja. Sin "pal", o danado: nada cobrado hoy
  memset(palSlots, 0, sizeof(palSlots));
  palHave = false;
  if (prefs.isKey("pal")) {
    PalSave u;
    memset(&u, 0, sizeof(u));
    if (prefs.getBytes("pal", &u, sizeof(u)) == sizeof(u) && palValid(u)) {
      memcpy(palSlots, u.slot, sizeof(palSlots));
      palSaved = u;
      palHave = true;
    } else {
      Serial.println("pal: danado, nada cobrado hoy");
    }
  }
  // los muebles a mano: las sesiones de gimnasio. Sin "gyms", de otra version o danado: ninguna sesion
  memset(gymSess, 0, sizeof(gymSess));
  gymsHave = false;
  if (prefs.isKey("gyms")) {
    GymsSave u;
    memset(&u, 0, sizeof(u));
    if (prefs.getBytes("gyms", &u, sizeof(u)) == sizeof(u) && gymsValid(u)) {
      memcpy(gymSess, u.s, sizeof(gymSess));
      gymsSaved = u;
      gymsHave = true;
    } else {
      Serial.println("gyms: danado, sin sesiones de gimnasio");
    }
  }
  // v3.33: la Bebida energetica. Sin "edrk" (un guardado anterior), de otra version o danada: ninguna activa
  memset(drinkSlots, 0, sizeof(drinkSlots));
  memset(drinkAcc, 0, sizeof(drinkAcc));
  drinkHave = false;
  unlocks = 0;
  unlockNewsMask = 0;
  shardForgedNews = false;
  if (prefs.isKey("edrk")) {
    DrinkSave u;
    memset(&u, 0, sizeof(u));
    if (prefs.getBytes("edrk", &u, sizeof(u)) == sizeof(u) && drinkValid(u)) {
      memcpy(drinkSlots, u.s, sizeof(drinkSlots));
      drinkSaved = u;
      drinkHave = true;
    } else {
      Serial.println("edrk: danada, sin bebida energetica");
    }
  }
  // v4.31: topes diarios de Enlace ("lnk"). Sin clave o danado: a cero
  linkDayInit(linkDay);
  if (prefs.isKey("lnk")) {
    LinkDaySave l;
    memset(&l, 0, sizeof(l));
    if (prefs.getBytes("lnk", &l, sizeof(l)) == sizeof(l) && linkDayValid(l)) {
      linkDay = l;
    } else {
      Serial.println("lnk: danado, topes diarios a 0");
    }
  }
  // la coleccion. v3.15 (migracion): sin "souv2" se lee la vieja "souv" (u32, los 25 primeros) en los bits bajos;
  // sin ninguna (un guardado de antes del Y5), sin recuerdos
  souvOwned = souvLoadMask(prefs.isKey("souv2"), prefs.getULong64("souv2", 0), prefs.getUInt("souv", 0));
  // "souvD": 100 bytes (25 fechas) antes de v3.15, 180 ahora. Se lee lo que haya hasta el tamano del buffer y el
  // resto queda a 0 (un blob mas largo, de un firmware futuro, se lee por un temporal y se recorta)
  memset(souvDate, 0, sizeof(souvDate));
  if (prefs.isKey("souvD")) {
    size_t n = prefs.getBytesLength("souvD");
    if (n && n <= sizeof(souvDate)) {
      prefs.getBytes("souvD", souvDate, n);
    } else if (n > sizeof(souvDate) && n <= 64 * sizeof(uint32_t)) {
      uint32_t tmp[64] = { 0 };
      if (prefs.getBytes("souvD", tmp, n) == n) memcpy(souvDate, tmp, sizeof(souvDate));
    }
  }
  trvSlot = TRV_NONE;
  trvResPending = false;
  if (prefs.isKey("trv")) {  // sin la clave no hay viaje
    uint8_t t[16] = { 0 };
    if (prefs.getBytes("trv", t, sizeof(t)) == sizeof(t) && t[0] < BOX_SLOTS && t[1] >= 1 && t[1] <= TRV_DESTS &&
        t[2] < TRV_TIERS) {
      trvSlot = t[0];
      trvDest = t[1];
      trvTier = t[2];
      memcpy(&trvUid, t + 4, 4);
      memcpy(&trvStart, t + 8, 4);
      memcpy(&trvSeed, t + 12, 4);
    }
  }
  if (prefs.isKey("trvR") && prefs.getBytes("trvR", &trvResult, sizeof(trvResult)) == sizeof(trvResult) && trvResult.valid) {
    trvResPending = true;
    if (trvResult.item != TRV_NONE && trvResult.item >= IT_COUNT) trvResult.item = TRV_NONE;  // id desconocido: se descarta
    if (trvResult.item == IT_BERRY_Y) trvResult.item = IT_BERRY_O;  // v4.9: ya esta en la mochila (y convertida): el aviso dice naranja
  }
  // los mapas comprados: u32 en "ybgO2"; si no esta (guardado anterior), cae al viejo "ybgO" u16
  uint32_t rawOwned = prefs.isKey("ybgO2") ? prefs.getUInt("ybgO2", 0) : (uint32_t)prefs.getUShort("ybgO", 0);
  yardOwned = rawOwned & (((1u << (YARD_MAPS + 1)) - 1u) & ~1u);
  yardChosen = prefs.getUChar("ybg", 0);
  if (yardChosen > YARD_MAPS) yardChosen = 0;
  h.bondDay = prefs.getUInt("bondD", 0);
  h.bondToday = prefs.getUChar("bondT", 0);
  // estadios: un guardado anterior no trae las claves (sin medallas, nada pagado, sin equipo)
  badges = prefs.getUChar("bdg", 0);
  badges2 = prefs.getUChar("bdg2", 0);  // backlog #7: sin la clave (una partida de antes), ninguna experta
  boxCap = prefs.getUChar("bcap", BOX_START_SLOTS);
  if (boxCap < BOX_START_SLOTS) boxCap = BOX_START_SLOTS;
  if (boxCap > BOX_SLOTS) boxCap = BOX_SLOTS;
  unlocks = prefs.getUChar("unlk", 0) & UNLK_ALL;  // v4.19: desbloqueos especiales
  unlockNewsMask = 0;
  shardForgedNews = false;
  stageDay = prefs.getUInt("stD", 0);
  stageMask = prefs.getUChar("stM", 0);
  stageMaskH = prefs.getUChar("stH", 0);  // sin la clave, todos los premios expertos de hoy por cobrar
  memset(team, 0, sizeof(team));
  if (prefs.isKey("team") && prefs.getBytes("team", team, sizeof(team)) != sizeof(team)) memset(team, 0, sizeof(team));
  // crecimiento (v1.35). Un guardado anterior no trae "grow": el nivel salia de la edad
  // (1 nivel por hora). Se traduce a la curva nueva con el mismo nivel y la barra igual de
  // llena, para que nadie suba ni baje de nivel al actualizar. Va despues de speciesId.
  if (prefs.isKey("grow")) h.growMin = prefs.getUInt("grow", 0);
  else h.growMin = h.isEgg() ? 0 : growthFromLegacyAge(h.ageMinutes);
  // siembra: la mascota actual cuenta como criada (guardados antiguos)
  if (h.speciesId >= 1) registerSpecies(h.speciesId, h.shiny);
  // caja (v1.37). Sin la clave "uid" (guardado anterior) queda a 0 y begin() le da una despues
  // de boxBoot(); un 0 guardado es un huevo, y boxBoot() lo necesita tal cual
  h.uid = prefs.getUInt("uid", 0);
  h.eggHeldFlag = prefs.getBool("eggH", false);
  // casa vacia (v1.39): solo sin bicho nacido (un corte a mitad de un despertar puede dejar "vac"
  // a medias; boxBoot decide por "boxT" y "eggH")
  h.vacant = prefs.getBool("vac", false) && h.speciesId < 0 && !h.uid;
  // v4.14: "eheir" de un huevo que ya no esta (un firmware de antes lo abrio o vacio el hueco, sin conocer la clave):
  // fuera. Si ese firmware trajo otro huevo al hueco, la marca vieja se le queda: solo cambia la etiqueta, no la
  // especie ni el temporizador (se acepta)
  if (h.eggHeir && !h.eggHeldFlag && (!h.isEgg() || h.vacant)) h.eggHeir = false;
  // v3.0: el primer cuidado del hueco 0 (sin la clave, el de la racha: hoy ya le dio su vinculo)
  h.careDay = prefs.isKey("pcd") ? prefs.getUInt("pcd", 0) : lastCareDay;
  // v3.4: lo que el hueco 0 ya conto para las medallas (de su uid; si no, nada: lo cuenta la migracion o
  // medalsUpdate) y las medallas del jugador. Sin "pm" valido, begin() migra
  h.counted = 0;
  if (prefs.isKey("pmc")) {
    uint32_t pc[2] = { 0, 0 };
    if (prefs.getBytes("pmc", pc, sizeof(pc)) == sizeof(pc) && pc[0] && pc[0] == h.uid) h.counted = (uint8_t)(pc[1] & PMB_ALL);
  }
  pmReady = pmHave = false;
  pmClear(pm);
  pmKeyBad = false;
  pmV1Have = false;
  memset(pmV1Tier, 0, sizeof(pmV1Tier));
  if (prefs.isKey("pm")) {
    pmKeyBad = true;  // (hasta ver que se puede cargar)
    PlayerMedals m;
    memset(&m, 0, sizeof(m));
    if (prefs.getBytesLength("pm") == PM_V1_SIZE) {
      // v3.22: un "pm" de la v1 (19 medallas). Se recuenta, pero con sus tramos ya pagados (medalsMigrate)
      uint8_t v1[PM_V1_SIZE];
      if (prefs.getBytes("pm", v1, sizeof(v1)) == sizeof(v1) && pmV1Tiers(v1, sizeof(v1), pmV1Tier)) {
        pmV1Have = true;
        Serial.println("pm: de la v1, se recuenta conservando sus tramos");
      } else {
        Serial.println("pm: danado, se vuelven a contar las medallas");
      }
    } else if (prefs.getBytesLength("pm") == PM_V2_SIZE) {
      // backlog #7: un "pm" de la v2 (20 medallas). Se migra entero (tramos, contadores, ids, caja); pmHave
      // queda en false, asi el siguiente save() escribe el de la v3 (un corte antes: se vuelve a migrar)
      uint8_t v2[PM_V2_SIZE];
      if (prefs.getBytes("pm", v2, sizeof(v2)) == sizeof(v2) && pmFromV2(v2, sizeof(v2), m)) {
        pm = m;
        pmReady = true;
        pmKeyBad = false;
        pendingSave = true;
        Serial.println("pm: de la v2, migrado (Campeon experto empieza en 0)");
      } else {
        Serial.println("pm: danado, se vuelven a contar las medallas");
      }
    } else if (prefs.getBytes("pm", &m, sizeof(m)) == sizeof(m) && pmValid(m)) {
      pm = m;
      pmSaved = m;
      pmReady = pmHave = true;
      pmKeyBad = false;
    } else {
      Serial.println("pm: danado, se vuelven a contar las medallas");
    }
  }
  // v3.0: el hueco 1. Sin "hm1" (un guardado de la v2.x) esta vacio
  PetLife &h1 = slotRef(1);
  h1 = vacantPetLife();
  hm1Have = false;
  if (prefs.isKey("hm1")) {
    HomeRec r;
    memset(&r, 0, sizeof(r));
    if (prefs.getBytes("hm1", &r, sizeof(r)) == sizeof(r) && homeRecValid(r)) {
      homeRecApply(r, h1);
      hm1Saved = r;
      hm1Have = true;
      if (h1.speciesId >= 1) registerSpecies(h1.speciesId, h1.shiny);
    } else {
      Serial.println("hm1: danado, el hueco 2 queda vacio");
    }
  }
}

// "hm1": el hueco 1 entero, solo si cambio (no se escribe nada mientras siga vacio sin haberse usado)
bool Pet::saveHome1() {
  HomeRec r = homeRecOf(home(1), 0);  // (sin hora: asi un hueco que no cambia no se reescribe)
  if (hm1Have ? memcmp(&r, &hm1Saved, sizeof(r)) == 0 : (r.kind == HOME_VACANT && !r.flags)) return true;
  if (prefs.putBytes("hm1", &r, sizeof(r)) != sizeof(r)) return false;
  hm1Saved = r;
  hm1Have = true;
  return true;
}


// ---------- la caja (docs/NEXT_FEATURES.md, Tarea BOX, v1.37) ----------
//
// Cada movimiento escribe primero la copia entera del bicho que se mueve y borra la de sobra al
// final, y el uid es lo ultimo que escribe save(). Asi, corte la luz donde corte, el siguiente
// arranque (boxBoot) encuentra al bicho entero en algun sitio y, como mucho, repetido:
//   guardar A en k:        1. box k = A                2. huevo activo, save() (uid 0 al final)
//   despertar B con A:     1. boxT = B   2. box k = A   3. B activo, save()   4. borrar boxT
//   despertar B con huevo: 1. boxT = B   2. eggH        3. B activo, save()   4. vaciar k   5. borrar boxT

static_assert(sizeof(((PetRecord *)0)->nick) == sizeof(((PetLife *)0)->nick), "el apodo cabe entero en el registro");

static void slotKey(char *key, uint8_t k) {
  key[0] = 'b';
  key[1] = 'o';
  key[2] = 'x';
  if (k < 10) {
    key[3] = (char)('0' + k);
    key[4] = 0;
  } else {
    key[3] = (char)('0' + (k / 10) % 10);
    key[4] = (char)('0' + k % 10);
    key[5] = 0;
  }
}

// ---------- curva de niveles v2 (growth.h, tras la v1.49) ----------
//
// Un guardado sin "gcv" cuenta el crecimiento con la curva v1 (v1.35-v1.49, hasta 3 h por nivel).
// Cada contador (el del activo, el de cada hueco de la caja y el de un despertar a medias en
// "boxT") pasa a la curva nueva con el mismo nivel y la barra igual de llena (growthFromCurveV1).
// Convertir dos veces subiria el nivel, asi que primero se calculan todos los valores nuevos y se
// escriben juntos en "gmig"; despues se aplican y al final "gcv". Un corte de luz a mitad repite
// la aplicacion desde "gmig" con los mismos valores (absolutos), nunca convierte otra vez.
// Un guardado sin "grow" (anterior a la v1.35) ya sale de load() en la curva nueva.

#define GROW_MIG_SLOTS 6  // formato fijo del blob "gmig" (pre-v1.50: 6 huecos)
struct __attribute__((packed)) GrowMig {
  uint32_t grow;                      // el activo (si hasGrow)
  uint32_t slotUid[GROW_MIG_SLOTS];   // 0 = hueco sin migrar (vacio o danado)
  uint32_t slotGrow[GROW_MIG_SLOTS];
  uint32_t tUid, tGrow;               // "boxT" (tUid 0 = no habia)
  uint8_t hasGrow;
};

void Pet::migrateGrowthCurve() {
  if (prefs.isKey("gcv")) {
    if (prefs.isKey("gmig")) prefs.remove("gmig");  // un corte justo despues de "gcv"
    return;
  }
  char key[6];
  PetRecord r;
  GrowMig m;
  memset(&m, 0, sizeof(m));
  if (!(prefs.isKey("gmig") && prefs.getBytes("gmig", &m, sizeof(m)) == sizeof(m))) {
    // 1. los valores nuevos, todos a la vez
    memset(&m, 0, sizeof(m));
    bool any = false;
    if (prefs.isKey("grow")) {
      m.hasGrow = 1;
      m.grow = growthFromCurveV1(prefs.getUInt("grow", 0));
      any = true;
    }
    for (uint8_t k = 0; k < GROW_MIG_SLOTS; k++) {
      slotKey(key, k);
      if (prefs.isKey(key) && prefs.getBytes(key, &r, sizeof(r)) == sizeof(r) && recordValid(r) && !recordIsEgg(r)) {
        m.slotUid[k] = r.uid;
        m.slotGrow[k] = growthFromCurveV1(r.growMin);
        any = true;
      }
    }
    if (prefs.isKey("boxT") && prefs.getBytes("boxT", &r, sizeof(r)) == sizeof(r) && recordValid(r)) {
      m.tUid = r.uid;
      m.tGrow = growthFromCurveV1(r.growMin);
      any = true;
    }
    // sin sitio para "gmig" se aplica igual: solo se pierde la proteccion frente a un corte
    if (any) prefs.putBytes("gmig", &m, sizeof(m));
  }
  // 2. aplicarlos (repetible)
  if (m.hasGrow) {
    growMin = m.grow;
    prefs.putUInt("grow", growMin);
  }
  for (uint8_t k = 0; k < GROW_MIG_SLOTS; k++) {
    if (!m.slotUid[k]) continue;
    slotKey(key, k);
    if (prefs.getBytes(key, &r, sizeof(r)) == sizeof(r) && recordValid(r) && r.uid == m.slotUid[k] &&
        r.growMin != m.slotGrow[k]) {
      r.growMin = m.slotGrow[k];
      recordSeal(r);
      prefs.putBytes(key, &r, sizeof(r));
    }
  }
  if (m.tUid && prefs.isKey("boxT") && prefs.getBytes("boxT", &r, sizeof(r)) == sizeof(r) && recordValid(r) &&
      r.uid == m.tUid && r.growMin != m.tGrow) {
    r.growMin = m.tGrow;
    recordSeal(r);
    prefs.putBytes("boxT", &r, sizeof(r));
  }
  // 3. hecho
  prefs.putUChar("gcv", GROW_CURVE_VER);
  if (prefs.isKey("gmig")) prefs.remove("gmig");
}

PetRecord PetLife::record(uint32_t epoch) const {
  PetRecord r;
  memset(&r, 0, sizeof(r));
  r.flags = (shiny ? REC_SHINY : 0) | (berryKnown ? REC_FAV6 : 0) | (sleeping ? REC_SLEEP : 0) |
            (careDay && careDay == bondDay ? REC_CARED : 0) |  // v3.0: su primer cuidado de ese dia, ya dado
            (sleeping && nightSleep ? REC_NIGHT : 0) |         // v3.19: dormia de noche, no una siesta
            REC_V3;  // v3.4: medals = lo que ya conto para las medallas del jugador
  r.uid = uid;
  r.speciesId = speciesId;
  memcpy(r.nick, nick, sizeof(r.nick));
  r.nick[sizeof(r.nick) - 1] = 0;
  r.ageMinutes = ageMinutes;
  r.growMin = growMin;
  r.fullness = fullness;
  r.joy = joy;
  r.energy = energy;
  r.hygiene = 100;  // v3.1: sin uso (formato del registro)
  r.poops = poops;
  r.weight = weight;
  r.geneAtk = geneAtk;
  r.geneDef = geneDef;
  r.geneSpe = geneSpe;
  r.trAtk = trAtk;
  r.trDef = trDef;
  r.trSpe = trSpe;
  r.careMistakes = careMistakes;
  r.bond = bond;
  r.bondToday = bondToday;
  r.bondDay = bondDay;
  r.medals = counted;
  r.storedEpoch = epoch;
  recordSeal(r);
  return r;
}

// Pasa a ser el bicho de r. Solo cambia lo del individuo: racha, pasos, mochila, records y Pokedex
// son del jugador, y la incubadora del hueco de casa (los campos del huevo), y se quedan. Lo que solo vive en RAM (enfriamientos,
// "mantener forma", animaciones) empieza de cero, como tras un reinicio.
void PetLife::loadRecord(const PetRecord &r) {
  vacant = false;
  uid = r.uid;
  speciesId = r.speciesId;
  prevSpeciesId = r.speciesId;
  shiny = (r.flags & REC_SHINY) != 0;
  berryKnown = (r.flags & REC_FAV6) != 0;  // v3.2: el REC_BERRY de antes (otra baya favorita) se ignora
  sleeping = (r.flags & REC_SLEEP) != 0;
  // v3.19: de noche (REC_NIGHT) se despierta solo por la mañana; una siesta no (antes todo dormido era de noche, y
  // una siesta despertada de la caja de dia se despertaba al minuto). Un registro de antes carga como siesta
  nightSleep = sleeping && (r.flags & REC_NIGHT) != 0;
  nightAwakeMin = 0;
  memcpy(nick, r.nick, sizeof(nick));
  nick[sizeof(nick) - 1] = 0;
  ageMinutes = r.ageMinutes;
  growMin = r.growMin;
  fullness = r.fullness;
  joy = r.joy;
  energy = r.energy;
  hygiene = 100;
  poops = r.poops > 3 ? 3 : r.poops;
  poopMask = (1 << poops) - 1;  // sus cacas, en los primeros huecos
  for (uint8_t i = 0; i < POOP_MAX; i++) poopAt[i] = r.ageMinutes;  // recien hechas (no lleva su edad)
  weight = r.weight;
  satedUntil = 0;  // la tarta no viaja en la caja (v1.54): quien sale de ella no esta lleno
  geneAtk = r.geneAtk;
  geneDef = r.geneDef;
  geneSpe = r.geneSpe;
  trAtk = r.trAtk;
  trDef = r.trDef;
  trSpe = r.trSpe;
  careMistakes = r.careMistakes;
  bond = r.bond;
  bondToday = r.bondToday;
  bondDay = r.bondDay;
  careDay = (r.flags & REC_CARED) ? r.bondDay : 0;  // v3.0 (un registro de antes: puede darle el suyo hoy)
  // v3.4: lo que ya conto para las medallas del jugador; un registro de antes no lo sabe (Pet::fromRecord mira
  // lo que se apunto al migrar, y si no, cuenta al despertarlo)
  counted = (r.flags & REC_V3) ? (uint8_t)(r.medals & PMB_ALL) : 0;
  ceremony = CER_NONE;
  mistakeCooldown = 0;
  neglectMin = deathMin = dyingMin = 0;
  dying = false;
  deathEgg = 0;
  goodTicks = 0;
  petBondUntil = 0;
  evoDeclinedLv = 0;
  eatUntil = heartUntil = evolveUntil = 0;
  emoteUntil = 0;
  diedNow = false;
  lastTickHour = -1;
  grumpied = dizzyPenalized = false;
  shakeN = 0;
}

void Pet::readSlot(uint8_t k) {
  char key[6];
  slotKey(key, k);
  memset(&boxRec[k], 0, sizeof(PetRecord));
  if (!prefs.isKey(key)) {
    boxSt[k] = BOX_EMPTY;
    return;
  }
  size_t n = prefs.getBytes(key, &boxRec[k], sizeof(PetRecord));
  boxSt[k] = (n == sizeof(PetRecord) && recordValid(boxRec[k])) ? BOX_OK : BOX_DAMAGED;
}

bool Pet::writeSlot(uint8_t k, PetRecord r) {
  char key[6];
  slotKey(key, k);
  recordSeal(r);
  if (prefs.putBytes(key, &r, sizeof(r)) != sizeof(r)) return false;
  boxRec[k] = r;
  boxSt[k] = BOX_OK;
  return true;
}

bool Pet::clearSlot(uint8_t k) {
  char key[6];
  slotKey(key, k);
  prefs.remove(key);
  if (prefs.isKey(key)) return false;  // no se pudo borrar: sigue donde estaba
  memset(&boxRec[k], 0, sizeof(PetRecord));
  boxSt[k] = BOX_EMPTY;
  boxEggStuck &= ~(1ul << k);
  return true;
}

int8_t Pet::slotOf(uint32_t id) const {
  if (!id) return -1;
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (boxIsPet(k) && boxRec[k].uid == id) return (int8_t)k;  // v4.16: solo bichos (un huevo no es nadie)
  return -1;
}

bool Pet::boxUidUsed(uint32_t id) const {
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (boxSt[k] == BOX_OK && boxRec[k].uid == id) return true;
  return false;
}

uint32_t Pet::newUid() const {
  for (;;) {
    uint32_t id = ((uint32_t)random(0x10000) << 16) | (uint32_t)random(0x10000);
    if (id && id != home(0).uid && id != home(1).uid && !boxUidUsed(id)) return id;  // v3.0: ni los dos de casa (v4.16: ni un huevo)
  }
}

uint8_t Pet::boxUsed() const {
  uint8_t n = 0;
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (boxSt[k] != BOX_EMPTY) n++;
  return n;
}

bool Pet::store(uint8_t k, uint8_t s) {
  if (!canStore(k, s)) return false;
  FocusGuard g(*this, s);  // v3.0: el del hueco de casa s
  if (!g.ok) return false;
  if (isEgg()) return storeEgg(k, s);  // v4.16: el huevo del patio (canStoreEgg)
  // (v3.0, hueco 1) lo que freeHome puede cambiar, por si "hm1" no llega a escribirse
  medalsUpdate();  // v3.4: lo pendiente, contado antes de la foto (asi deshacer no pierde nada del otro hueco)
  PetLife before = *this;
  MedalSnap medB = medalSnap();  // v3.4: y lo que contaron las medallas en ese save()
  uint8_t itemsB[IT_COUNT], giftsB[GIFT_MAX], giftNB = giftN, kegNB = kegN;
  int16_t kegDexB[KEGG_MAX];
  bool kegShinyB[KEGG_MAX];
  uint8_t kegOriginB[KEGG_MAX];
  memcpy(itemsB, items, sizeof(items));
  memcpy(giftsB, gifts, sizeof(gifts));
  memcpy(kegDexB, kegDex, sizeof(kegDex));
  memcpy(kegShinyB, kegShiny, sizeof(kegShiny));
  memcpy(kegOriginB, kegOrigin, sizeof(kegOrigin));
  if (!writeSlot(k, toRecord())) return false;  // 1. la copia entera, a su hueco
  // 2. el huevo que esperaba o nadie (v4.16: ya no uno de la mochila); save() deja el uid (0) casi al final (hueco 0) o
  // "hm1" (hueco 1)
  freeHome();
  if (s == 1 && !saveOk) {
    // "hm1" no se escribio: el bicho sigue en casa (y en el hueco k, que el arranque resuelve: gana la
    // copia de la caja, que es el mismo). Se deshace en RAM y se intenta vaciar k
    static_cast<PetLife &>(*this) = before;
    medalRestore(medB);
    memcpy(items, itemsB, sizeof(items));
    memcpy(gifts, giftsB, sizeof(gifts));
    giftN = giftNB;
    kegN = kegNB;
    memcpy(kegDex, kegDexB, sizeof(kegDex));
    memcpy(kegShiny, kegShinyB, sizeof(kegShiny));
    memcpy(kegOrigin, kegOriginB, sizeof(kegOrigin));
    clearSlot(k);
    return false;
  }
  gymsEnd(gymSess[s & 1], GSE_CANCEL);  // los muebles a mano: a la caja, la sesion de gimnasio se acaba
  drinkClear(s);                        // v3.33: y la Bebida energetica tambien
  pendingSave = true;
  return true;
}

bool Pet::wake(uint8_t k, uint8_t s) {
  if (!canWake(k, s)) return false;
  FocusGuard g(*this, s);  // v3.0: al hueco de casa s
  if (!g.ok) return false;
  if (boxIsEgg(k)) return wakeEgg(k, s);  // v4.18: huevo de la caja (a hueco vacio o intercambio)
  PetRecord b = boxRec[k];
  medalsUpdate();  // v3.4: lo pendiente, contado antes de la foto (asi deshacer no pierde nada del otro hueco)
  PetLife before = *this;
  MedalSnap medB = medalSnap();  // v3.4: si se deshace, B tampoco cuenta para las medallas
  bool isSwap = !vacant;         // v4.18: bicho<->bicho o bicho<->huevo: siempre intercambio (sin incubadora)
  uint8_t tsVal = (uint8_t)(s | (isSwap ? BOX_TS_SWAP : 0));
  // 0. a que hueco de casa va (y si es intercambio), antes que nada
  if (tsVal) {
    if (prefs.putUChar("boxTs", tsVal) != 1) return false;
  } else if (prefs.isKey("boxTs")) {
    prefs.remove("boxTs");
    if (prefs.isKey("boxTs")) return false;
  }
  // 1. la copia de transferencia: mientras exista, el arranque sabe que hay un despertar a medias
  if (prefs.putBytes("boxT", &b, sizeof(b)) != sizeof(b)) {
    if (tsVal) prefs.remove("boxTs");
    return false;
  }
  if (vacant) {  // hueco vacio: B pasa a casa y su hueco queda libre
    fromRecord(b);  // 2. B activo (save() escribe su uid casi al final, o "hm1")
    save();
    if (s == 1 && !saveOk) {
      static_cast<PetLife &>(*this) = before;
      medalRestore(medB);
      return false;
    }
    if (!clearSlot(k)) return true;  // 3. su hueco, libre (si falla, boxT se queda y lo hace el arranque)
  } else {  // intercambio: el bicho o el huevo de casa pasa al hueco k, y B a casa
    PetRecord outRec = isEgg() ? eggRecordOfHome(s, newUid()) : toRecord();
    if (!writeSlot(k, outRec)) {  // 2. el activo (bicho o huevo), al hueco de B
      prefs.remove("boxT");
      if (tsVal) prefs.remove("boxTs");
      return false;
    }
    fromRecord(b);  // 3.
    gymsEnd(gymSess[s & 1], GSE_CANCEL);
    drinkClear(s);  // v3.33: A se va a la Caja, su Bebida energetica tambien se acaba (como store)
    save();
    // hueco 1 sin "hm1" escrito: A/huevo ya esta en el hueco k y B solo en boxT. Se quedan boxT y boxTs: un
    // guardado que llegue, o el arranque, termina el cambio (B en casa)
    if (s == 1 && !saveOk) return false;
  }
  prefs.remove("boxT");  // hecho
  if (tsVal) prefs.remove("boxTs");
  return true;
}

// ---------- huevos en la caja (v4.16, docs/EGGS_V2.md §5) ----------
// La regla de siempre: un corte de luz deja como mucho un huevo de mas, nunca uno de menos. "boxE" marca un movimiento
// de huevo a medias (guardar el del patio, o meter uno de la mochila); despertar uno usa "boxT"/"boxTs" como un bicho

PetRecord Pet::eggRecordOfHome(uint8_t s, uint32_t uid) const {
  const PetLife &l = home(s);
  uint8_t o = homeEggOrigin(l.eggTarget, l.eggCap, l.eggHeir);
  uint8_t cap = eggShakeCapFor(l.eggCap);
  uint8_t saved = l.eggSaved > cap ? cap : l.eggSaved;
  uint32_t left = 0;
  if (yardEggOf(l)) {
    left = eggMinutesLeftOf(l);  // lo que ya le quitaron las sacudidas va dentro (y aparte en trDef, por su tope)
    if (!left) left = 1;         // (0 en el registro es "el temporizador entero")
  }
  return eggRecordOf(uid, l.eggTarget, l.eggShiny, o, left, l.eggTaps, saved, lastSeenEpoch);
}

// el hueco del foco pasa a tener el huevo de r: con especie, la suya y su tirada shiny (nunca se vuelve a sortear);
// sin ella (uno misterioso de la mochila), se sortea ahora, con el amuleto, como bagEggOut. Su tiempo sigue donde
// se quedo: se pone en el patio con la hora atrasada lo que ya llevaba (sin hora, se pone ahora entero)
void Pet::eggFromRecord(const PetRecord &r) {
  resetHome();
  vacant = false;
  eggHeldFlag = false;
  uint8_t o = eggRecordOrigin(r);
  if (r.speciesId > 0) {
    eggTarget = r.speciesId;
    eggShiny = (r.flags & REC_SHINY) != 0;
  } else {
    eggTarget = pickEggSpecies();
    bool charm = items[IT_CHARM] != 0;
    if (charm) items[IT_CHARM] = 0;
    eggShiny = (random(shinyOdds(charm)) == 0);
  }
  eggCap = eggOriginShort(o);
  eggHeir = o == EGO_HEIR;
  eggTaps = r.trAtk;
  uint8_t cap = eggShakeCapFor(eggCap);
  eggSaved = r.trDef > cap ? cap : r.trDef;
  eggPlaced = 0;
  eggShakeHave = false;
  if (!timedEggs) return;
  uint32_t total = eggHatchMinFor(eggCap), left = eggRecordMinutesLeft(r);
  if (!left || !eggClockKnown(lastSeenEpoch)) {
    if (!left) eggSaved = 0;  // aun sin poner: el temporizador entero
    placeEgg();
    return;
  }
  if (left > total) left = total;
  uint32_t done = total - left;
  uint32_t elapsed = done > eggSaved ? done - eggSaved : 0;
  if (done < eggSaved) eggSaved = (uint8_t)done;
  eggPlaced = eggPlacedFor(lastSeenEpoch, elapsed);
}

// 1. "boxE" · 2. el registro del huevo en el hueco k · 3. el hueco de casa vacio (save: "vac" / "hm1") · 4. sin "boxE".
// Con el foco en s (store). No saca otro huevo de la mochila: el hueco se queda vacio
bool Pet::storeEgg(uint8_t k, uint8_t s) {
  PetLife before = *this;
  uint32_t id = newUid();
  PetRecord r = eggRecordOfHome(s, id);
  uint8_t e[BOXE_LEN] = { s, k };
  memcpy(e + 2, &id, 4);
  if (prefs.putBytes("boxE", e, sizeof(e)) != sizeof(e)) return false;
  if (!writeSlot(k, r)) {
    prefs.remove("boxE");
    return false;
  }
  vacate(true);
  if (s == 1 && !saveOk) {
    // "hm1" no llego: el huevo sigue en casa. Se deshace en RAM y se vacia k (si no, el arranque lo hace con "boxE")
    static_cast<PetLife &>(*this) = before;
    if (clearSlot(k)) prefs.remove("boxE");
    return false;
  }
  prefs.remove("boxE");
  return true;
}

// v4.18: despertar un huevo de la caja (a hueco vacio o intercambiado con un bicho o un huevo de casa).
// 0. "boxTs" (hueco + BOX_TS_SWAP si es intercambio) · 1. "boxT" = el registro ·
// (vacio): 2. el huevo en casa, save() · 3. el hueco k libre · 4. sin "boxT"/"boxTs".
// (intercambio): 2. el bicho o huevo de casa al hueco k · 3. el huevo en casa, save() · 4. sin "boxT"/"boxTs".
bool Pet::wakeEgg(uint8_t k, uint8_t s) {
  PetRecord b = boxRec[k];
  medalsUpdate();
  PetLife before = *this;
  MedalSnap medB = medalSnap();
  uint8_t charmB = items[IT_CHARM];
  bool isSwap = !vacant;
  uint8_t tsVal = (uint8_t)(s | (isSwap ? BOX_TS_SWAP : 0));
  if (tsVal) {
    if (prefs.putUChar("boxTs", tsVal) != 1) return false;
  } else if (prefs.isKey("boxTs")) {
    prefs.remove("boxTs");
    if (prefs.isKey("boxTs")) return false;
  }
  if (prefs.putBytes("boxT", &b, sizeof(b)) != sizeof(b)) {
    if (tsVal) prefs.remove("boxTs");
    return false;
  }
  if (vacant) {
    eggFromRecord(b);
    save();
    if (s == 1 && !saveOk) {  // "hm1" no llego: boxT y boxTs se quedan (el arranque deja el huevo en la caja)
      static_cast<PetLife &>(*this) = before;
      medalRestore(medB);
      items[IT_CHARM] = charmB;
      return false;
    }
    if (!clearSlot(k)) {  // (si falla, boxT se queda y lo hace el arranque; hasta entonces no se despierta otra vez)
      boxEggStuck |= (1ul << k);
      return true;
    }
  } else {
    PetRecord outRec = isEgg() ? eggRecordOfHome(s, newUid()) : toRecord();
    if (!writeSlot(k, outRec)) {
      prefs.remove("boxT");
      if (tsVal) prefs.remove("boxTs");
      return false;
    }
    eggFromRecord(b);
    gymsEnd(gymSess[s & 1], GSE_CANCEL);
    drinkClear(s);
    save();
    if (s == 1 && !saveOk) return false;
  }
  prefs.remove("boxT");
  if (tsVal) prefs.remove("boxTs");
  return true;
}

// 1. "boxE" (con los huevos y los conocidos de antes) · 2. el registro en el hueco k · 3. la mochila sin el (un
// conocido: la lista antes que "bpack", como en v4.14) · 4. sin "boxE"
bool Pet::boxPutEgg(uint8_t k, int8_t pick) {
  if (!canPutEgg(k)) return false;
  kegFit();
  if (pick == EGG_PICK_FIRST) pick = kegN ? 0 : EGG_PICK_MYSTERY;
  int16_t dex = 0;
  bool sh = false;
  uint8_t o = 0;
  if (pick == EGG_PICK_MYSTERY) {
    if (!mysteryEggs()) return false;
  } else if (pick < 0 || pick >= (int8_t)kegN) {
    return false;
  } else {
    dex = kegDex[pick];
    sh = kegShiny[pick];
    o = kegOrigin[pick];
  }
  uint32_t id = newUid();
  uint8_t e[BOXE_LEN] = { BOXE_BAG, k };
  memcpy(e + 2, &id, 4);
  e[6] = items[IT_EGG];
  e[7] = kegN;
  e[8] = (uint8_t)pick;
  if (prefs.putBytes("boxE", e, sizeof(e)) != sizeof(e)) return false;
  if (!writeSlot(k, eggRecordOf(id, dex, sh, o, 0, 0, 0, lastSeenEpoch))) {
    prefs.remove("boxE");
    return false;
  }
  if (pick >= 0) {
    for (uint8_t i = (uint8_t)pick + 1; i < kegN; i++) {
      kegDex[i - 1] = kegDex[i];
      kegShiny[i - 1] = kegShiny[i];
      kegOrigin[i - 1] = kegOrigin[i];
    }
    kegN--;
  }
  items[IT_EGG]--;
  if (pick >= 0) saveKnownEggs();
  putPack();
  prefs.remove("boxE");
  return true;
}

bool Pet::canDeleteBagEgg() const {
  if (!items[IT_EGG] || starterPick) return false;
  // (un huevo envuelto no cuenta: sin bicho nadie lo abre)
  return eggsOwned() > 1 || boxHasAny() || !home(0).isVacant() || !home(1).isVacant();
}

// la lista antes que "bpack", como boxPutEgg: cortado entre las dos, el huevo vuelve como misterioso. Al reves
// kegFit quitaria el ultimo de la lista, que no es el elegido
bool Pet::deleteBagEgg(int8_t pick) {
  if (!canDeleteBagEgg()) return false;
  kegFit();
  if (pick == EGG_PICK_MYSTERY) {
    if (!mysteryEggs()) return false;
    items[IT_EGG]--;
  } else {
    if (pick < 0 || pick >= (int8_t)kegN) return false;
    int16_t d = kegDex[pick];
    bool sh = kegShiny[pick];
    uint8_t o = kegOrigin[pick];
    for (uint8_t i = (uint8_t)pick + 1; i < kegN; i++) {
      kegDex[i - 1] = kegDex[i];
      kegShiny[i - 1] = kegShiny[i];
      kegOrigin[i - 1] = kegOrigin[i];
    }
    kegN--;
    if (!saveKnownEggs()) {  // NVS no escribe: no se borra nada
      for (uint8_t i = kegN; i > (uint8_t)pick; i--) {
        kegDex[i] = kegDex[i - 1];
        kegShiny[i] = kegShiny[i - 1];
        kegOrigin[i] = kegOrigin[i - 1];
      }
      kegDex[pick] = d;
      kegShiny[pick] = sh;
      kegOrigin[pick] = o;
      kegN++;
      return false;
    }
    items[IT_EGG]--;
  }
  putPack();
  return true;
}

// un movimiento de huevo cortado ("boxE"): si el registro llego al hueco y el origen aun lo tiene, se deshace (el
// hueco se vacia; un conocido que ya salio de la lista vuelve a su sitio); si el origen ya no lo tiene, se queda
void Pet::boxBootEgg() {
  if (!prefs.isKey("boxE")) return;
  uint8_t e[BOXE_LEN] = { 0 };
  if (prefs.getBytes("boxE", e, sizeof(e)) == sizeof(e)) {
    uint8_t k = e[1];
    uint32_t id;
    memcpy(&id, e + 2, 4);
    if (k < BOX_SLOTS && boxIsEgg(k) && boxRec[k].uid == id) {
      PetRecord r = boxRec[k];
      if (e[0] == BOXE_BAG) {
        if (items[IT_EGG] == e[6]) {  // la mochila aun lo cuenta
          if (eggRecordOrigin(r) && r.speciesId > 0 && kegN + 1 == e[7] && kegN < KEGG_MAX) {
            uint8_t at = e[8] < kegN ? e[8] : kegN;  // salio de la lista y no de "bpack": vuelve a su sitio
            for (uint8_t i = kegN; i > at; i--) {
              kegDex[i] = kegDex[i - 1];
              kegShiny[i] = kegShiny[i - 1];
              kegOrigin[i] = kegOrigin[i - 1];
            }
            kegDex[at] = r.speciesId;
            kegShiny[at] = (r.flags & REC_SHINY) != 0;
            kegOrigin[at] = eggRecordOrigin(r);
            kegN++;
            kegFit();
            saveKnownEggs();
          }
          if (!clearSlot(k)) return;  // ("boxE" se queda hasta que se pueda vaciar: el siguiente arranque)
        }
      } else if (e[0] < HOME_SLOTS) {
        FocusGuard g(*this, e[0]);
        if (!g.ok) return;
        if (isEgg() && !vacant) {
          // el hueco de casa aun tiene el huevo: se queda en casa y el hueco de la caja se vacia. Un save() cortado
          // del hueco 0 pudo borrar su hora ("yegg") antes de "vac": entonces se rehace desde la copia, con la ultima
          // hora guardada ("seen"; al arrancar aun no hay reloj)
          if (!eggPlaced || (r.speciesId && eggTarget != r.speciesId)) {
            uint32_t keep = lastSeenEpoch;
            if (!lastSeenEpoch) lastSeenEpoch = prefs.getUInt("seen", 0);
            eggFromRecord(r);
            lastSeenEpoch = keep;
            save();
            if (e[0] == 1 && !saveOk) return;  // ("boxE" se queda: el siguiente arranque lo intenta otra vez)
          }
          if (!clearSlot(k)) return;  // (idem)
        }
      }
    }
  }
  prefs.remove("boxE");
}

bool Pet::boxClear(uint8_t k) {
  if (k >= BOX_SLOTS) return false;
  if (slotTravelling(k)) travelCancel();  // Y5: forzar el borrado de un viajero cancela el viaje (antes que el hueco)
  return boxSt[k] == BOX_EMPTY || clearSlot(k);
}

bool Pet::boxPut(uint8_t k, PetRecord r) {
  if (k >= BOX_SLOTS || boxSt[k] != BOX_EMPTY || r.speciesId < 1 || r.speciesId > DEX_COUNT) return false;
  r.uid = newUid();
  if (!writeSlot(k, r)) return false;
  if ((uint8_t)(k + 1) > boxCap) {
    boxCap = (uint8_t)(k + 1);
    prefs.putUChar("bcap", boxCap);
  }
  return true;
}

// Al arrancar, antes que nada: lee los huecos y, si un corte de luz pillo un movimiento a medias,
// lo termina o lo deshace. El uid guardado del activo dice hasta donde llego save() (va el ultimo); el
// del hueco 1 (v3.0), "hm1". "boxTs" dice a que hueco de casa iba un despertar cortado (sin el, al 0).
void Pet::boxBoot() {
  for (uint8_t k = 0; k < BOX_SLOTS; k++) readSlot(k);
  boxBootEgg();  // v4.16: un huevo a medias entre casa / la mochila y la caja
  bool hasTs = prefs.isKey("boxTs");
  uint8_t tsRaw = hasTs ? prefs.getUChar("boxTs", 0) : 0;
  uint8_t ts = tsRaw & 1;
  bool tsSwap = (tsRaw & BOX_TS_SWAP) != 0;
  PetRecord t;
  memset(&t, 0, sizeof(t));
  bool hasT = prefs.isKey("boxT");
  bool tOk = hasT && prefs.getBytes("boxT", &t, sizeof(t)) == sizeof(t) && recordValid(t);
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    boxBootSlot(s, hasT && s == ts, tsSwap, t, tOk);
  }
  if (hasT) prefs.remove("boxT");
  if (hasTs) prefs.remove("boxTs");
  // v3.0: el mismo bicho en los dos huecos de casa (no deberia pasar): se queda en el 0
  if (home(1).hatched() && home(1).uid && home(1).uid == home(0).uid) {
    Serial.println("box: el hueco 2 repetia al 1, se vacia");
    FocusGuard g(*this, 1);
    if (g.ok) {
      if (eggHeldFlag) newEgg();  // el huevo que esperaba en su incubadora vuelve ya (no al otro arranque)
      else vacate();
    }
  }
  boxBootLegacyHeld();  // v4.18: migra cualquier huevo viejo de la incubadora (eggHeldFlag) a la caja o mochila
  // v4.20: una partida de antes con bichos/huevos en huecos >= boxCap nunca los oculta ni bloquea
  for (uint8_t k = 0; k < BOX_SLOTS; k++)
    if (boxSt[k] != BOX_EMPTY && (uint8_t)(k + 1) > boxCap) boxCap = (uint8_t)(k + 1);
}

// lo de un hueco de casa (el del foco). wakeHere: el despertar cortado ("boxT" = t) iba a este hueco
void Pet::boxBootSlot(uint8_t s, bool wakeHere, bool wakeSwap, const PetRecord &t, bool tOk) {
  if (wakeHere && tOk && recordIsEgg(t)) {
    if (wakeSwap) {
      // v4.18: intercambio de un huevo de la caja con un bicho o huevo de casa. Si el huevo de la caja sigue en su
      // hueco (boxUidUsed), writeSlot no llego y casa sigue entera: deshacer (no tocar nada). Si ya no esta en la
      // caja, el de casa ya entro en la caja y t solo esta en boxT: terminar en casa
      if (!boxUidUsed(t.uid)) {
        uint8_t o = eggRecordOrigin(t);
        bool done = !uid && t.speciesId > 0 && isEgg() && !vacant && eggTarget == t.speciesId &&
                    eggTaps == t.trAtk && eggCap == eggOriginShort(o) && eggHeir == (o == EGO_HEIR) && (!timedEggs || eggPlaced);
        if (!done) {
          uint32_t keep = lastSeenEpoch;
          if (!lastSeenEpoch) lastSeenEpoch = prefs.getUInt("seen", 0);
          eggFromRecord(t);
          lastSeenEpoch = keep;
          save();
        }
      }
    } else {
      // v4.16: un huevo que se despertaba a un hueco vacio. Con el huevo en casa, hecho: su copia de la caja
      // se va ("ecap"/"eheir" van despues de "vac" en save(): se reponen desde el origen). Vacio: sigue en la caja
      if (isEgg() && !vacant) {
        for (uint8_t k = 0; k < BOX_SLOTS; k++)
          if (boxSt[k] == BOX_OK && boxRec[k].uid == t.uid) clearSlot(k);
        uint8_t o = eggRecordOrigin(t);
        if (eggCap != eggOriginShort(o) || eggHeir != (o == EGO_HEIR)) {
          eggCap = eggOriginShort(o);
          eggHeir = o == EGO_HEIR;
          save();
        }
      } else if (vacant) {
        vacate();  // (las claves del huevo que el save() cortado llego a escribir)
      }
    }
  } else if (wakeHere) {
    if (tOk && uid == t.uid) {
      // el despertar llego a guardar a B: solo puede quedar su copia en el hueco (si venia de vacio)
      for (uint8_t k = 0; k < BOX_SLOTS; k++)
        if (boxSt[k] == BOX_OK && boxRec[k].uid == uid) clearSlot(k);
    } else if (tOk && ((wakeSwap && slotOf(t.uid) < 0) || (!wakeSwap && uid && slotOf(uid) >= 0))) {
      // intercambio cortado con el activo (bicho o huevo) ya en el hueco de B: B solo esta en boxT. Se termina.
      fromRecord(t);
      save();
    } else if (!wakeSwap && !uid) {
      // despertar a hueco vacio (o guardado viejo con eggH) que no llego a guardar a B (B sigue en su hueco)
      if (eggHeldFlag) newEgg();
      else vacate();
    }
  }
  // un guardado cortado antes de que el huevo quedara escrito: la copia del hueco esta entera y
  // la del activo puede estar a medias. Gana la del hueco y el hueco se vacia (se guarda otra vez)
  int8_t k = slotOf(uid);
  if (k >= 0) {
    fromRecord(boxRec[k]);
    save();
    clearSlot((uint8_t)k);
  }
  // el huevo solo espera mientras hay un bicho nacido despierto (un corte entre el uid y "eggH").
  // Con el hueco vacio no deberia pasar nunca; si pasa, el huevo que esperaba vuelve a casa
  if (isEgg() && eggHeldFlag) {
    if (vacant) {
      newEgg();
    } else {
      eggHeldFlag = false;
      if (s == 0) prefs.putBool("eggH", false);
      else saveHome1();
    }
  }
}

// v4.18: ya no existe la incubadora oculta (despertar un bicho sobre un huevo los intercambia). Si una partida
// guardada de antes trae eggHeldFlag con un bicho nacido, se migra a un hueco vacio de la caja (conservando especie,
// tirada y tiempo) o, si la caja esta llena, de vuelta a la mochila (nunca se pierde)
void Pet::boxBootLegacyHeld() {
  for (uint8_t s = 0; s < HOME_SLOTS; s++) {
    if (!home(s).hatched() || !home(s).eggHeldFlag) continue;
    FocusGuard g(*this, s);
    if (!g.ok) continue;
    int8_t k = boxFirstEmpty();
    if (k >= 0) {
      uint8_t o = homeEggOrigin(eggTarget, eggCap, eggHeir);
      uint8_t cap = eggShakeCapFor(eggCap);
      uint8_t saved = eggSaved > cap ? cap : eggSaved;
      uint32_t left = 0;
      if (timedEggs && eggPlaced) {
        uint32_t ep = lastSeenEpoch ? lastSeenEpoch : prefs.getUInt("seen", 0);
        left = ::eggMinutesLeft(eggPlaced, ep, saved, eggCap);
        if (!left) left = 1;
      }
      PetRecord er = eggRecordOf(newUid(), eggTarget, eggShiny, o, left, eggTaps, saved, lastSeenEpoch);
      if (writeSlot((uint8_t)k, er)) {
        eggHeldFlag = false;
        eggCap = false;
        eggHeir = false;
        eggPlaced = 0;
        eggSaved = 0;
        eggTaps = 0;
        save();
      }
    } else if (items[IT_EGG] < EGG_MAX) {
      items[IT_EGG]++;
      uint8_t o = homeEggOrigin(eggTarget, eggCap, eggHeir); if (o) kegPush(eggTarget, eggShiny, o, true);
      saveBag();
      eggHeldFlag = false;
      eggCap = false;
      eggHeir = false;
      eggPlaced = 0;
      eggSaved = 0;
      eggTaps = 0;
      save();
    }
  }
}
