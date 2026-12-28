#pragma once
#include <stdint.h>

// What the phone and the main program exchange during a sync session.
struct SyncHooks {
  void (*showCode)(uint32_t code);
  void (*showMessage)(const char *line1, const char *line2);
  void (*setTime)(uint32_t utc, int16_t tzMinutes);
  int (*batteryPercent)();
  bool (*batteryOk)();
};

// Opens Bluetooth until the phone finishes, Back is pressed or time runs out.
void runSync(const SyncHooks &hooks);
