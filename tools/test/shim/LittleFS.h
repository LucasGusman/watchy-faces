#pragma once
// store.cpp needs this to compile. The settings test never opens a file.
#include <stddef.h>
#include <stdint.h>
struct File {
  operator bool() const { return false; }
  int read(uint8_t *, int) { return 0; }
  size_t size() { return 0; }
  size_t write(const uint8_t *, size_t) { return 0; }
  void close() {}
};
struct { bool begin(bool) { return false; } File open(const char *, const char *) { return {}; }
         bool rename(const char *, const char *) { return false; } void end() {} } static LittleFS;
