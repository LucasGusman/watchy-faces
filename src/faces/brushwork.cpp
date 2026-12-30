// Brushwork: the time, painted by hand on a canvas, with a painter's palette below.
#include "faces.h"
#include <Fonts/FreeSansBold9pt7b.h>
#include <stdio.h>
#include <stdlib.h>

// Each digit is one or two brush strokes on a 10 x 16 grid; -1 lifts the brush.
static const int8_t STROKES[10][24] = {
    {6, 0, 2, 2, 0, 8, 2, 14, 5, 16, 9, 12, 10, 6, 8, 1, 5, 0, -2},
    {2, 4, 6, 0, 5, 8, 5, 16, -2},
    {0, 4, 3, 0, 8, 1, 9, 5, 5, 10, 0, 16, 5, 15, 10, 16, -2},
    {1, 1, 6, 0, 9, 3, 7, 7, 3, 8, 8, 9, 9, 13, 5, 16, 0, 14, -2},
    {5, 0, 2, 6, 0, 11, 10, 10, -1, -1, 8, 5, 7, 11, 7, 16, -2},
    {9, 0, 2, 1, 1, 7, 6, 6, 10, 10, 7, 15, 0, 15, -2},
    {8, 0, 3, 4, 0, 10, 2, 15, 7, 16, 10, 12, 7, 8, 1, 10, -2},
    {0, 1, 5, 0, 10, 1, 6, 8, 3, 16, -2},
    {8, 3, 5, 0, 1, 3, 4, 7, 9, 11, 6, 16, 1, 13, 3, 8, 8, 3, -2},
    {9, 5, 5, 8, 1, 5, 3, 1, 8, 0, 9, 5, 7, 11, 5, 16, -2},
};

// Tenths of a pixel, in whole numbers, so the watch and the phone page draw exactly the same.
static void dab(Adafruit_GFX &g, int x0, int y0, int x1, int y1, uint16_t color) {
  int dx = x1 - x0, dy = y1 - y0, n = (abs(dx) + abs(dy)) / 10 + 1;
  for (int i = 0; i <= n; i++) {
    int x = (x0 + dx * i / n) / 10, y = (y0 + dy * i / n) / 10;
    g.fillCircle(x, y, 4, color);
    g.fillCircle(x + 2, y - 1, 3, color);  // a flat brush, held at an angle
  }
}

static void paintDigit(Adafruit_GFX &g, int digit, int x, int y, uint16_t color) {
  int px = -1, py = -1;
  for (const int8_t *p = STROKES[digit]; p[0] != -2; p += 2) {
    if (p[0] == -1) { px = -1; continue; }
    int nx = x * 10 + p[0] * 29, ny = y * 10 + p[1] * 36;
    if (px >= 0) dab(g, px, py, nx, ny, color);
    px = nx;
    py = ny;
  }
}

void drawBrushwork(Adafruit_GFX &g, const FaceData &d) {
  const uint16_t line = ink(d), fill = paper(d);
  g.fillScreen(fill);
  // Wall: a light weave. Canvas: a stretched frame with pins along the edge.
  for (int y = 0; y < 200; y += 4)
    for (int x = (y / 4 % 2) * 4; x < 200; x += 8) g.drawPixel(x, y, line);
  g.fillRect(8, 8, 188, 112, line);
  g.fillRect(5, 5, 188, 112, fill);
  g.drawRect(5, 5, 188, 112, line);
  g.drawRect(6, 6, 186, 110, line);
  for (int x = 16; x < 190; x += 24) { g.fillRect(x, 9, 3, 2, line); g.fillRect(x, 111, 3, 2, line); }

  paintDigit(g, d.hour / 10, 17, 30, line);
  paintDigit(g, d.hour % 10, 56, 30, line);
  paintDigit(g, d.minute / 10, 111, 30, line);
  paintDigit(g, d.minute % 10, 150, 30, line);
  g.fillCircle(99, 47, 5, line);
  g.fillCircle(98, 72, 5, line);

  // Palette with a thumb hole and six paints, from empty to solid.
  for (int pass = 0; pass < 2; pass++) {
    uint16_t c = pass ? fill : line;
    int in = pass * 2;
    g.fillRoundRect(4 + in, 128 + in, 120 - 2 * in, 66 - 2 * in, 32 - in, c);
  }
  g.fillCircle(28, 170, 8, line);
  static const uint8_t PAINT[6][2] = {{30, 146}, {52, 140}, {76, 141}, {100, 146}, {108, 167}, {86, 178}};
  for (int i = 0; i < 6; i++) {
    int cx = PAINT[i][0], cy = PAINT[i][1];
    for (int y = -9; y <= 9; y++)
      for (int x = -9; x <= 9; x++) {
        if (x * x + y * y > 81) continue;
        bool on = i == 0 ? false : i == 1 ? !((x + 20) % 4) && !((y + 20) % 4) : i == 2 ? (x + y + 40) % 4 == 0
                : i == 3 ? (x + y) & 1 : i == 4 ? (y + 20) % 3 != 0 : true;
        g.drawPixel(cx + x, cy + y, on ? line : fill);
      }
    g.drawCircle(cx, cy, 9, line);
  }
  // The brush lies across the palette: handle, metal band, wet bristles.
  for (int i = 0; i < 4; i++) g.drawLine(42, 164 + i, 78, 155 + i, line);
  for (int i = 0; i < 14; i++) g.fillCircle(82 + i, 156 - i / 3, i < 6 ? 3 : (14 - i) / 3, line);

  char text[16];
  g.setFont(&FreeSansBold9pt7b);
  g.setTextColor(line);
  g.fillRect(128, 128, 68, 66, fill);
  g.drawRect(128, 128, 68, 66, line);
  snprintf(text, sizeof(text), "%.3s", DAYS[d.weekday]);
  centerText(g, text, 162, 146);
  snprintf(text, sizeof(text), "%d %s", d.day, MONTHS[d.month - 1]);
  centerText(g, text, 162, 166);
  drawBattery(g, 149, 175, d.batteryPercent, line);
}
