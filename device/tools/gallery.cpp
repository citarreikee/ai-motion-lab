#include "../GlassMotion/Lab.h"
#include <cstdio>
#include <cassert>
#include <cstdlib>
#include "../GlassMotion/Swipe.h"
static lab::Canvas canvas;
static lab::Color fb[lab::W * lab::W];
int main(int argc, char **argv) {
  Swipe g;
  assert(!g.point(380, 150, 0) && !g.point(348, 150, 10));
  assert(g.point(290, 160, 30) == 1 && !g.point(70, 160, 90));
  g.reset();
  assert(!g.point(70, 165, 100) && g.point(150, 141, 125) == -1);
  assert(!g.point(10, 125, 500) && !g.point(87, 300, 560));
  static lab::Canvas::Cache cache;
  canvas.cache = &cache;
  canvas.init();
  if (argc == 2) {
    int id = atoi(argv[1]), idx = lab::indexOf(id);
    if (idx <= 0)
      return 1;
    for (int ms = 0; ms < lab::period[idx]; ms += 20) {
      canvas.render(fb, id, ms);
      fwrite(fb, 1, sizeof(fb), stdout);
    }
    return 0;
  }
  assert(lab::pages == 19 && lab::step(13, 1) == 41 && lab::step(88, -1) == 41 &&
         lab::step(91, 1) == 0);
  for (int id = 14; id < 88; id++)
    assert((lab::indexOf(id) >= 0) == (id == 41));
  for (int idx = 1; idx < lab::pages; idx++) {
    int id = lab::ids[idx];
    unsigned first = 0;
    bool changed = false;
    for (int k = 0; k < 24; k++) {
      canvas.render(fb, id, k * lab::period[idx] / 24);
      if (id >= 89) {
        static lab::Color layer[lab::W * lab::W];
        lab::Color row[lab::W];
        canvas.prepareSurface(layer, id, k * lab::period[idx] / 24);
        for (int y = 0; y < lab::W; y++) {
          canvas.skin.row<true>(y, row, layer + y * lab::W);
          for (int x = 0; x < lab::W; x++)
            assert(__builtin_bswap16(row[x]) == fb[y * lab::W + x]);
        }
      }
      if (id == 41) {
        for (unsigned v : fb) {
          int red = v >> 11, green = (v >> 5) & 63, blue = v & 31;
          assert(red == blue && abs(green - 2 * red) <= 2);
        }
      }
      unsigned hash = 0;
      for (auto v : fb)
        hash = hash * 31u + v;
      if (!k)
        first = hash;
      if (hash != first)
        changed = true;
      if (k == 11)
        fwrite(fb, 1, sizeof(fb), stdout);
    }
    assert(changed);
    canvas.render(fb, id, 100);
    canvas.render(fb, id, 3600999);
  }
  fprintf(stderr, "All 18 gallery scenes animate\n");
}
