// Deep Range: the view from a small survey ship. The first half of each hour
// passes a ringed planet, the second half a comet and two moons.
#include "faces.h"
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <math.h>
#include <stdio.h>

static const int VIEW = 118;  // height of the window

// A ball lit from the left: solid, then dots that thin out into the shadow.
static void ball(Adafruit_GFX &g, int cx, int cy, int r, uint16_t light, uint16_t dark) {
  for (int y = -r; y <= r; y++)
    for (int x = -r; x <= r; x++) {
      if (x * x + y * y > r * r) continue;
      int shade = (x + y / 2) * 8 / r;  // -8 lit to 8 dark
      bool lit = shade < -1 || (shade < 2 ? (x + y) & 1 : shade < 5 && !(x & 1) && !(y & 1));
      g.drawPixel(cx + x, cy + y, lit ? light : dark);
    }
}

static void gauge(Adafruit_GFX &g, const FaceData &d, int x, const char *label, int percent) {
  g.setTextColor(ink(d));
  g.setFont(nullptr);
  g.setCursor(x, 178);
  g.print(label);
  for (int i = 0; i < 10; i++) {
    if (i * 10 < percent) g.fillRect(x + i * 8, 188, 6, 8, ink(d));
    else g.drawRect(x + i * 8, 188, 6, 8, ink(d));
  }
}

void drawDeepRange(Adafruit_GFX &g, const FaceData &d) {
  const uint16_t light = ink(d), dark = paper(d);
  g.fillScreen(dark);
  uint32_t seed = 77;  // the same sky every time
  for (int i = 0; i < 90; i++) {
    seed = seed * 1103515245 + 12345;
    int x = (seed >> 16) % 200, y = (seed >> 8) % VIEW;
    if (i % 9) g.drawPixel(x, y, light);
    else { g.drawFastHLine(x - 1, y, 3, light); g.drawFastVLine(x, y - 1, 3, light); }
  }

  int drift = d.minute % 30;  // things slide past slowly
  if (d.minute < 30) {
    int cx = 128 - drift, cy = 56, r = 34;
    // Rings: the far half first, then the planet, then the near half.
    for (int half = 0; half < 2; half++) {
      for (int a = 0; a < 720; a++) {
        float t = (a / 4.0f + (half ? 0 : 180)) * (float)M_PI / 180;
        for (int ring = 48; ring <= 66; ring++) {
          if (ring == 57 || ring == 58) continue;
          float x = ring * cosf(t), y = ring * 0.27f * sinf(t);
          int px = cx + x + y * 0.3f, py = cy + y - x * 0.3f;
          if (py < VIEW) g.drawPixel(px, py, ring == 48 || ring == 66 || (px + py) & 1 ? light : dark);
        }
      }
      if (!half) ball(g, cx, cy, r, light, dark);
    }
  } else {
    int cx = 60 + drift * 2, cy = 70 - drift;
    for (int i = 0; i < 80; i++)  // the tail: dust that thins out
      for (int w = -i / 7 - 3; w <= i / 7 + 3; w++) {
        seed = seed * 1103515245 + 12345;
        if ((seed >> 16) % 90 > (uint32_t)i + 8) g.drawPixel(cx - i + w / 3, cy + i / 3 + w, light);
      }
    g.fillCircle(cx, cy, 7, light);
    ball(g, 164, 84, 22, light, dark);
    ball(g, 30, 26, 11, light, dark);
  }

  // Window frame, then the console.
  g.fillRect(0, VIEW, 200, 200 - VIEW, dark);
  for (int i = 0; i < 3; i++) g.drawRoundRect(i, i, 200 - 2 * i, VIEW - 2 * i, 14, light);
  g.fillTriangle(0, 0, 13, 0, 0, 13, light);
  g.fillTriangle(199, 0, 186, 0, 199, 13, light);

  char text[24];
  g.setTextColor(light);
  g.setFont(&FreeSansBold24pt7b);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  g.setCursor(4, 160);
  g.print(text);
  g.setFont(&FreeSansBold9pt7b);
  snprintf(text, sizeof(text), "%.3s", DAYS[d.weekday]);
  centerText(g, text, 165, 140);
  snprintf(text, sizeof(text), "%d %s", d.day, MONTHS[d.month - 1]);
  centerText(g, text, 165, 159);
  g.drawFastHLine(4, 170, 192, light);
  gauge(g, d, 8, "POWER", d.batteryPercent);
  gauge(g, d, 113, "STEPS /10K", d.steps >= 10000 ? 100 : d.steps / 100);
}
