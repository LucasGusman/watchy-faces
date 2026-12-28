// Shows whatever image the phone sent, with the time on top.
#include "faces.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <stdio.h>

bool photoIsValid(const uint8_t *p, int size) {
  return size == PHOTO_SIZE && p[0] == 'W' && p[1] == 'F' && p[2] == 1 &&
         p[3] <= 2 && p[4] < SCREEN && p[5] < SCREEN && p[6] <= 1;
}

void drawPhoto(Adafruit_GFX &g, const FaceData &d) {
  if (!d.photo) {
    g.fillScreen(paper(d));
    g.setTextColor(ink(d));
    g.setFont(&FreeSansBold12pt7b);
    centerText(g, "No image yet", 100, 90);
    g.setFont(&FreeSans9pt7b);
    centerText(g, "Press Back to sync", 100, 120);
    return;
  }
  g.fillScreen(BLACK);
  g.drawBitmap(0, 0, d.photo + PHOTO_HEADER, SCREEN, SCREEN, WHITE);
  int style = d.photo[3];
  if (style == 0) return;

  char text[8];
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  g.setFont(style == 2 ? &FreeSansBold24pt7b : &FreeSansBold18pt7b);
  // Dark mode swaps the color of the time and leaves the picture alone.
  uint16_t color = (d.photo[6] != 0) != d.dark ? WHITE : BLACK;
  int cx = d.photo[4], baseline = d.photo[5] + (style == 2 ? 17 : 12);
  // Outline in the opposite color so the time stays readable on any image.
  g.setTextColor(color == WHITE ? BLACK : WHITE);
  for (int dy = -2; dy <= 2; dy++)
    for (int dx = -2; dx <= 2; dx++)
      if (dx || dy) centerText(g, text, cx + dx, baseline + dy);
  g.setTextColor(color);
  centerText(g, text, cx, baseline);
}
