#pragma once
#include <stdint.h>

// Efectos de sonido del juego (cola, no bloqueante). El orden coincide con la
// tabla SFX de audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // tocar / boton
  SFX_EAT,      // comer
  SFX_PLAY,     // punto del minijuego / golpe
  SFX_HEART,    // le gusta / mimo
  SFX_HATCH,    // eclosion
  SFX_EVOLVE,   // evolucion
  SFX_MEDAL,    // medalla / hito
  SFX_DENY,     // accion no permitida
  SFX_BYE,      // despedida
  SFX_LEVEL,    // "+" pequeno: objeto usado, fin del minijuego (la subida de nivel es SFX_LEVELUP)
  SFX_BATTLE,   // jingle de entrada al combate (~2,5 s)
  SFX_HIT,      // golpe normal
  SFX_CRIT,     // golpe critico
  SFX_SPECIAL,  // ataque especial
  SFX_WIN,      // victoria
  SFX_LOSE,     // derrota
  SFX_LEVELUP,  // subida de nivel (v1.30): arpegio que sube, mas agudo que eclosion y evolucion
  SFX_OOPS,     // descuido (v1.30): dos notas que caen, mas suave que SFX_DENY
  SFX_STORE,    // caja (v1.37): la luz entra en su hueco (destello que baja)
  SFX_WAKE,     // caja: sale de el (destello que sube)
  SFX_POOP,     // ha hecho caca (v1.50): "plop" que cae
  SFX_ALERT,    // una necesidad llego a 0 (v1.50): tres pitidos agudos y cortos
  SFX_MORNING,  // se desperto solo a las WAKE_HOUR (v1.63): un "buenos dias" que sube y repite la ultima nota
  SFX_WILD,     // algo se mueve en el patio (v2.2): un encuentro salvaje, un aviso nervioso y una fanfarria
  SFX_NEED,     // alarma de necesidad critica (v3.11): dos pitidos agudos (SFX_ALERT son tres)
  SFX_MISS,     // la bola cae al suelo en el minijuego (v3.18): un golpe sordo que cae, mas grave que HIT y OOPS
  SFX_BUY,      // compra hecha en la tienda (v3.21): "cha-ching" de monedas, distinto de la subida de nivel
  SFX_STAR,     // PERFECTO del saco (v3.30): destello agudo que sube, mas brillante que LEVEL y PLAY
  SFX_LEGEND,   // v4.19: aparece un legendario en el patio (arpegio mistico agudo)
  SFX_COUNT
};

void audioBegin();          // init ES8311 + I2S + amplificador + tarea de audio
void sfxPlay(uint8_t id);   // encola un efecto (no bloquea el loop)
void audioSetLevel(uint8_t level);  // volumen 0..VOL_LEVELS-1 (volume.h; 0 = apagado): lo aplica y lo guarda
uint8_t audioLevel();
bool audioEnabled();                // audioLevel() > 0
bool audioBusy();                      // un efecto aun puede estar sonando: no dormir la CPU
bool audioCodecOn();                   // codec e I2S encendidos (comando POWER)
void audioPowerDown();                 // codec e I2S fuera ya (antes del deep sleep de la 1.75C)
void audioSetIdle(bool idle);          // sin uso reciente: amplificador apagado (un efecto lo enciende 4 s)
