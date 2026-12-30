// Octo Beat: an octopus on the drums. Animated: see FaceData::frame.
#include "faces.h"
#include <Fonts/FreeSansBold24pt7b.h>
#include <math.h>
#include <stdio.h>

// A curved arm from the body to a drumstick.
static void arm(Adafruit_GFX &g, int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color) {
  for (int i = 0; i <= 40; i++) {
    float t = i / 40.0f, u = 1 - t;
    int x = u * u * x0 + 2 * u * t * x1 + t * t * x2, y = u * u * y0 + 2 * u * t * y1 + t * t * y2;
    g.fillCircle(x, y, 6 - i / 14, color);
  }
}

static void drum(Adafruit_GFX &g, int x, int y, int w, int h, uint16_t line, uint16_t fill) {
  g.fillRoundRect(x, y, w, h, 5, line);
  g.fillRect(x + 3, y + 8, w - 6, h - 13, fill);
  for (int i = 0; i + 12 <= w - 6; i += 12) {
    g.drawLine(x + 3 + i, y + 8, x + 9 + i, y + h - 6, line);
    g.drawLine(x + 9 + i, y + h - 6, x + 15 + i, y + 8, line);
  }
}

void drawOctoBeat(Adafruit_GFX &g, const FaceData &d) {
  const uint16_t line = ink(d), fill = paper(d);
  g.fillScreen(fill);
  char text[8];
  g.setTextColor(line);
  g.setFont(&FreeSansBold24pt7b);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  centerText(g, text, 100, 42);

  // Four pictures: left hits, both up, right hits, both hit.
  const int beat = d.frame % 4;
  const bool left = beat == 0 || beat == 3, right = beat >= 2;
  const int bob = beat == 1 ? -4 : beat == 3 ? 3 : 0;

  // Cymbals, tilted when hit
  for (int side = 0; side < 2; side++) {
    int cx = side ? 176 : 24, tilt = (side ? right : left) ? 5 : 0;
    if (side) tilt = -tilt;
    g.fillRect(cx - 1, 96, 3, 100, line);
    for (int i = 0; i < 4; i++) g.drawLine(cx - 21, 92 + i - tilt, cx + 21, 92 + i + tilt, line);
    g.fillCircle(cx, 91, 4, line);
  }

  // Body: a tall head with spots, eyes and a mouth
  const int y = 92 + bob;
  g.fillCircle(100, y, 32, line);
  g.fillRoundRect(72, y, 56, 48, 14, line);
  g.fillCircle(84, y - 17, 3, fill);
  g.fillCircle(93, y - 24, 2, fill);
  g.fillCircle(117, y - 19, 4, fill);
  for (int side = -1; side <= 1; side += 2) {
    int ex = 100 + side * 12;
    if (beat == 3) {  // eyes shut on the big hit
      g.fillRect(ex - 7, y + 5, 14, 3, fill);
    } else {
      g.fillCircle(ex, y + 5, 8, fill);
      g.fillCircle(ex + (beat == 0 ? -3 : beat == 2 ? 3 : 0), y + 6, 4, line);
    }
  }
  if (beat == 1 || beat == 3) g.fillCircle(100, y + 21, 5, fill);
  else g.fillRoundRect(93, y + 19, 14, 4, 2, fill);

  // Two arms rest on the floor, two play.
  arm(g, 80, y + 40, 50, y + 50, 50, 192, line);
  arm(g, 120, y + 40, 150, y + 50, 150, 192, line);
  for (int side = -1; side <= 1; side += 2) {
    bool hit = side < 0 ? left : right;
    int hx = 100 + side * 62, hy = hit ? 128 : 84;
    arm(g, 100 + side * 24, y + 30, 100 + side * 52, y + 44, hx, hy, line);
    int tipX = hx - side * (hit ? 14 : -6), tipY = hit ? 147 : 60;
    for (int i = -1; i <= 1; i++) g.drawLine(hx + i, hy, tipX + i, tipY, line);
    g.fillCircle(tipX, tipY, 3, line);
  }

  // Drums in front, with a white edge so they stand out from the arms.
  g.fillRoundRect(29, 149, 50, 38, 6, fill);
  g.fillRoundRect(121, 149, 50, 38, 6, fill);
  drum(g, 31, 151, 46, 34, line, fill);
  drum(g, 123, 151, 46, 34, line, fill);
  g.fillCircle(100, 170, 29, fill);
  g.fillCircle(100, 170, 27, line);
  g.fillCircle(100, 170, 22, fill);
  char day[4];
  g.setFont(nullptr);
  g.setTextSize(2);
  snprintf(day, sizeof(day), "%d", d.day);
  g.setCursor(d.day > 9 ? 89 : 95, 174);
  g.print(day);
  g.setTextSize(1);
  snprintf(day, sizeof(day), "%.3s", DAYS[d.weekday]);
  g.setCursor(92, 159);
  g.print(day);

  // Impact marks
  for (int side = -1; side <= 1; side += 2) {
    if (!(side < 0 ? left : right)) continue;
    int x = 100 + side * 82;
    for (int i = 0; i < 3; i++)
      for (int w = 0; w < 2; w++) g.drawLine(x + side * i * 3, 140 + i * 7 + w, x + side * (8 + i * 2), 134 + i * 9 + w, line);
  }
}
