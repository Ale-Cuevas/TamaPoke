#pragma once
#include <stdint.h>
#include "tuning.h"  // PWR_SOFTOFF_MS

// PWR mantenido en la AMOLED-1.75C (v4.28). Logica pura, con tests en test/test_pwrhold.cpp.
//
// La 1.75C no tiene chip de reloj: la hora la lleva el ESP32 y se pierde si el AXP2101 corta la
// alimentacion. Por eso ahi el apagado de 4 s no lo hace el PMU (que corta a los 10 s, de red de
// seguridad) sino el firmware: al ver PWR mantenido PWR_SOFTOFF_MS guarda y duerme el ESP32 en deep
// sleep, que sigue contando la hora (rtcbat.cpp, softPowerOff en TamaPoke.ino).
//
// El PMU no dice si la tecla esta pulsada ahora: da interrupciones que el loop recoge cada ~250 ms.
//   - pulsacion larga: la tecla lleva PWR_LONG_IRQ_MS pulsada (el umbral del PMU), y sigue
//   - flanco de bajada (press) y de subida (release): pulsar y soltar
// El flanco de pulsar llega siempre >= 1,5 s antes que el de pulsacion larga, en una lectura anterior:
// tras la larga, cualquier flanco es que la han soltado (asi da igual si el PMU llamara al reves a los dos
// flancos). Solo si los dos llegan en la misma lectura (un loop parado ~1 s guardando) se mira cual es.
// Encender tras el apagado: true si la tecla sigue pulsada hasta PWR_ON_HOLD_MS; false en cuanto se suelta
// (a dormir otra vez). down() = pulsada, ms() = millis desde el arranque, wait() = una espera corta
template <class Down, class Ms, class Wait>
bool pwrOnHeld(Down down, Ms ms, Wait wait) {
  while (down()) {
    if (ms() >= PWR_ON_HOLD_MS) return true;
    wait();
  }
  return false;
}

// La hora al encender, sin lo que el reloj adelanto dormido (SOFTOFF_DRIFT_PPM). since = la hora al apagar,
// now = la que marca ahora. Sin hora al apagar (0), o si now no es posterior, se queda como esta
inline uint32_t offClockFix(uint32_t since, uint32_t now) {
  if (!since || now <= since) return now;
  uint64_t slept = now - since;
  return now - (uint32_t)(slept * SOFTOFF_DRIFT_PPM / (1000000UL + SOFTOFF_DRIFT_PPM));
}

struct PwrHold {
  bool held = false;    // pulsacion larga vista y aun sin soltar
  uint32_t since = 0;   // millis en que se pulso (aprox.: la larga menos su umbral)

  // Una lectura de las interrupciones del PMU. true una sola vez: hay que apagar.
  bool update(bool press, bool release, bool longIrq, uint32_t now) {
    if (longIrq) {
      held = !release;  // soltada en la misma lectura: no cuenta
      since = now - PWR_LONG_IRQ_MS;
    } else if (held && (press || release)) {
      held = false;
    }
    if (held && now - since >= PWR_SOFTOFF_MS) {
      held = false;
      return true;
    }
    return false;
  }
};
