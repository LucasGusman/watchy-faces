#pragma once
// A pretend copy of the ESP32's saved settings, with the same size rules.
#include <map>
#include <string>
#include <string.h>
#include <vector>
#include <stdint.h>
inline std::map<std::string, std::vector<uint8_t>> flash;
struct Preferences {
  void begin(const char *, bool) {}
  void end() {}
  size_t getBytesLength(const char *k) { return flash.count(k) ? flash[k].size() : 0; }
  size_t getBytes(const char *k, void *out, size_t max) {
    size_t n = getBytesLength(k);
    if (!n || n > max) return 0;
    memcpy(out, flash[k].data(), n);
    return n;
  }
  size_t putBytes(const char *k, const void *p, size_t n) {
    flash[k].assign((const uint8_t *)p, (const uint8_t *)p + n);
    return n;
  }
};
