// Watchy starter firmware: several faces, switchable by button or phone.
//   On the face:  Up/Down = previous/next face, Back = phone sync, Menu = menu
#include "faces/faces.h"
#include "settings.h"
#include "store.h"
#include "sync/sync.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Watchy.h>
#include <esp_ota_ops.h>

extern long gmtOffset;  // the Watchy library's "Sync NTP" uses this
RTC_DATA_ATTR static uint32_t buzzedForLaunch;

class FaceWatch : public Watchy {
public:
  using Watchy::Watchy;

  uint32_t utcNow() { return makeTime(currentTime) - config.tzMinutes * 60; }

  int batteryPercent() {
    // Rough: a lithium cell is about 4.2 V full and 3.3 V empty.
    return constrain((int)((getBatteryVoltage() - 3.3f) / 0.9f * 100), 0, 100);
  }

  void drawWatchFace() override {
    if (currentTime.Hour == 0 && currentTime.Minute == 0) sensor.resetStepCounter();
    static uint8_t photo[PHOTO_SIZE];
    FaceData d;
    d.year = tmYearToCalendar(currentTime.Year);
    d.month = constrain(currentTime.Month, 1, 12);
    d.day = currentTime.Day;
    d.weekday = constrain(currentTime.Wday, 1, 7) - 1;
    d.hour = currentTime.Hour;
    d.minute = currentTime.Minute;
    d.utc = utcNow();
    d.batteryPercent = batteryPercent();
    d.steps = sensor.getCounter();
    d.launchUtc = config.launchUtc;
    d.launchName = config.launchName;
    d.tzMinutes = config.tzMinutes;
    bool photoFace = FACES[config.face].draw == drawPhoto;
    d.photo = photoFace && loadPhoto(photo) ? photo : nullptr;
    FACES[config.face].draw(display, d);

    // Buzz once, ten minutes before launch.
    if (d.launchUtc > d.utc && d.launchUtc - d.utc <= 600 && buzzedForLaunch != d.launchUtc) {
      buzzedForLaunch = d.launchUtc;
      vibMotor(100, 6);
    }
    // A new firmware that crashes before this line is rolled back automatically.
    esp_ota_mark_app_valid_cancel_rollback();
  }

  void handleButtonPress() override {
    uint64_t button = esp_sleep_get_ext1_wakeup_status();
    if (guiState != WATCHFACE_STATE || (button & MENU_BTN_MASK)) {
      Watchy::handleButtonPress();
      return;
    }
    if (button & BACK_BTN_MASK) {
      phoneSync();
    } else if (button & (UP_BTN_MASK | DOWN_BTN_MASK)) {
      int step = (button & DOWN_BTN_MASK) ? 1 : FACE_COUNT - 1;
      config.face = (config.face + step) % FACE_COUNT;
      saveConfig();
      RTC.read(currentTime);
      showWatchFace(true);
    }
    waitForRelease();
  }

  void message(const char *title, const char *a, const char *b, bool big = false) {
    display.setFullWindow();
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold12pt7b);
    centerText(display, title, 100, 40);
    if (big) display.setFont(&FreeSansBold24pt7b);
    centerText(display, a, 100, 110);
    display.setFont(&FreeSans9pt7b);
    centerText(display, b, 100, 160);
    display.display(true);
  }

private:
  void waitForRelease() {  // otherwise a held button wakes the watch again at once
    uint32_t start = millis();
    while (millis() - start < 3000 && (digitalRead(BACK_BTN_PIN) || digitalRead(UP_BTN_PIN) || digitalRead(DOWN_BTN_PIN)))
      delay(10);
  }
  void phoneSync();
};

static FaceWatch watch(SETTINGS);

static const SyncHooks HOOKS = {
    .showCode = [](uint32_t code) {
      char text[8];
      snprintf(text, sizeof(text), "%06lu", (unsigned long)code);
      watch.message("Phone sync", text, "Back to cancel", true);
    },
    .showMessage = [](const char *a, const char *b) { watch.message("Phone sync", a, b); },
    .setTime = [](uint32_t utc, int16_t tz) {
      tmElements_t tm;
      breakTime(utc + tz * 60, tm);
      Watchy::RTC.set(tm);
      gmtOffset = tz * 60L;
    },
    .batteryPercent = [] { return watch.batteryPercent(); },
    .batteryOk = [] { return watch.getBatteryVoltage() > 3.6f; },
};

void FaceWatch::phoneSync() {
  pinMode(BACK_BTN_PIN, INPUT);
  pinMode(UP_BTN_PIN, INPUT);
  pinMode(DOWN_BTN_PIN, INPUT);
  // The library naps while the screen updates, which would drop Bluetooth.
  display.epd2.setBusyCallback(0);
  runSync(HOOKS);
  display.epd2.setBusyCallback(WatchyDisplay::busyCallback);
  RTC.read(currentTime);
  showWatchFace(false);
}

// Tells the Arduino core to leave a new firmware "on trial" until
// drawWatchFace() has confirmed that it works.
extern "C" bool verifyRollbackLater() { return true; }

void setup() {
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED) loadConfig();
  watch.settings.gmtOffset = config.tzMinutes * 60;
  watch.init();  // draws, then deep-sleeps. Never returns.
}

void loop() {}
