// Word Search: the time is hidden in a puzzle, and the watch has found it for you.
#include "faces.h"
#include <Fonts/FreeSansBold9pt7b.h>
#include <stdio.h>

static const char *const GRID[10] = {
    "TWENTYKFIVER", "QUARTERMTENB", "HALFXPASTZTO", "SGELEVENPAUE", "EMTHREEKBNLI",
    "VOTWELVERIDG", "EFOURYSIXNAH", "NPFIVEZUMECT", "ATWOGTENLONE", "JHBOCLOCKSYP"};
struct Word { uint8_t row, col, length; bool down; };
static const Word FIVE_MIN{0, 7, 4}, TEN_MIN{1, 8, 3}, QUARTER{1, 0, 7}, TWENTY{0, 0, 6}, HALF{2, 0, 4},
    PAST{2, 5, 4}, TO{2, 10, 2}, OCLOCK{9, 3, 6};
static const Word HOURS[12] = {
    {5, 2, 6}, {8, 9, 3}, {8, 1, 3}, {4, 2, 5}, {6, 1, 4}, {7, 2, 4},  // 12, 1 to 5
    {6, 6, 3}, {3, 0, 5, true}, {3, 11, 5, true}, {4, 9, 4, true}, {8, 5, 3}, {3, 2, 6}};
static const int CELL = 16, LEFT = 4, TOP = 5;

static void letter(Adafruit_GFX &g, int row, int col, uint16_t color) {
  char text[2] = {GRID[row][col], 0};
  g.setTextColor(color);
  centerText(g, text, LEFT + col * CELL + CELL / 2, TOP + row * CELL + 14);
}

static void find(Adafruit_GFX &g, const FaceData &d, const Word &w) {
  int length = w.length * CELL;
  g.fillRoundRect(LEFT + w.col * CELL, TOP + w.row * CELL, w.down ? CELL : length, w.down ? length : CELL, 4, ink(d));
  for (int i = 0; i < w.length; i++) letter(g, w.row + (w.down ? i : 0), w.col + (w.down ? 0 : i), paper(d));
}

void drawWordSearch(Adafruit_GFX &g, const FaceData &d) {
  g.fillScreen(paper(d));
  g.setFont(&FreeSansBold9pt7b);
  for (int row = 0; row < 10; row++)
    for (int col = 0; col < 12; col++) letter(g, row, col, ink(d));

  int five = d.minute / 5;  // 0 to 11
  bool to = five > 6;
  int step = to ? 12 - five : five;
  if (step == 1 || step == 5) find(g, d, FIVE_MIN);
  if (step == 2) find(g, d, TEN_MIN);
  if (step == 3) find(g, d, QUARTER);
  if (step == 4 || step == 5) find(g, d, TWENTY);
  if (step == 6) find(g, d, HALF);
  find(g, d, step ? (to ? TO : PAST) : OCLOCK);
  find(g, d, HOURS[(d.hour + to) % 12]);

  // The words are good to five minutes. One dot for each minute after that.
  g.drawFastHLine(8, 171, 184, ink(d));
  char text[24];
  g.setTextColor(ink(d));
  snprintf(text, sizeof(text), "%.3s %d %s", DAYS[d.weekday], d.day, MONTHS[d.month - 1]);
  g.setCursor(8, 191);
  g.print(text);
  for (int i = 0; i < 4; i++) {
    if (i < d.minute % 5) g.fillCircle(142 + i * 15, 185, 5, ink(d));
    else g.drawCircle(142 + i * 15, 185, 5, ink(d));
  }
}
