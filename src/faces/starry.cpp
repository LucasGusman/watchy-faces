// "Starry Horizon" by Dan Delany (MIT license, see starry/LICENSE), redrawn from
// the same star field and grid. The digits use a font that allows publishing.
#include "faces.h"
#include <Fonts/FreeSansBold9pt7b.h>
#include <math.h>
#include <stdio.h>
#include "starry/StarryDigits.h"
#include "starry/stars.h"

static const int HORIZON = 150, PLANET = 650;

void drawStarryHorizon(Adafruit_GFX &g, const FaceData &d) {
  g.fillScreen(paper(d));
  g.fillCircle(100, HORIZON + PLANET, PLANET, ink(d));
  for (int i = 0, y = HORIZON; i < 40; i++) {
    y += (int)fabs(sin(i / 10.0) * 10);
    if (y < SCREEN) g.drawFastHLine(0, y, SCREEN, paper(d));
  }
  for (int x = -230; x < 430; x += 20) g.drawLine(x, 200, 100, HORIZON - 25, paper(d));

  // The sky turns once an hour.
  float a = d.minute * (float)M_PI / 30, c = cosf(a), s = sinf(a);
  for (const Star &star : STARS) {
    int dx = star.x - 100, dy = star.y - 100;
    int x = 100 + c * dx + s * dy, y = 100 - s * dx + c * dy;
    if (x < 0 || y < 0 || x > 200 || y > HORIZON) continue;
    if (star.r) g.fillCircle(x, y, star.r, ink(d));
    else g.drawPixel(x, y, ink(d));
  }

  char text[24];
  g.setTextColor(ink(d));
  g.setFont(&StarryDigits);
  snprintf(text, sizeof(text), "%d:%02d", d.hour, d.minute);
  centerText(g, text, 100, 112);
  g.setFont(&FreeSansBold9pt7b);
  snprintf(text, sizeof(text), "%.3s %s %d", DAYS[d.weekday], MONTHS[d.month - 1], d.day);
  g.fillRect(38, 121, 124, 22, paper(d));
  centerText(g, text, 100, 138);
}
