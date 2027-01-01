// Four upstream Bloub presets. Motion and eye outlines sampled at 25 Hz,
// then interpolated in body space. Material maps come from the WebGL shaders.
void avatar(int id, uint32_t ms) {
  constexpr int offset[] = {0, 190, 380, 520}, count[] = {190, 190, 140, 80};
  int i = ms / 40;
  const int16_t *a = bloub::tracks + (offset[id] + i) * 101;
  const int16_t *b = bloub::tracks + (offset[id] + (i + 1) % count[id]) * 101;
  float f = (ms % 40) * .025f;
  auto value = [&](int n) { return lerp1(a[n], b[n], f) * (1.f / 12000); };
  constexpr float radius = 418.f / 3.05f;
  float ox = value(0) * radius, oy = value(1) * radius, c = cs(value(2)), s = sn(value(2)),
        sx = value(3), sy = value(4);
  auto pose = [&](float x, float y) -> Pt {
    x *= radius * sx;
    y *= radius * sy;
    return {(ox + x * c - y * s) / scale, (oy + x * s + y * c) / scale};
  };
  if (id == 0) {
    for (int k = 0; k < 128; k++) {
      float r = bloub::cloud[k] / 12000.f, v = TAU * k / 128;
      p[k] = pose(r * cs(v), r * sn(v));
    }
    fill(128, rgb(31, 135, 252));
  } else {
    int key = ms / 1400;
    auto m = bloub::surfaces[id == 1 ? 0 : id == 2 ? 1 + key : 5];
    auto m2 = bloub::surfaces[1 + (key + 1) % 4];
    unsigned t = opacity((ms % 1400) / 1400.f);
    skin = {ox, oy, c, s, sx, sy, id, int(65536 * c / sx), int(-65536 * s / sy), m, m2, t};
  }
  for (int eye = 0; eye < 2; eye++) {
    float ex = 0, ey = 0;
    for (int j = 0; j < 24; j++) {
      int q = 5 + eye * 48 + j * 2;
      float x = value(q), y = value(q + 1);
      ex += x;
      ey += y;
      float r = id == 2 ? .923f : 1;
      p[j] = id == 3 ? Pt{x, y} : pose(x * r, y * r);
    }
    ex /= 24;
    ey /= 24;
    if (id == 3) {
      constexpr float pitch = .03966f;
      int X = int(ex / pitch), Y = int(ey / pitch);
      Pt v = pose(ex * .972f, ey * .972f);
      halo(v.x, v.y, 12, aqua, .29f);
      for (int yy = Y - 6; yy <= Y + 6; yy++)
        for (int xx = X - 7; xx <= X + 7; xx++) {
          float x = xx * pitch, y = yy * pitch;
          bool in = false;
          for (int l = 0, k = 23; l < 24; k = l++) {
            Pt u = p[l], w = p[k];
            if ((u.y > y) != (w.y > y) && x < u.x + (w.x - u.x) * (y - u.y) / (w.y - u.y))
              in = !in;
          }
          if (in)
            dot(pose(x * .972f, y * .972f), .68f, rgb(108, 255, 233));
        }
    } else {
      if (id == 1) {
        Pt v = pose(ex, ey);
        halo(v.x + 1.4f, v.y + 1.5f, eye ? 10 : 16, 0, .5f);
        for (int j = 0; j < 24; j++) {
          p[j].x += .9f;
          p[j].y += .8f;
        }
        fill(24, 0, .24f);
        for (int j = 0; j < 24; j++) {
          p[j].x -= .9f;
          p[j].y -= .8f;
        }
      }
      fill(24, 0xffff);
    }
  }
}
