#pragma once
#include <Arduino.h>

// RTC PCF85063: hora persistente mientras la placa tenga alimentacion
bool rtcBegin();
uint32_t rtcEpoch();             // segundos unix; 0 si el RTC no es valido
void rtcSetEpoch(uint32_t e);
// calibracion del PCF85063 (v4.44, registro Offset, modo 0: 4,34 ppm por paso, -64..63; positivo frena un
// reloj que adelanta). Se guarda en NVS ("rtccal") y rtcBegin la vuelve a poner. Sin chip de reloj, false.
bool rtcCalRead(uint8_t &ctrl1, int8_t &steps);
bool rtcCalWrite(int8_t steps);

// PMU AXP2101: estado de la bateria
bool batBegin();
void batSetPollMs(uint32_t ms);   // cada cuanto se lee el PMU por I2C (se alarga con la pantalla apagada)
int batPercent();                // 0-100, -1 si no hay bateria conectada
bool batCharging();
int batMillivolts();               // tension de la bateria en mV, 0 si no hay lectura
bool batShouldShutdown();          // descargada hasta el limite seguro (batcurve.h): guardar y apagar
void batPowerOff();                // apagado fisico del PMU
bool usbPresent();
bool usbPresentNow();             // sin cache (una lectura I2C): para decidir si se puede dormir

// boton PWR del AXP2101. La pulsacion corta la captura el firmware (pantalla on/off). Mantenido 4 s:
//  - 2.16: apagado fisico del PMU (el PCF85063 sigue con la hora)
//  - 1.75C (sin chip de reloj): lo hace el firmware en deep sleep, que conserva la hora (pwrhold.h,
//    softPowerOff); el PMU solo corta a los 10 s, de red de seguridad
void pwrSetup();
struct PwrKeyIrq {
  bool shortPress = false;  // pulsacion corta (al soltar)
  bool press = false;       // flanco de pulsar   (solo 1.75C)
  bool release = false;     // flanco de soltar   (solo 1.75C)
  bool longPress = false;   // lleva PWR_LONG_IRQ_MS pulsada (solo 1.75C)
};
PwrKeyIrq pwrReadIrq();  // sondear en el loop: una lectura del PMU, y la borra
