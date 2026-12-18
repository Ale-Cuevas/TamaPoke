#include "sdmon.h"
#include "board.h"
#include <FS.h>
#if BOARD_HAS_SD
#include <SD_MMC.h>
#define SPRITE_FS SD_MMC
#else
// AMOLED-1.75C: sin ranura SD. Los mismos ficheros (/mons/..., /yard/...) viven en la particion FAT
// "ffat" de la flash interna (partitions_175c_32MB.csv), con la misma API: sdReady, los cargadores, PUT,
// LS y SDINFO. Se llena con tools/flash_image.py (imagen FAT de una vez) o con tools/send_sd.py por serie
#include <FFat.h>
#define SPRITE_FS FFat
#include "flashset.h"
#endif

bool sdReady = false;
bool sdDirty = false;
SdThumbs thumbs;

bool PmdMon::load(int16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[28];
  snprintf(path, sizeof(path), "/mons/p%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SPRITE_FS.open(path, FILE_READ);
  if (!f && shiny) {  // sin shiny PMD: usa el normal
    snprintf(path, sizeof(path), "/mons/p%03u.bin", dexNum);
    f = SPRITE_FS.open(path, FILE_READ);
  }
  if (!f) return false;

  uint32_t size = f.size();
  if (size < 7 || size > 3UL * 1024 * 1024) { f.close(); return false; }
  blob = (uint8_t *)ps_malloc(size);
  if (!blob || f.read(blob, size) != size || memcmp(blob, "TPK2", 4) != 0) {
    if (blob) { free(blob); blob = nullptr; }
    f.close();
    return false;
  }
  f.close();

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  // las nActs contadas y luego la cola de acciones extra (ids >= 12, WalkU/WalkD): el firmware
  // viejo solo lee las contadas. Un id desconocido se salta; un registro roto en las contadas
  // invalida el fichero, en la cola solo corta la lectura
  for (uint16_t i = 0; p + 4 <= end; i++) {
    bool counted = i < nActs;
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    // valida que ms[] y los datos del frame caben en el blob (archivo truncado)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (nf > 24 || w == 0 || h == 0 || nf == 0 || p + bytes > end) {
      if (counted) { unload(); return false; }
      break;
    }
    if (id >= PMD_NACTS) { p += bytes; continue; }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      if (a.ms[k] == 0) a.ms[k] = 100;  // nunca 0: pmdFrameAt() giraria sin avanzar
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // fila mas baja con contenido en cualquier frame: anclar por los pies
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  loaded = true;
  Serial.printf("cargado %s (%u KB)\n", path, size / 1024);
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

void SdThumbs::unload() {
  if (data) { free(data); data = nullptr; }
  loaded = false;
  count = 0;
  size = 0;
}

bool SdThumbs::load() {
  unload();  // recargar sin fugar el blob anterior
  if (!sdReady) return false;
  File f = SPRITE_FS.open("/mons/thumbs.bin", FILE_READ);
  if (!f) {
    Serial.println("sin thumbs.bin (galeria sin miniaturas)");
    return false;
  }
  uint32_t sz = f.size();
  // acota el tamano: evita un ps_malloc absurdo con un archivo corrupto
  if (sz < 10 || sz > 2UL * 1024 * 1024) {
    Serial.println("thumbs.bin invalido (tamano)");
    f.close();
    return false;
  }
  data = (uint8_t *)ps_malloc(sz);
  if (!data || f.read(data, sz) != sz || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs.bin invalido");
    if (data) { free(data); data = nullptr; }
    f.close();
    return false;
  }
  f.close();
  memcpy(&count, data + 4, 2);
  // la tabla de offsets (uno por especie) debe caber entera en lo leido
  if ((uint32_t)6 + 4UL * count > sz) {
    Serial.println("thumbs.bin invalido (tabla de offsets)");
    unload();
    return false;
  }
  size = sz;
  loaded = true;
  Serial.printf("miniaturas cargadas: %u (%u KB)\n", count, sz / 1024);
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  // el offset viene del fichero sin comprobar: sin esto, un thumbs.bin truncado
  // o corrupto hacia leer fuera de la reserva de PSRAM
  if (off == 0) return nullptr;  // make_thumbs.py: especie sin sprite (noart.h) -> sin miniatura, el firmware pinta el numero
  if (off > size - 3) return nullptr;  // la cabecera w,h,palCount debe caber (size >= 10 siempre)
  uint32_t need = 3 + (uint32_t)data[off + 2] * 2 + (uint32_t)data[off] * data[off + 1];
  if (need > size || off > size - need) return nullptr;  // y el blob entero tambien
  return data + off;
}

bool sdBegin() {
#if BOARD_HAS_SD
  SD_MMC.setPins(BOARD_SD_CLK, BOARD_SD_CMD, BOARD_SD_D0);  // 1-bit, como el BSP de Waveshare
  sdReady = SD_MMC.begin("/sdcard", true /* modo 1-bit */, true /* formatea si no monta */);
  if (sdReady) {
    Serial.printf("SD montada: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
    SD_MMC.mkdir("/mons");
    SD_MMC.mkdir("/yard");  // fondos del patio (v2.0): /yard/NN.bin, de tools/pack_yard.py
  } else {
    Serial.println("SD no detectada (el juego usa los sprites de flash)");
  }
#else
  // primero sin formatear: una imagen que no monta (otra geometria, sin la capa de wear levelling) no se borra
  // sin avisar. Si no monta, se dice y se formatea: queda vacia y se llena con PUT o volviendo a grabar la imagen
  sdReady = FFat.begin(false, BOARD_FFAT_PATH, 10, BOARD_FFAT_LABEL);
  if (!sdReady) {
    Serial.println("FFat mount failed - formatting (sprite image must be re-flashed: tools/flash_image.py --flash)");
    sdReady = FFat.begin(true /* formatea */, BOARD_FFAT_PATH, 10, BOARD_FFAT_LABEL);
  }
  if (sdReady) {
    Serial.printf("FFat montada: %u KB usados de %u KB\n", (unsigned)(FFat.usedBytes() / 1024),
                  (unsigned)(FFat.totalBytes() / 1024));
    FFat.mkdir("/mons");
    FFat.mkdir("/yard");
    sdLoadFlashSet();
  } else {
    Serial.println("FFat no monta (sin particion \"" BOARD_FFAT_LABEL "\"?): el juego pinta numeros");
    flashSetReset();
  }
#endif
  return sdReady;
}

bool sdLoadFlashSet() {
#if BOARD_HAS_SD
  return false;
#else
  if (!sdReady) {
    flashSetReset();
    return false;
  }
  File f = SPRITE_FS.open("/mons/flashset.bin", FILE_READ);
  if (!f) {
    flashSetReset();
    Serial.printf("sin /mons/flashset.bin (conjunto compilado: %u especies)\n", (unsigned)flashSetCount());
    return false;
  }
  uint8_t buf[FLASH_SET_BIN_SIZE];
  const size_t sz = f.size();
  const size_t n = (sz == FLASH_SET_BIN_SIZE) ? f.read(buf, FLASH_SET_BIN_SIZE) : 0;
  f.close();
  if (n == FLASH_SET_BIN_SIZE && flashSetLoadBytes(buf, n)) {
    Serial.printf("flashset.bin cargado: %u especies\n", (unsigned)flashSetCount());
    return true;
  }
  flashSetReset();
  Serial.printf("flashset.bin invalido (conjunto compilado: %u especies)\n", (unsigned)flashSetCount());
  return false;
#endif
}

uint8_t *sdReadYardMap(uint8_t n, size_t maxLen, size_t *len) {
  *len = 0;
  if (!sdReady) return nullptr;
  char path[20];
  snprintf(path, sizeof(path), "/yard/%02u.bin", n);
  File f = SPRITE_FS.open(path, FILE_READ);
  if (!f) return nullptr;
  size_t size = f.size();
  uint8_t *buf = (size && size <= maxLen) ? (uint8_t *)ps_malloc(size) : nullptr;
  if (buf && f.read(buf, size) != size) {
    free(buf);
    buf = nullptr;
  }
  f.close();
  if (buf) *len = size;
  return buf;
}

bool SdMon::load(int16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SPRITE_FS.open(path, FILE_READ);
  if (!f && shiny) {  // sin variante shiny: usa la normal
    snprintf(path, sizeof(path), "/mons/%03u.bin", dexNum);
    f = SPRITE_FS.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("no existe %s\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read((uint8_t *)magic, 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read((uint8_t *)header, 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // acota dimensiones: evita size desbordado o absurdo con archivo corrupto
  if (f.read((uint8_t *)&palCount, 2) != 2 || palCount > 256 ||
      w == 0 || w > 256 || h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read((uint8_t *)pal, palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("sin PSRAM para el sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s truncado (%u de %u)\n", path, got, size);
    unload();
    return false;
  }

  // zoom entero para que el bicho mida ~200 px de alto en pantalla
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("cargado %s: %ux%u x%u frames @%ums, escala %u\n",
                path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// Protocolo de carga por USB (para llenar la SD sin sacarla de la placa):
//   PUT <ruta> <bytes>\n  + datos crudos   -> "OK" ... "DONE"
//   LS\n                                   -> listado de /mons y /yard
// Usar con tools/send_sd.py
// ---------------------------------------------------------------------------

bool sdWriteFile(const char *path, const uint8_t *data, size_t len) {
  if (!sdReady) return false;
  if (SPRITE_FS.exists(path)) SPRITE_FS.remove(path);  // FILE_WRITE anade al final si ya existe
  File f = SPRITE_FS.open(path, FILE_WRITE);
  if (!f) return false;
  bool ok = f.write(data, len) == len;
  f.close();
  return ok;
}

uint8_t *sdReadFile(const char *path, size_t maxLen, size_t *len) {
  *len = 0;
  if (!sdReady) return nullptr;
  File f = SPRITE_FS.open(path, FILE_READ);
  if (!f) return nullptr;
  size_t sz = f.size();
  uint8_t *data = (sz && sz <= maxLen) ? (uint8_t *)ps_malloc(sz) : nullptr;
  if (data && f.read(data, sz) != sz) {
    free(data);
    data = nullptr;
  }
  f.close();
  if (data) *len = sz;
  return data;
}

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    int sp = line.lastIndexOf(' ');
    String path = line.substring(4, sp);
    uint32_t size = line.substring(sp + 1).toInt();
    if (!sdReady || size == 0 || size > 4 * 1024 * 1024) {
      Serial.println("ERR");
      return true;
    }
    if (!path.startsWith("/")) path = "/" + path;
    // acota la escritura a /mons/ y /yard/: la ruta llega tal cual de la linea serie,
    // sin sanear, asi que un PUT manipulado podria escribir en cualquier sitio de la
    // tarjeta. Los dos clientes reales (tools/send_sd.py y web/index.html) ya
    // mandan nombres con el prefijo mons/ (o yard/, los fondos del patio, v2.0).
    if (!(path.startsWith("/mons/") || path.startsWith("/yard/")) || path.indexOf("..") >= 0) {
      Serial.println("ERR");
      return true;
    }
    // FILE_WRITE ANADE al final si el fichero ya existe, asi que reintentar uno
    // que quedo a medias lo alargaba en vez de reemplazarlo: quedaba un sprite
    // corrupto y mas grande que el original. Importa mas desde que el instalador
    // reanuda transferencias cortadas, porque reintenta justo los que fallaron.
    if (SPRITE_FS.exists(path)) SPRITE_FS.remove(path);
    File f = SPRITE_FS.open(path, FILE_WRITE);
    if (!f) {
      Serial.println("ERR");
      return true;
    }
    Serial.println("OK");
    static uint8_t buf[2048];
    uint32_t remaining = size;
    Serial.setTimeout(5000);
    while (remaining > 0) {
      size_t want = remaining > sizeof(buf) ? sizeof(buf) : remaining;
      size_t n = Serial.readBytes(buf, want);
      if (n == 0) break;  // timeout
      // sin mirar el retorno, una tarjeta llena o con fallo de escritura daba
      // DONE igualmente y dejaba el fichero truncado en la SD: justo la entrada
      // corrupta contra la que hay que protegerse luego al cargar el sprite
      if (f.write(buf, n) != n) break;
      remaining -= n;
      Serial.println("#");  // ack: listo para el siguiente bloque
    }
    f.close();
    Serial.setTimeout(1000);
    sdDirty = (remaining == 0);
    Serial.println(remaining == 0 ? "DONE" : "ERR");
    return true;
  } else if (line == "SDINFO") {  // diagnostico remoto de "no me reconoce la SD"
    Serial.printf("total=%llu used=%llu\n", (unsigned long long)SPRITE_FS.totalBytes(),
                  (unsigned long long)SPRITE_FS.usedBytes());
    Serial.println("DONE");
    return true;
  } else if (line == "LS") {
    for (const char *d : { "/mons", "/yard" }) {
      File dir = SPRITE_FS.open(d);
      if (!dir) continue;
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s/%s %u\n", d + 1, e.name(), (uint32_t)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    return true;
  }
  return false;
}
