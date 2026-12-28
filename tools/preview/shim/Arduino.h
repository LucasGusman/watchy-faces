#pragma once
// Just enough of Arduino to compile Adafruit_GFX on a PC.
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define ARDUINO 10819
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
#define pgm_read_pointer(p) ((void *)*(p))
typedef bool boolean;
typedef uint8_t byte;
class __FlashStringHelper;
#define radians(d) ((d) * M_PI / 180)
#define degrees(r) ((r) * 180 / M_PI)
inline void yield() {}
class String : public std::string {
public:
  using std::string::string;
};
#include "Print.h"
