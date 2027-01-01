#include <cstdio>
#include <cstdlib>
#include "../GlassMotion/Motion.h"
glass::Engine e;
int main(int argc, char **argv) {
  e.init();
  int fps = argc > 1 ? atoi(argv[1]) : 30;
  for (int f = 0; f * 1000 < glass::duration * fps; f++) {
    e.prepare(f * 1000 / fps);
    for (int y = 0; y < 466; y++) {
      uint16_t line[466] = {};
      e.row(line, y);
      fwrite(line, sizeof(line), 1, stdout);
    }
  }
}
