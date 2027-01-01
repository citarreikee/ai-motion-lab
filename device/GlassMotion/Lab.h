#pragma once
// ESP32 RGB565 port of ai-motion-lab, index.html @6e5a44a. All units are Canvas units.
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "Catalog.h"
#include "BloubData.h"
#if defined(__XTENSA__)
#pragma GCC push_options
#pragma GCC optimize("O3", "fast-math")
#endif
namespace lab {
constexpr int W = 418, C = W / 2;
constexpr float scale = 2.72f, pi = 3.14159265f, TAU = 2 * pi;
using Color = uint16_t;
constexpr Color rgb(int r, int g, int b) { return ((r & 248) << 8) | ((g & 252) << 3) | (b >> 3); }
constexpr Color ink = rgb(245, 246, 248), aqua = rgb(78, 228, 207);
inline float clip(float x, float lo = 0, float hi = 1) { return x < lo ? lo : (x > hi ? hi : x); }
inline float lerp1(float a, float b, float p) { return a + (b - a) * p; }
inline float smooth(float x) {
  x = clip(x);
  return x * x * (3 - 2 * x);
}
inline float fract(float x) { return x - floorf(x); }
inline float phase(float t, float d) { return fract(t / d); }
inline float gate(float u, float a, float b, float c, float d) {
  return smooth((u - a) / (b - a)) * smooth((d - u) / (d - c));
}
inline float rnd(int i) { return seeds[i] * (1.f / 65536); }
inline float square1(float x) { return x * x; }
inline float cube(float x) { return x * x * x; }
inline float bell(float x) { return expf(-x * x); }
inline float len(float x, float y) { return sqrtf(x * x + y * y); }
inline int clampi(int x) { return x < 0 ? 0 : (x >= W ? W - 1 : x); }
inline Color blend(Color a, Color b, unsigned f) {
  unsigned x = (a | (unsigned(a) << 16)) & 0x07e0f81fU, y = (b | (unsigned(b) << 16)) & 0x07e0f81fU;
  x = (x + (((y - x) * f + 0x02008010U) >> 5)) & 0x07e0f81fU;
  return Color(x | (x >> 16));
}
inline int opacity(float x) { return int(clip(x) * 32 + .5f); }
inline Color mix(Color a, Color b, float f) { return blend(a, b, opacity(f)); }
struct Pt {
  float x, y, z = 0;
};
inline Pt between(Pt a, Pt b, float f) { return {lerp1(a.x, b.x, f), lerp1(a.y, b.y, f)}; }
struct Canvas {
  Color *fb;
  float sine[1025];
  Pt p[192];

