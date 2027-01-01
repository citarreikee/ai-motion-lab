// Included inside Canvas. Scene numbers follow device/README.md.
void presence(int id, float t, float u) {
  constexpr float start[] = {0, 1.1f, 2.4f, 4.6f, 6.25f, 7.9f, 9.05f};
  constexpr float targets[][7] = {{},
                                  {.16f, -.08f, .28f, .35f, 0, .05f, .02f},
                                  {.84f, -.48f, .32f, -.1f, .02f, .24f, .16f},
                                  {.47f, .31f, -.12f, .18f, .6f, .12f, .08f},
                                  {.08f, .12f, .06f, .48f, .12f, .45f, .12f},
                                  {0, 0, .12f, .08f, 0, .12f, .23f},
                                  {}};
  int s = 0;
  while (s < 6 && 10.4f * u >= start[s + 1])
    s++;
  auto pose = [&](int i, float d = .62f) {
    return lerp1(targets[s ? s - 1 : 0][i], targets[s][i], smooth((10.4f * u - start[s]) / d));
  };
  float den = pose(0, .34f), yaw = pose(1), pitch = pose(2), open = pose(3), scan = pose(4),
        energy = pose(5), lift = pose(6);
  if (id == 1 || id == 13) {
    bool live = id == 13;
    int n = live ? 300 : 270;
    float weight = live ? den * .86f : gate(u, .12f, .32f, .59f, .82f),
          rad = live ? 44 * (1 + .025f * sn(t * 2.8f) + .015f * cs(t * 4.7f))
                     : 46 * (1 + .036f * sn(TAU * u * 2));
    for (int i = 0; i < n; i++) {
      float v = 1 - 2 * (i + .5f) / n, r = rad * sqrtf(1 - v * v),
            theta = i * 2.39996323f + t * (live ? .42f : .55f);
      float ang = live ? theta : i * 2.39996323f + t * .88f,
            rr = live ? 46 + 6 * sn(i * 1.87f + t * .8f) : 49 + 9 * sn(i * 1.87f + t * .9f);
      float x = lerp1(r * cs(theta), rr * cs(ang), weight),
            z = lerp1(r * sn(theta), rr * sn(ang), weight);
      float y = lerp1(rad * v, (live ? 9 : 12) * v + (live ? 3 : 4) * sn(theta * 2 + t), weight);
      if (live) {
        float a = 1 + .025f * energy * sn(t * 10 + i * .047f);
        Pt q = project(rot(x * a, y * (1 + .10f * open), z * a, -.20f + .47f * pitch,
                           .25f + t * .22f, -.20f + .62f * yaw));
        float d = clip((57 - q.z) / 114), pulse = powf(wave(theta + t * 3.8f), 7) * scan;
        dot(q.x, q.y - lift * 13, .68f + d * 1.03f + pulse * .24f, ink,
            .18f + .69f * d + .13f * pulse);
      } else {
        Pt q = project(rot(x, y, z, -.41f + .17f * cs(t * .47f), .35f + t * .32f,
                           -.32f + .15f * sn(t * .62f)));
        float d = clip((60 - q.z) / 120), pulse = cube(wave(theta * 2.1f - t * 3.15f));
        dot(q, .82f + d + .25f * pulse, ink, .13f + .68f * d + .19f * pulse);
      }
    }
  }
}
// The original 170 seeds and travelling wave, in neutral white.
void phyllotaxis(float t) {
  for (int i = 0; i < 170; i++) {
    float a = i * 2.399963f + t * .4f;
    float r = 3.9f * sqrtf(i) * (1 + .06f * sn(t * 1.7f + i * .07f));
    float v = .5f + .5f * cs(r * .25f - t * 3);
    dot(P(r, a), .8f + 2.2f * v, 0xffff, .24f + .75f * v);
  }
}
