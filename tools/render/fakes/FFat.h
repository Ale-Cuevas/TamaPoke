#pragma once
// The AMOLED-1.75C's flash FAT partition (RENDER_FLAGS=-DBOARD_AMOLED_175C): the
// same host directory as the "microSD" (SD_MMC.h). Read-only use only.
#include "SD_MMC.h"

class FFatFS : public SDMMCFS {
 public:
  bool begin(bool, const char *path = "/ffat", int = 10, const char * = "ffat") {
    return SDMMCFS::begin(path, true, true);
  }
};
extern FFatFS FFat;