  void init() {
    for (int i = 0; i <= 1024; i++)
      sine[i] = sinf(i * (TAU / 1024));
  }
  float sn(float a) const {
    float v = a * (1024 / TAU);
    int k = int(v);
    k -= v < k;
    return lerp1(sine[k & 1023], sine[(k & 1023) + 1], v - k);
  }
  float cs(float a) const { return sn(a + pi / 2); }
  float wave(float a) const { return .5f + .5f * sn(a); }
  Pt P(float r, float a, float x = 0, float y = 0) const { return {x + r * cs(a), y + r * sn(a)}; }
  Pt rot(float x, float y, float z, float ax, float ay, float az) const {
    float yy = y * cs(ax) - z * sn(ax), zz = y * sn(ax) + z * cs(ax), xx = x * cs(ay) + zz * sn(ay);
    return {xx * cs(az) - yy * sn(az), xx * sn(az) + yy * cs(az), -x * sn(ay) + zz * cs(ay)};
  }
  Pt project(Pt a, float k = 290) const {
    float f = k / (k + a.z);
    return {a.x * f, a.y * f, a.z};
  }
  void span(int y, int x0, int x1, Color col, unsigned a) {
    if (y < 0 || y >= W || a == 0)
      return;
    x0 = x0 < 0 ? 0 : x0;
    x1 = x1 >= W ? W - 1 : x1;
    Color *dst = fb + y * W;
    if (a == 32)
      for (int x = x0; x <= x1; x++)
        dst[x] = col;
    else
      for (int x = x0; x <= x1; x++)
        dst[x] = blend(dst[x], col, a);
  }
  void aaSpan(int y, float l, float r, Color col, float a) {
    if (unsigned(y) >= W || r <= l)
      return;
    int i = int(floorf(l)), j = int(floorf(r));
    Color *dst = fb + y * W;
    if (unsigned(i) < W)
      dst[i] = mix(dst[i], col, a * (i == j ? r - l : i + 1 - l));
    if (i == j)
      return;
    if (unsigned(j) < W)
      dst[j] = mix(dst[j], col, a * (r - j));
    span(y, i + 1, j - 1, col, opacity(a));
  }
  void oval(float x, float y, float rx, float ry, Color col, float a = 1) {
    if (a <= 0 || rx <= 0 || ry <= 0)
      return;
    x = x * scale + C;
    y = y * scale + C;
    rx *= scale;
    ry *= scale;
    float inv = 1 / ry;
    for (int j = clampi(int(y - ry)); j <= clampi(int(y + ry)); j++) {
      float dy = fabsf(j + .5f - y), dx = rx * sqrtf(fmaxf(0, 1 - square1(fminf(.998f, dy * inv))));
      aaSpan(j, x - dx, x + dx, col, a * clip(ry + .5f - dy));
    }
  }
  void dot(float x, float y, float r, Color col = ink, float a = 1) { oval(x, y, r, r, col, a); }
  void dot(Pt v, float r, Color col = ink, float a = 1) { dot(v.x, v.y, r, col, a); }
  void halo(float x, float y, float r, Color col, float a) {
    x = x * scale + C;
    y = y * scale + C;
    r *= scale;
    float k = 1 / (r * r);
    for (int j = clampi(y - r); j <= clampi(y + r); j++) {
      float q = r * r - square1(j + .5f - y);
      if (q <= 0)
        continue;
      float dx = sqrtf(q);
      int lo = clampi(x - dx), hi = clampi(x + dx);
      Color *row = fb + j * W;
      for (int i = lo; i <= hi; i++) {
        float v = (q - square1(i + .5f - x)) * k;
        int f = int((v > 0 ? v * v : 0) * (a * 32) + .5f);
        row[i] = blend(row[i], col, f);
      }
    }
  }
  // Bucket edge crossings by scanline, including concave eye contours.
  uint8_t hits[W];
  float nodes[W][8];
  void fill(int n, Color col, float a = 1) {
    memset(hits, 0, sizeof(hits));
    int low = W, high = 0;
    for (int i = 0, k = n - 1; i < n; k = i++) {
      Pt u = p[k], v = p[i];
      if (u.y > v.y) {
        Pt tmp = u;
        u = v;
        v = tmp;
      }
      float y0 = u.y * scale + C, y1 = v.y * scale + C;
      int start = clampi(int(ceilf(y0 - .5f))), end = clampi(int(ceilf(y1 - .5f)));
      if (start >= end)
        continue;
      if (start < low)
        low = start;
      if (end > high)
        high = end;
      float dx = (v.x - u.x) * scale / (y1 - y0), x = C + u.x * scale + (start + .5f - y0) * dx;
      for (int y = start; y < end; y++, x += dx) {
        if (hits[y] >= 8)
          continue;
        int z = hits[y]++;
        while (z > 0 && nodes[y][z - 1] > x) {
          nodes[y][z] = nodes[y][z - 1];
          --z;
        }
        nodes[y][z] = x;
      }
    }
    for (int y = low; y < high; y++)
      for (int k = 1; k < hits[y]; k += 2)
        aaSpan(y, nodes[y][k - 1], nodes[y][k], col, a);
  }
  void study(int kind, float u) {
    float b = TAU * u, shell = gate(u, .08f, .34f, .64f, .94f), baseR = 44 + 1.5f * cs(2 * b);
    constexpr int n = 324;
    for (int i = 0; i < n; i++) {
      float v = (i + .5f) / n, y = 1 - 2 * v, r = sqrtf(1 - y * y), a0 = i * 2.39996323f,
            h = rnd(i + 301), q = rnd(i + 1379), w = rnd(i + 928);
#include "Particle.h"
      Pt pos = rot(x, yy, z, tiltX, tiltY, tiltZ);
      float k = 265 / (265 + pos.z), facing = powf(clip((57 - pos.z) / 114), .86f);
      float strength = clip(.16f + .63f * facing + .16f * light + .065f * wave(b * 2 + a0 * 1.33f));
      float rad = (.68f + .99f * facing) * k * size * (.85f + .25f * q);
      if (strength > .69f)
        dot(pos.x * k, pos.y * k, rad * 1.55f, ink, .045f * strength);
      dot(pos.x * k, pos.y * k, rad, ink, strength);
    }
  }
#include "Skin.h"
#include "Bloub.h"
#include "Scenes.h"
  void render(Color *target, int page, uint32_t ms) {
    fb = target;
    memset(fb, 0, W * W * sizeof(Color));
    int idx = indexOf(page);
    if (idx <= 0)
      return;
    int duration = period[idx];
    float t = ms * .001f, u = float(ms % duration) / duration;
    if (page >= 2 && page <= 12)
      study(page - 2, u);
    else if (page == 1 || page == 13)
      presence(page, t, u);
    else if (page == 41)
      phyllotaxis(t);
    else if (page == 88)
      avatar(0, ms % duration);
    else {
      prepareSurface(target, page, ms);
      for (int y = 0; y < W; y++) {
        Color tmp[W];
        skin.row<false>(y, tmp, fb + y * W);
        memcpy(fb + y * W, tmp, sizeof(tmp));
      }
    }
  }
};
} // namespace lab
#if defined(__XTENSA__)
#pragma GCC pop_options
#endif
