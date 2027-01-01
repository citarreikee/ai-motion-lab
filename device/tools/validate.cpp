#include "../GlassMotion/Motion.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace glass;
Engine e;
uint16_t screen[N][N];
int main() {
  e.init();
  assert(e.rows[R - 1].offset + e.rows[R - 1].stop <= 30000);
  for (unsigned a = 0; a < 65536; a++)
    for (unsigned b : {0u, 0xffffu, 0x7e0u, 0x820u, (a * 21913u) & 65535}) {
      unsigned r = std::min(31u, (a >> 11) + (b >> 11));
      unsigned g = std::min(63u, ((a >> 5) & 63) + ((b >> 5) & 63));
      unsigned blue = std::min(31u, (a & 31) + (b & 31));
      assert(plus565(a, b) == r * 2048 + g * 32 + blue);
    }
  int n = 0;
  for (int ms = 0; ms < duration + 1000; ms += 13) {
    e.prepare(ms);
    for (int i = 0; i < e.count; i++) {
      auto l = e.layers[i];
      assert(l.x >= 0 && l.y >= 0 && l.x + l.w <= N && l.y + l.h <= N);
      assert(((l.step / 2 + (l.w - 1) * l.step) >> 16) < l.m->w);
    }
    for (int y = 0; y < N; y += strip) {
      int h = std::min(strip, N - y);
      int dy = std::max(0, std::max(R - y - h, y - R));
      int cut = (R - e.rows[dy].stop) & ~1;
      int w = N - cut * 2;
      assert(w > 0 && w * h <= strip * N && !((cut | y | w | h) & 1));
      assert(cut + w <= N && y + h <= N);
      for (int j = 0; j < h; j++) {
        uint16_t row[N] = {};
        e.row(row, y + j);
        for (int x = 0; x < N; x++) {
          if (x >= cut && x < N - cut)
            screen[y + j][x] = row[x];
          assert(screen[y + j][x] == row[x]);
        }
      }
    }
    n++;
  }
  printf("%d frames, exact match between partial and full refresh. RGB565 checks passed.\n", n);
}
