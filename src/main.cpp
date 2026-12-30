// Watchy starter firmware: several faces, switchable by button or phone.
//   Press:  Up/Down = previous/next starred face, Back = phone sync, Menu = menu
//   Hold:   Up = dark mode, Down on Mission Clock = launch details,
//           Down on an animated face = play it
#include "faces/faces.h"
#include "settings.h"
#include "store.h"
#include "sync/sync.h"
#include "version.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Watchy.h>
#include <esp_ota_ops.h>

extern long gmtOffset;  // the Watchy library's "Sync NTP" uses this
RTC_DATA_ATTR static uint32_t buzzedForLaunch;
RTC_DATA_ATTR static uint8_t detailsMinutes;  // launch details stay up while this is above 0
static const uint32_t HOLD_MS = 600;
static const uint32_t PLAY_MS = 4000;  // how long an animated face moves after a button press
static int frame = 0;                   // the picture an animated face is showing
static volatile bool backPressed;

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
    d.dark = config.dark;
    d.launchDetails = launchDetails();
    d.wifi = WIFI_CONFIGURED;
    d.frame = frame;
    if (detailsMinutes && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) detailsMinutes--;
    if (detailsMinutes && onMission()) drawMissionDetails(display, d);
    else FACES[config.face].draw(display, d);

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
      detailsMinutes = 0;
      Watchy::handleButtonPress();
      return;
    }
    // Needed after deep sleep, or the pins always read as released.
    pinMode(BACK_BTN_PIN, INPUT);
    pinMode(UP_BTN_PIN, INPUT);
    pinMode(DOWN_BTN_PIN, INPUT);
    if (detailsMinutes) {  // any button closes the details
      detailsMinutes = 0;
      redraw(true);
    } else if (button & BACK_BTN_MASK) {
      phoneSync();
    } else if ((button & UP_BTN_MASK) && heldLong(UP_BTN_PIN)) {
      config.dark = !config.dark;
      saveConfig();
      redraw(false);  // a full refresh, so no ghost of the old colors stays
    } else if ((button & DOWN_BTN_MASK) && onMission() && heldLong(DOWN_BTN_PIN)) {
      detailsMinutes = 2;
      redraw(true);
    } else if ((button & DOWN_BTN_MASK) && animated() && heldLong(DOWN_BTN_PIN)) {
      play();
    } else if (button & (UP_BTN_MASK | DOWN_BTN_MASK)) {
      int next = nextFace(config.face, (button & DOWN_BTN_MASK) ? 1 : -1);
      if (next != config.face) {  // the same one if it is the only starred face
        config.face = next;
        saveConfig();
        redraw(true);
        if (animated()) play();
      }
    }
    waitForRelease();
  }

  void message(const char *title, const char *a, const char *b, bool big = false,
               const char *footer = nullptr) {
    display.setFullWindow();
    display.fillScreen(config.dark ? GxEPD_BLACK : GxEPD_WHITE);
    display.setTextColor(config.dark ? GxEPD_WHITE : GxEPD_BLACK);
    display.setFont(&FreeSansBold12pt7b);
    centerText(display, title, 100, 40);
    if (big) display.setFont(&FreeSansBold24pt7b);
    centerText(display, a, 100, 110);
    display.setFont(&FreeSans9pt7b);
    centerText(display, b, 100, footer ? 150 : 160);
    if (footer) centerText(display, footer, 100, 185);
    display.display(true);
  }

private:
  bool animated() { return FACES[config.face].frames > 1; }
  bool onMission() { return FACES[config.face].draw == drawMission; }

  void redraw(bool partial) {
    RTC.read(currentTime);
    showWatchFace(partial);
  }

  // Moves an animated face for a few seconds, then leaves it on its still
  // picture. Back must always open phone sync, so it is watched throughout.
  void play() {
    backPressed = false;
    // Replaces the library's nap while the screen updates, which would miss a press.
    display.epd2.setBusyCallback([](const void *) {
      if (digitalRead(BACK_BTN_PIN)) backPressed = true;
      delay(1);
    });
    const int frames = FACES[config.face].frames;
    uint32_t start = millis();
    for (int i = 1; !backPressed && (millis() - start < PLAY_MS || i % frames); i++) {
      frame = i % frames;
      drawWatchFace();
      display.display(true);
      if (digitalRead(BACK_BTN_PIN)) backPressed = true;
    }
    frame = 0;
    display.epd2.setBusyCallback(WatchyDisplay::busyCallback);
    if (backPressed) phoneSync();  // draws the face again when it closes
    else redraw(true);
  }

  // True once the button has been down for HOLD_MS since the watch woke up.
  // Buzzes, so you know you can let go.
  bool heldLong(int pin) {
    while (digitalRead(pin) == HIGH) {
      if (millis() >= HOLD_MS) {
        vibMotor(40, 2);
        return true;
      }
      delay(5);
    }
    return false;
  }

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
      watch.message("Phone sync", text, "Back to cancel", true, "Version " FW_VERSION);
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
