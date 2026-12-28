#include "faces.h"
#include <string.h>

const char *const DAYS[7] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                             "Thursday", "Friday", "Saturday"};
const char *const MONTHS[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

void centerText(Adafruit_GFX &g, const char *text, int centerX, int baselineY) {
  int16_t x, y;
  uint16_t w, h;
  g.setTextWrap(false);
  g.getTextBounds(text, 0, baselineY, &x, &y, &w, &h);
  g.setCursor(centerX - w / 2 - x, baselineY);
  g.print(text);
}

void fitText(Adafruit_GFX &g, char *text, int width) {
  g.setTextWrap(false);
  for (int n = strlen(text); n > 0; n--) {
    int16_t x, y;
    uint16_t w, h;
    text[n] = 0;
    g.getTextBounds(text, 0, 50, &x, &y, &w, &h);
    if (w <= width) return;
  }
}

void drawBattery(Adafruit_GFX &g, int x, int y, int percent, uint16_t color) {
  g.drawRect(x, y, 24, 11, color);
  g.fillRect(x + 24, y + 3, 2, 5, color);
  g.fillRect(x + 2, y + 2, 20 * percent / 100, 7, color);
}

// Days-to-date conversion (Howard Hinnant's public domain algorithm).
void splitUtc(uint32_t t, int &month, int &day, int &hour, int &minute) {
  hour = (t / 3600) % 24;
  minute = (t / 60) % 60;
  uint32_t z = t / 86400 + 719468;
  uint32_t doe = z % 146097;
  uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  uint32_t mp = (5 * doy + 2) / 153;
  day = doy - (153 * mp + 2) / 5 + 1;
  month = mp < 10 ? mp + 3 : mp - 9;
}
