#pragma once
#include <stdint.h>
struct Swipe {
  int x = 0, y = 0;
  uint32_t last = 0;
  bool active = false, used = false;
  void reset() { active = used = false; }
  int point(int px, int py, uint32_t now) {
    if (!active || now - last > 140) {
      x = px;
      y = py;
      active = true;
      used = false;
    }
    last = now;
    int dx = px - x, dy = py - y;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (!used && ax >= 55 && ax * 10 > ay * 13) {
      used = true;
      return dx < 0 ? 1 : -1;
    }
    return 0;
  }
};
