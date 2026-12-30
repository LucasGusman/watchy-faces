// Snail Post: a snail with a mailbox for a shell, out on its round. It crosses
// the hills once an hour, and sleeps from 22:00 to 6:00.
#include "faces.h"
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>
#include <math.h>
#include <stdio.h>

static int ground(int x) { return 112 + (int)(6 * sinf(x / 23.0f) + 3 * sinf(x / 9.0f + 1)); }

static void snail(Adafruit_GFX &g, const FaceData &d, int x, int y, bool asleep) {
  const uint16_t line = ink(d), fill = paper(d);
  // Foot and neck
  g.fillRoundRect(x - 30, y - 9, 62, 10, 5, line);
  g.fillRoundRect(x - 28, y - 7, 58, 6, 3, fill);
  if (!asleep) {
    g.fillRoundRect(x + 20, y - 33, 17, 33, 8, line);
    g.fillRoundRect(x + 22, y - 31, 13, 29, 6, fill);
    g.fillRect(x + 16, y - 7, 12, 5, fill);
    for (int i = 0; i < 2; i++) {  // eyes on stalks
      int ex = x + 23 + i * 12;
      g.fillRect(ex - 1, y - 43, 2, 13, line);
      g.fillCircle(ex, y - 45, 4, line);
      g.drawPixel(ex + 1, y - 46, fill);
    }
    g.drawLine(x + 28, y - 18, x + 33, y - 20, line);  // smile
  }
  // Mailbox shell: round top, door, spiral and flag
  g.fillRoundRect(x - 24, y - 43, 42, 38, 16, line);
  g.fillRect(x - 24, y - 24, 42, 19, line);
  g.fillRoundRect(x - 22, y - 41, 38, 34, 14, fill);
  g.fillRect(x - 22, y - 22, 38, 15, fill);
  for (int a = 0; a < 200; a++) {
    float t = a / 14.0f, r = 1 + t * 0.85f;
    g.fillRect(x - 3 + r * cosf(t), y - 24 + r * sinf(t), 2, 2, line);
  }
  if (asleep) {
    g.fillRect(x - 24, y - 45, 12, 3, line);
  } else {  // the flag is up while there is mail to deliver
    g.fillRect(x - 24, y - 56, 2, 20, line);
    g.fillRect(x - 24, y - 56, 12, 7, line);
  }
}

void drawSnailPost(Adafruit_GFX &g, const FaceData &d) {
  const uint16_t line = ink(d), fill = paper(d);
  g.fillScreen(fill);
  bool asleep = d.hour >= 22 || d.hour < 6;
  g.setTextColor(line);
  g.setTextWrap(false);

  if (asleep) {  // moon and stars, or sun
    g.fillCircle(170, 26, 13, line);
    g.fillCircle(164, 22, 12, fill);
    static const uint8_t STARS[8][2] = {{20, 18}, {52, 34}, {84, 12}, {118, 28}, {140, 50}, {34, 52}, {104, 50}, {186, 58}};
    for (auto &s : STARS) { g.drawFastHLine(s[0] - 2, s[1], 5, line); g.drawFastVLine(s[0], s[1] - 2, 5, line); }
  } else {
    g.drawCircle(170, 26, 10, line);
    g.drawCircle(170, 26, 9, line);
    for (int i = 0; i < 8; i++) {
      float a = i * (float)M_PI / 4;
      g.drawLine(170 + 14 * cosf(a), 26 + 14 * sinf(a), 170 + 19 * cosf(a), 26 + 19 * sinf(a), line);
    }
    g.drawRoundRect(22, 20, 44, 13, 6, line);  // cloud
    g.fillRoundRect(33, 12, 22, 18, 8, fill);
    g.drawRoundRect(33, 12, 22, 18, 8, line);
    g.fillRect(24, 22, 40, 9, fill);
  }

  for (int x = 0; x < 200; x++) {
    int y = ground(x);
    g.drawFastVLine(x, y, 2, line);
    for (int yy = y + 4 + x % 3 * 3; yy < 130; yy += 9)
      if (x % 4 == 0) g.drawPixel(x, yy, line);
  }
  int x = 34 + d.minute * 128 / 59;
  for (int i = 8; i < x - 32; i += 7) g.drawFastHLine(i, ground(i) - 2, 4, line);  // trail
  snail(g, d, x, ground(x) + 1, asleep);
  if (asleep) {
    g.setFont(&FreeMonoBold9pt7b);
    int zx = x > 150 ? x - 48 : x + 24;
    g.setCursor(zx, 72);
    g.print("z");
    g.setCursor(zx + 10, 62);
    g.print("Z");
  }

  // Postcard: time on the left, stamp and date on the right
  g.fillRect(4, 133, 192, 63, fill);
  g.drawRect(4, 133, 192, 63, line);
  g.drawRect(5, 134, 190, 61, line);
  g.drawFastVLine(119, 140, 49, line);
  char text[24];
  g.setFont(&FreeMonoBold18pt7b);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  centerText(g, text, 62, 166);
  g.setFont(nullptr);
  snprintf(text, sizeof(text), "%lu steps", (unsigned long)d.steps);
  centerText(g, text, 62, 178);
  snprintf(text, sizeof(text), "%.3s", DAYS[d.weekday]);
  g.setFont(&FreeMonoBold9pt7b);
  centerText(g, text, 157, 153);
  snprintf(text, sizeof(text), "%d %s", d.day, MONTHS[d.month - 1]);
  centerText(g, text, 157, 170);
  drawBattery(g, 144, 178, d.batteryPercent, line);
}
