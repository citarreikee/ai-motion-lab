#pragma once
#include <stdint.h>
#ifdef __wasm__
extern "C" float sinf(float), cosf(float), atan2f(float, float);
#define sqrtf __builtin_sqrtf
#define fminf __builtin_fminf
#define fmaxf __builtin_fmaxf
#else
#include <math.h>
#endif
#include "art.h"

namespace glass {
constexpr int N = 466, R = 233, strip = 14, duration = 23146;
inline float sat(float x) { return fminf(1.f, fmaxf(0.f, x)); }
inline float ease(float x) {
  x = sat(x);
  return x * x * (3.f - 2.f * x);
}
inline float window(float t, float a, float b, float f) {
  return ease((t - a) / f) * ease((b - t) / f);
}
inline float mix(float a, float b, float f) { return a + (b - a) * f; }
inline int roundi(float a) { return int(a + .5f); }
inline float peak(float x) {
  float v = 1.f / (1 + x * x);
  return v * v;
}
inline unsigned rgb(int r, int g, int b) { return ((r & 248) << 8) | ((g & 252) << 3) | (b >> 3); }
inline uint16_t wire(unsigned x) { return __builtin_bswap16(uint16_t(x)); }
// RGB565, saturated channel addition with carry bits at 16, 11 and 5.
__attribute__((always_inline)) inline uint16_t plus565(unsigned a, unsigned b) {
  // Isolate green so that a blue carry never propagates into red.
  if (!b)
    return a;
  if (!a)
    return b;
  unsigned rb = (a & 0xf81f) + (b & 0xf81f), g = (a & 0x07e0) + (b & 0x07e0);
  unsigned carry = rb & 0x10020;
  rb |= carry - (carry >> 5);
  if (g > 0x7e0)
    g = 0x7e0;
  return (rb & 0xf81f) | g;
}
struct Engine {
  // Two independent radial textures, sampled using an 8-bit angle per quadrant.
  uint16_t polar[30000], lens[32768], reflection[32768];
  struct Row {
    int start, stop, offset;
  } rows[R];
  struct Ray {
    uint16_t lens, reflection;
  } light[4][256];
  uint8_t reach[2][17], lastLens[256], lastGlint[256];
  int top[24], bottomY[24];
  float cs[1024];
  struct Band {
    int y0, y1, limit0, limit1;
    const uint16_t *p0, *p1;
  } columns[380];
  struct Layer {
    const art::Mask *m;
    int x, y, w, h, alpha, haze, ink, step;
  };
  Layer layers[14];
  uint16_t inks[5][256];
  int count = 0, waveWidth = 0, prev = -1, checkEnd = 0;
  bool stable = false;
  float depth = 1, sheen = 1, amplitude = 1;

