// Map a row of the original WebGL surface. The two cores share read-only
// pose data while composing odd/even rows directly into DMA memory.
struct Cache {
  uint8_t maps[308 * 308 * 2];
  Color palette[2][256];
  unsigned expanded[2][256];
  int active = -1;
};
Cache *cache = nullptr;
struct Skin {
  float ox, oy, c, s, sx, sy;
  int id, du, dv;
  bloub::Surface m, m2;
  unsigned t;
  const unsigned *expanded[2];
  void cacheMaps(Cache &mem, int index) {
    if (mem.active != index) {
      for (int i = 0; i < (id == 2 ? 2 : 1); i++) {
        const auto &src = i ? m2 : m;
        int n = src.size * src.size;
        memcpy(mem.maps + i * n, src.map, n);
        for (int k = 0; k < 256; k++) {
          mem.palette[i][k] = src.pal[k];
          mem.expanded[i][k] = packed(src.pal[k]);
        }
      }
      mem.active = index;
    }
    m.map = mem.maps;
    m.pal = mem.palette[0];
    if (id == 2) {
      m2.map = mem.maps + 308 * 308;
      m2.pal = mem.palette[1];
    }
    expanded[0] = mem.expanded[0];
    expanded[1] = mem.expanded[1];
  }
  static inline unsigned packed(unsigned v) { return (v | (v << 16)) & 0x07e0f81fu; }
  static inline Color narrow(unsigned v) {
    v = (v >> 5) & 0x07e0f81fu;
    return Color(v | (v >> 16));
  }
  // Interpolate on the triangle containing (h,v). Shared vertices retain
  // their original RGB565 values. The weights always sum to 32.
  static inline Color lookup(const bloub::Surface &m, const unsigned *lut, int j, int n, unsigned h,
                             unsigned v) {
    const auto *p = m.map + j;
    unsigned a = p[1], b = p[n], d;
    if (h + v > 32) {
      d = p[n + 1];
      unsigned z = h;
      h = 32 - v;
      v = 32 - z;
    } else
      d = p[0];
    if (d == a && a == b)
      return m.pal[d];
    return narrow(lut[d] * (32 - h - v) + lut[a] * h + lut[b] * v + 0x02008010u);
  }
  template <bool wire> void row(int y, Color *dst, const Color *face) const {
    int n = m.size;
    float dy = y + .5f - C - oy, dx = .5f - C - ox;
    int U = int(((c * dx + s * dy) / sx + (n - 1) * .5f) * 65536);
    int V = int(((c * dy - s * dx) / sy + (n - 1) * .5f) * 65536);
    // Separate texture sampling and the small facial overlay to reduce register spills.
    if (y < 24 || y >= W - 24) {
      memset(dst, 0, W * 2);
      return;
    }
    int left = 22, right = W - 22;
    memset(dst, 0, left * 2);
    memset(dst + right, 0, (W - right) * 2);
    U += du * left;
    V += dv * left;
    for (int x = left; x < right; x++, U += du, V += dv) {
      unsigned xx = unsigned(U) >> 16, yy = unsigned(V) >> 16;
      if (xx >= unsigned(n - 1) || yy >= unsigned(n - 1)) {
        dst[x] = 0;
        continue;
      }
      int j = yy * n + xx;
      unsigned h = (U >> 11) & 31, v = (V >> 11) & 31;
      Color color;
      if (id == 2) {
        int k = j + ((U >> 15) & 1) + ((V >> 15) & 1) * n;
        Color a = m.pal[m.map[k]], b = m2.pal[m2.map[k]];
        // Filter the silhouette and high-contrast details at full resolution.
        if ((a & 0xf800u) >= 0xe000u || (a & 0xf800u) < 0x5000u) {
          a = lookup(m, expanded[0], j, n, h, v);
          b = lookup(m2, expanded[1], j, n, h, v);
        }
        color = blend(a, b, t);
      } else
        color = lookup(m, expanded[0], j, n, h, v);
      dst[x] = color;
    }
    if (y >= 70 && y < 326) {
      for (int x = 55; x < 363; x++) {
        Color color = dst[x];
        Color fg = face[x];
        if (id == 2) {
          if (fg)
            color = blend(color, rgb(26, 19, 50), ((fg >> 11) * 33 + 15) >> 5);
        } else if (id == 1) {
          int gain = (fg >> 11) - 16;
          if (gain)
            color =
                blend(color, gain < 0 ? 0 : 0xffff, gain < 0 ? -2 * gain : (gain * 32 + 7) / 15);
        } else if (fg) {
          unsigned w = (fg >> 5) & 63;
          color = mix(color, fg, clip(w / 14.f));
        }
        dst[x] = color;
      }
    }
    if (wire)
      for (int x = left; x < right; x++)
        dst[x] = __builtin_bswap16(dst[x]);
  }
};
Skin skin;
void prepareSurface(Color *target, int page, uint32_t ms) {
  fb = target;
  memset(fb + W * 70, page == 89 ? 0x80 : 0, W * 256 * sizeof(Color));
  avatar(page - 88, ms % period[indexOf(page)]);
  skin.cacheMaps(*cache, page == 90 ? int((ms % 5600) / 1400) + 1 : page);
}
