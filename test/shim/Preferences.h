// Shim de la API Preferences (NVS de ESP32) en memoria.
// Comparte un unico almacen global entre instancias, igual que la NVS real,
// para poder testear guardado/carga y persistencia entre "arranques".
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>

class Preferences {
public:
  bool begin(const char *name, bool readOnly = false);
  void end();
  bool clear();
  bool isKey(const char *key);
  bool remove(const char *key);

  size_t putBool(const char *k, bool v);
  size_t putUChar(const char *k, uint8_t v);
  size_t putChar(const char *k, int8_t v);
  size_t putShort(const char *k, int16_t v);
  size_t putUShort(const char *k, uint16_t v);
  size_t putInt(const char *k, int32_t v);
  size_t putUInt(const char *k, uint32_t v);
  size_t putULong64(const char *k, uint64_t v);
  size_t putBytes(const char *k, const void *v, size_t len);
  size_t putString(const char *k, const char *v);

  bool getBool(const char *k, bool def = false);
  uint8_t getUChar(const char *k, uint8_t def = 0);
  int8_t getChar(const char *k, int8_t def = 0);
  int16_t getShort(const char *k, int16_t def = 0);
  uint16_t getUShort(const char *k, uint16_t def = 0);
  int32_t getInt(const char *k, int32_t def = 0);
  uint32_t getUInt(const char *k, uint32_t def = 0);
  uint64_t getULong64(const char *k, uint64_t def = 0);
  size_t getBytesLength(const char *k);  // como la real: 0 si falta
  size_t getBytes(const char *k, void *buf, size_t maxLen);
  size_t getString(const char *k, char *buf, size_t maxLen);

private:
  std::string ns_;
  bool open_ = false;
  bool ro_ = false;
};

// helpers de test: borra toda la "NVS" simulada
void mockNvsReset();
size_t mockNvsKeyCount(const char *ns);
// corte de luz (caja, v1.37): tras n escrituras mas (put*, remove, clear) las siguientes no
// llegan a la NVS, como si la placa se hubiera apagado; -1 = sin corte. mockNvsReset() lo quita.
void mockNvsCutAfter(long n);
// una clave que no se puede escribir ni borrar (put* devuelve 0, remove false; el resto sigue); nullptr la quita. mockNvsReset() lo quita.
void mockNvsFailKey(const char *key);
long mockNvsWrites();       // escrituras hechas desde el ultimo mockNvsReset()
// foto de toda la NVS, para repetir un movimiento desde el mismo estado
void mockNvsSnapshot();
void mockNvsRestore();