  void init() {
    __builtin_memcpy(lens, art::lens, sizeof lens);
    __builtin_memcpy(reflection, art::glint, sizeof reflection);
    for (int p = 0; p < 256; p++) {
      lastLens[p] = lastGlint[p] = 0;
      for (int d = 0; d < 128; d++) {
        if (lens[p * 128 + d])
          lastLens[p] = d;
        if (reflection[p * 128 + d])
          lastGlint[p] = d;
      }
    }
    int idx = 0;
    for (int y = 0; y < R; y++) {
      Row &r = rows[y];
      r = {R, 0, idx};
      for (int x = 0; x < R; x++) {
        float d = R - sqrtf((x + .5f) * (x + .5f) + (y + .5f) * (y + .5f));
        if (d < 0 || d >= 94.5f)
          continue;
        if (r.start == R)
          r.start = x;
        r.stop = x + 1;
        int angle = int(atan2f(y + .5f, x + .5f) * (512.f / 3.14159265f));
        polar[idx++] = (angle << 8) + roundi(d * (4.f / 3));
      }
    }
    for (int i = 0; i < 1024; i++)
      cs[i] = cosf(i * .00613592315f);
    for (int i = 0; i < 256; i++) {
      float h = i / 255.f;
      inks[0][i] = rgb(i * .967f, i * .965f, i);
      inks[1][i] = rgb(i * (.02f + .47f * h * h * h), i, i * .81f);
      inks[2][i] = rgb(i, i * (.08f + .37f * h * h), i * .12f);
      inks[3][i] = rgb(i * .65f, i * .62f, i * .85f);
      inks[4][i] = rgb(i * .44f, i * .58f, i);
    }
  }
  float c(int a) const { return cs[a & 1023]; }
  void halo(float t, float active, float red, float green) {
    // Positions are periodic over the clip. A travelling bulge, a wide
    // opposing arc and two refracted streaks follow different phase paths.
    __builtin_memset(reach, 0, sizeof reach);
    float u = t * (1024.f / 23.146f);
    int tick = int(u * 7), slow = int(u * 3);
    int head = int(-u * 6 + 92 * c(tick) + 45 * c(int(u * 13)));
    int tail = int(u * 4 + 88 * c(slow + 161));
    int ray = int(-u * 10 + 102 * c(int(8 * u) + 70));
    int drift = int(u * 13 + 53 * c(tick - 50));
    int bottom = 225 + int(34 * c(int(u * 11)) + 16 * c(tick));
    float voice = peak((t - 3.78f) * 1.85f) + .91f * peak((t - 12.9f) * 2.7f) +
                  .8f * peak((t - 5.96f) * 3.6f) + .92f * peak((t - 19.74f) * 3.65f);
    float pulse = .46f + .30f * c(int(15 * u) + 153) + .24f * c(int(24 * u));
    for (int i = 0; i < 1024; i++) {
      float a = .5f + .5f * c(i - head + int(38 * c(i * 2 + tick)));
      float b = .5f + .5f * c(i - tail + int(52 * c(i * 2 + slow)));
      float swell = .5f + .5f * c(i * 3 - drift + int(30 * c(i * 2 + ray)));
      float lobe = a * a * a;
      float fill = .05f + .36f * lobe + .16f * b * b + .12f * swell;
      fill += active * (.025f + .26f * a + .085f * swell + .23f * pulse * b);
      fill += voice * (.40f * b * b + .17f * swell);
      if (fill > .8f)
        fill = .8f + .2f * (fill - .8f) / (fill - .6f);
      float arc = .5f + .5f * c(i - ray + int(52 * c(i * 2 + tick)));
      float streak = (.55f + .45f * c(i * 3 + drift)) * arc;
      float opposing = .5f + .5f * c(i - tail - 360 + int(41 * c(3 * i + ray)));
      float fire = .43f * c(i * 2 - tick) + .28f * c(3 * i + slow) + .11f * c(5 * i + ray);
      fire += .72f * streak - .74f * opposing * opposing;
      fire *= sheen * (.67f + .31f * active + .32f * voice + .29f * pulse);
      float flare = __builtin_fabsf(fire);
      if (flare > .76f) {
        float smooth = .76f + .24f * (flare - .76f) / (flare - .52f);
        fire = fire < 0 ? -smooth : smooth;
      }
      float lower = .5f + .5f * c(i - bottom);
      int h = roundi(127 * sat(fill * depth * (1 - .67f * red)));
      int f = roundi(159 * sat(.5f + .49f * fire));
      if (red > 0) {
        float warm = red * lower;
        float v = .5f + .5f * c(3 * i + drift + int(75 * c(i - tick)));
        float fade = ease(warm / .23f);
        h = warm > .2f
                ? 128 + roundi(79 * sat((warm - .20f) * 1.24f * (.52f + .44f * v + .31f * pulse)))
                : roundi(h * (1 - fade));
        f = warm > .32f
                ? 160 + roundi(55 * sat((warm - .32f) * 1.46f * (.61f + .44f * arc + .19f * swell)))
                : roundi(mix(f, 79, ease(warm / .32f)));
      }
      if (green > 0) {
        float wash = sat(2.45f * green - 1.35f * (.5f + .5f * c(i - tick)));
        if (wash == 0) {
          float q = ease(2.45f * green - 1.35f * (.5f + .5f * c(i - tick)) + .55f);
          h = roundi(h * (1 - q));
          f = roundi(mix(f, 79, q));
        } else {
          h = 208 + roundi(47 * wash * (.54f + .22f * a + .17f * swell));
          f = 216 + roundi(39 * wash * (.16f + .33f * b + .32f * arc));
        }
      }
      int q = i >> 8;
      int index = q & 1 ? 255 - (i & 255) : i & 255;
      int last = lastLens[h] > lastGlint[f] ? lastLens[h] : lastGlint[f];
      auto &limit = reach[q >> 1][index >> 4];
      if (limit < last)
        limit = last;
      light[q][index] = {uint16_t(h << 7), uint16_t(f << 7)};
    }
  }
  void wave(float s, float v) {
    waveWidth = roundi(184 * ease(v * 1.42f));
    if (waveWidth < 4) {
      waveWidth = 0;
      return;
    }
    float power =
        amplitude * v *
        (.40f + .28f * peak((s - .62f) * 4.5f) + .84f * peak((s - 1.13f) * 5) + .13f * sinf(9 * s));
    power = fminf(power, 1.17f);
    for (int j = 0; j < 24; j++) {
      top[j] = 256;
      bottomY[j] = -256;
    }
    const uint16_t *bank = reinterpret_cast<const uint16_t *>(art::silk);
    for (int i = 0; i < 2 * waveWidth; i++) {
      float x = (i + .5f) / waveWidth - 1, env = (1 - x * x) * (1 - x * x);
      float phi = x * 3.85f - s * 5.32f + .54f * sinf(s * 4 + 2 * x);
      float scale = power * env;
      float fold = .5f + .5f * cosf(2.4f * x + 5.2f * s);
      float ax = scale * 62 * sinf(phi);
      float bx = scale * 58 * sinf(phi + 1.87f + 1.2f * x + 1.3f * sinf(s * 4));
      float mid = .56f * (ax + bx) + 24 * scale * x;
      float back = scale * 48 * sinf(3 * x - 6.75f * s + 2.2f);
      float lift = 9 * sinf(4 * x + s * 3.4f) * (1 - x * x) * v;
      int w0 = roundi(fminf(63, scale * (6 + 40 * fold) + __builtin_fabsf(ax - bx) * .18f));
      int w1 = roundi(fminf(63, scale * (7 + 24 * (1 - fold))));
      columns[i] = {int(128.5f + lift + mid) - 128,
                    int(128.5f + lift + back) - 128,
                    int(fminf(99, w0 + 1 + 36 * env)),
                    int(fminf(99, w1 + 1 + 28 * env)),
                    bank + 201 * w0 + 100,
                    bank + 201 * (64 + w1) + 100};
      const Band &b = columns[i];
      int block = i >> 4;
      if (b.y0 - b.limit0 < top[block])
        top[block] = b.y0 - b.limit0;
      if (b.y1 - b.limit1 < top[block])
        top[block] = b.y1 - b.limit1;
      if (b.y0 + b.limit0 > bottomY[block])
        bottomY[block] = b.y0 + b.limit0;
      if (b.y1 + b.limit1 > bottomY[block])
        bottomY[block] = b.y1 + b.limit1;
    }
  }
  void place(const art::Mask &m, float x, float y, float opacity, int ink = 0, float haze = 0,
             int w = 0, int h = 0) {
    if (opacity < .004f)
      return;
    if (!w)
      w = m.w;
    if (!h)
      h = m.h;
    layers[count++] = {
        &m,  roundi(x),      roundi(y), w, h, roundi(256 * sat(opacity)), roundi(15 * sat(haze)),
        ink, (m.w << 16) / w};
  }
  void prepare(uint32_t ms) {
    float t = (ms % duration) * .001f;
    float red = window(t, 13.46f, 18.31f, .46f);
    float green = window(t, 7.28f, 9.14f, .43f) + window(t, 20.83f, 22.91f, .52f);
    float active = window(t, 1.25f, 6.84f, .94f) + window(t, 6.88f, 7.85f, .45f) +
                   window(t, 10.9f, 13.82f, .7f) + window(t, 18.8f, 21.56f, 1.04f);
    halo(t, active, red, green);
    count = waveWidth = 0;
    float v = window(t, .23f, 1.86f, .32f) + window(t, 9.12f, 11.39f, .4f);
    if (v > 0)
      wave(t > 9 ? t - 9.2f : t, v);
    static const float start[] = {1.68f, 2.16f, 2.53f,  2.98f,  3.33f,  3.76f,  4.06f, 4.32f,
                                  4.56f, 4.94f, 11.15f, 11.46f, 11.84f, 12.22f, 12.65f};
    int k = 14;
    while (k >= 0 && t < start[k])
      k--;
    float display = window(t, 1.68f, 7.68f, .26f) + window(t, 11.15f, 21.36f, .32f);
    int key = -1;
    if (k >= 0 && display > 0) {
      float elapsed = t - start[k], slide = ease(elapsed / .225f);
      bool fresh = k == 0 || k == 10;
      for (int n = 0; n < art::counts[k]; n++) {
        auto &w = art::captions[k][n];
        float x = w.x, y = w.y, opacity = display, blur = 1 - display;
        int width = w.image->w, height = w.image->h;
        if (!fresh && n < art::counts[k - 1]) {
          auto &last = art::captions[k - 1][n];
          x = mix(last.x, x, slide);
          y = mix(last.y, y, slide);
          width = roundi(mix(last.image->w, width, slide));
          height = roundi(mix(last.image->h, height, slide));
          if (last.line != w.line) {
            // Re-wrap without dragging the word through adjacent glyphs.
            bool leaving = slide < .5f;
            x = leaving ? last.x : w.x;
            y = leaving ? last.y : w.y;
            opacity *= leaving ? 1 - ease(slide / .26f) : ease((slide - .65f) / .35f);
            blur += 1 - opacity;
          }
        } else {
          float appear = ease((elapsed - (fresh ? .04f * n : .074f)) / .19f);
          y += 12 * (1 - appear);
          opacity *= appear;
          blur += 1 - appear;
        }
        opacity *= 1 - red * (w.line == 2 ? .38f : .8f);
        blur += red * (w.line == 2 ? .1f : .7f);
        place(*w.image, x, y, opacity, red > .4f ? 3 : 0, blur, width, height);
      }
      if (elapsed > .32f && display == 1 && red == 0 && t < 18)
        key = k;
    }
    if (red > 0) {
      float drag = window(t, 13.48f, 18.27f, .59f);
      float flick = peak((t - 14.62f) * 4) + peak((t - 16.55f) * 5);
      float x = 233 + drag * (84 + 12 * sinf(t * 5.4f) - 40 * flick);
      float y = 345 - drag * (62 + 7 * cosf(t * 6));
      place(art::undo, x - 42, y - 42, red, 2);
    }
    float arrow = window(t, 18.04f, 19.52f, .27f);
    if (arrow > 0)
      place(art::arrow, 195, 303 + 17 * (1 - arrow), arrow, 4);
    if (green > 0) {
      float a = window(t, 7.53f, 9.05f, .28f) + window(t, 21.14f, 22.88f, .29f);
      float age = t < 10 ? t - 7.55f : t - 21.15f;
      checkEnd = roundi(ease(age / .28f) * 190);
      float pop = 1 - .17f * (1 - a) + .055f * peak((age - .32f) * 12);
      int size = roundi(188 * pop);
      place(art::check, R - .5f * size, R - .5f * size + 9 * (1 - a), a, 1, 0, size, size);
    }
    stable = key >= 0 && key == prev;
    prev = key;
  }
  inline uint16_t glassPixel(Ray ray, unsigned d) const {
    return wire(plus565(lens[ray.lens + d], reflection[ray.reflection + d]));
  }
#if defined(__XTENSA__)
  __attribute__((optimize("O3")))
#endif
  void row(uint16_t *dest, int y) const {
    const Row &r = rows[y < R ? R - 1 - y : y - R];
    const Ray *L = light[y < R ? 2 : 1], *B = light[y < R ? 3 : 0];
    const uint16_t *p = polar + r.offset;
    int start = r.start;
#ifndef GLASS_REFERENCE
    // At radius >=138, 11 horizontal steps cover <14 angle samples.
    // Check the two sectors containing all twelve pixels. The last pixel
    // is always closest to the outer edge, hence the smallest depth.
    auto limit = reach[y < R];
    while (start + 12 <= r.stop) {
      unsigned last = p[11], section = last >> 12, depth = last & 255;
      if (limit[section] >= depth || limit[section + 1] >= depth)
        break;
      start += 12;
      p += 12;
    }
#endif
    for (int j = start; j < r.stop; j++) {
      unsigned a = *p++, d = a & 255;
      dest[R - 1 - j] = glassPixel(L[a >> 8], d);
      dest[R + j] = glassPixel(B[a >> 8], d);
    }
    int dy = y - R;
    if (waveWidth && dy >= -146 && dy <= 146) {
      for (int first = 0; first < 2 * waveWidth; first += 16) {
#ifndef GLASS_REFERENCE
        if (dy < top[first >> 4] || dy > bottomY[first >> 4])
          continue;
#endif
        int end = first + 16 < 2 * waveWidth ? first + 16 : 2 * waveWidth;
        for (int i = first; i < end; i++) {
          const auto &col = columns[i];
          int a = dy - col.y0, b = dy - col.y1;
          unsigned main = __builtin_abs(a) <= col.limit0 ? col.p0[a] : 0;
          unsigned back = __builtin_abs(b) <= col.limit1 ? col.p1[b] : 0;
          int x = R - waveWidth + i;
          if (main | back)
            dest[x] = wire(plus565(wire(dest[x]), plus565(main, back)));
        }
      }
    }
    for (int i = 0; i < count; i++) {
      const Layer &l = layers[i];
      int j = y - l.y;
      if (unsigned(j) >= unsigned(l.h))
        continue;
      const uint8_t *src = l.m->alpha + (j * l.m->h / l.h) * l.m->w;
      const uint16_t *ink = inks[l.ink];
      int u = l.step >> 1;
      for (int x = 0; x < l.w; x++, u += l.step) {
        unsigned a = src[u >> 16];
        if (!a)
          continue;
        if (l.ink == 0 || l.ink == 3) {
          int core = a >> 4, halo = a & 15;
          a = core * (15 - l.haze) + halo * (2 + l.haze);
        } else if (l.ink == 1 && x > checkEnd)
          continue;
        int px = x + l.x;
        unsigned col = ink[(a * l.alpha) >> 8];
        if (col)
          dest[px] = (l.ink == 2 && a > 85) ? wire(col) : wire(plus565(wire(dest[px]), col));
      }
    }
  }
};
} // namespace glass
