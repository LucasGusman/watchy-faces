// Draws every face in several situations and writes them as .pbm images.
#include "../../src/faces/faces.h"
#include <stdio.h>
#include <string>
#include <vector>

struct Scene { const char *name; FaceData d; };

int main(int argc, char **argv) {
  std::string out = argv[1];
  std::vector<uint8_t> photo(PHOTO_SIZE);
  memcpy(photo.data(), "WF\x01\x02\x64\xA0\x01\x00", PHOTO_HEADER);
  for (int y = 0; y < 200; y++)
    for (int x = 0; x < 200; x++) {
      int r = (x - 100) * (x - 100) + (y - 80) * (y - 80);
      if ((r / 400) % 2) photo[PHOTO_HEADER + y * 25 + x / 8] |= 0x80 >> (x & 7);
    }
  const char *longName = "Falcon 9 Block 5 | Starlink Group 10-42 extra long";
  // year month day weekday hour minute utc battery steps launch name tz photo
  const Scene scenes[] = {
      {"midnight", {2027, 1, 1, 5, 0, 0, 1798779600, 100, 0, 0, "", -300, nullptr}},
      {"noon_june", {2027, 6, 21, 1, 12, 0, 1813593600, 55, 8421, 1813593600 + 187980, "Artemis III", -240, photo.data()}},
      {"long_date", {2027, 9, 22, 3, 20, 48, 1821660480, 4, 123456, 1821660480 + 60, longName, -240, photo.data()}},
      {"after_launch", {2026, 12, 28, 1, 23, 59, 1798520340, 0, 9, 1798520340 - 754, "Atlas V N22", -300, photo.data()}},
  };
  for (auto &s : scenes)
    for (int i = 0; i < FACE_COUNT; i++) {
      GFXcanvas1 canvas(200, 200);
      FACES[i].draw(canvas, s.d);
      std::string path = out + "/" + s.name + "_" + std::to_string(i) + ".pbm";
      FILE *f = fopen(path.c_str(), "wb");
      if (!f) return 1;
      fprintf(f, "P4\n200 200\n");
      for (int n = 0; n < 5000; n++) fputc(~canvas.getBuffer()[n] & 0xFF, f);  // PBM: 1 = black
      fclose(f);
    }
  return 0;
}
