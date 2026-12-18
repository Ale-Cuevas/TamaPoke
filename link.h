#pragma once
// Enlace fisico ESP-NOW (link.cpp). TamaPoke.ino solo incluye esta cabecera y link_proto.h;
// WiFi.h y esp_now.h quedan dentro de link.cpp para que el render del PC use stubs.cpp.
#include <stdint.h>
#include "link_proto.h"

bool linkRadioStart(uint8_t outMac[6]);
void linkRadioStop();
bool linkRadioActive();
void linkGetMac(uint8_t outMac[6]);
LinkTransport *linkTransport();
void linkRadioDrain(LinkSession &sess, uint32_t now);
void linkAttachBot(LinkBot *bot);
