// Adapted from citarreikee/ai-motion-lab index.html, particleStudy, 6e5a44a.
float theta = a0 + b + 0.17f * sn(b * 2 + y * 2.5f), sy = y, R = baseR;
float x = R * r * cs(theta), yy = R * sy, z = R * r * sn(theta), light = .0f, size = 1;
if (kind == 0) {
  // A paired helical pressure wave travels on the surface. Both radius and density change.
  float a = theta + 1.5f * y - b * 2;
  float w1 = cs(3.3f * y + a - b * 2), w2 = cs(6.4f * y - a + b);
  float ripple = .72f * w1 + .28f * w2, wcrest = powf(.5f + .5f * ripple, 6);
  float radius = 44 + 10 * ripple * (.66f + .34f * sn(b) * sn(b));
  float dy = .075f * sn(a - b) * sqrtf(1 - y * y);
  float nY = clip(y + dy, -1, 1), nR = sqrtf(1 - nY * nY);
  float a1 = theta + .26f * sn(5 * y - b * 2) + .11f * sn(a);
  x = radius * nR * cs(a1);
  yy = radius * nY;
  z = radius * nR * sn(a1);
  light = .64f * wcrest;
  size = .83f + .33f * wcrest;
} else if (kind == 1) {
  // Alternating seeds are assigned to each lobe, while each lobe retains a full spherical lattice.
  // Global rotation is restrained so the separation remains legible; no particles pop in/out.
  float s = i % 2 == 0 ? -1 : 1, count = n / 2, j = i / 2, y2 = 1 - 2 * (j + .5f) / count,
        rr = sqrtf(1 - y2 * y2);
  // Matching y and azimuth makes division coherent without crossing lots of particles.
  float a2 = a0 + b + s * .30f * sn(b);
  float rr2 = 28.2f + .9f * cs(b * 2 + s);
  float sep = 30.5f, tx = s * sep + rr2 * rr * cs(a2), ty = rr2 * y2 + s * 5 * sn(b),
        tz = rr2 * rr * sn(a2);
  x = lerp1(x, tx, shell);
  yy = lerp1(yy, ty, shell);
  z = lerp1(z, tz, shell);
  light = .22f * powf(.5f + .5f * cs(theta - s * b * 2), 5);
} else if (kind == 2) {
  // A true torus, not a flattened circle: the hole opens from an entire sphere.
  // The poloidal rotation makes surface dots flow around the tube.
  float a = a0 + b, tube = TAU * fract(i * .7548776662f) + b * 2;
  float major = 38 + 2 * cs(b * 2), minor = 14.0f;
  float rr = major + minor * cs(tube);
  float tx = rr * cs(a), ty = minor * sn(tube), tz = rr * sn(a);
  x = lerp1(x, tx, shell);
  yy = lerp1(yy, ty, shell);
  z = lerp1(z, tz, shell);
  light = .40f * shell * powf(.5f + .5f * cs(tube - a + b), 5);
  size = .94f + .13f * shell;
} else if (kind == 3) {
  // Two intertwined particle strands. Preserve the vertical order, and give each strand volume.
  float s = i % 2 == 0 ? -1 : 1, omega = (v - .5f) * TAU * 1.58f + b + pi * (s == 1 ? 1 : 0);
  float spread = (w - .5f) * 9, thick = 4.8f * (q - .5f);
  float endcap = .68f + .32f * sn(pi * v), rr = (27 + spread) * endcap;
  float tx = rr * cs(omega) + thick * cs(omega + pi / 2), ty = y * 53.0f + (h - .5f) * 6,
        tz = rr * sn(omega) + thick * sn(omega + pi / 2);
  x = lerp1(x, tx, shell);
  yy = lerp1(yy, ty, shell);
  z = lerp1(z, tz, shell);
  light = .31f * shell * powf(.5f + .5f * cs(omega - b * 2), 5);
  size = .85f + .15f * shell;
} else if (kind == 4) {
  // A radial implosion fronts from the poles to the equator. Dense core remains a 3D cloud.
  float delay = .14f * (.5f + .5f * cs(a0 + 2 * y));
  float contraction = gate(u, .06f + delay, .31f + delay, .59f + delay, .85f + delay * .75f);
  float swirl = theta + contraction * (1.8f + 1.0f * (1 - y * y));
  float coreR = 8 + h * 14;
  float rad = lerp1(46 + (q - .5f) * 3, coreR, contraction);
  x = rad * r * cs(swirl);
  yy = rad * y;
  z = rad * r * sn(swirl);
  // Peripheral points fall inward like a curved gravitational stream; none disappear.
  light = .28f * contraction + .24f * powf(.5f + .5f * cs(swirl - b * 2), 6);
  size = .88f - .25f * contraction;
} else if (kind == 5) {
  // Six independently moving latitude bands. Quantised latitudes are linked to their origins;
  // slight lifting of each band creates a staggered depth hierarchy instead of a static globe.
  float bands = 6, band = fminf(bands - 1, floorf(v * bands)), by = 1 - 2 * (band + .5f) / bands;
  float local = (v * bands - band - .5f), ak = theta + (band - (bands - 1) / 2) * .42f * sn(b);
  float ringY = 43 * by + 2.3f * sn(b * 2 + band * .8f) + local * 3.8f;
  float rad = 44 * sqrtf(1 - by * by) + 2.7f * sn(b + band * 1.4f);
  float tx = rad * cs(ak), ty = ringY + 2.4f * sn(ak * 2 + b + band), tz = rad * sn(ak);
  float layer =
      gate(u, .045f + band * .012f, .29f + band * .025f, .62f + band * .014f, .88f + band * .014f);
  x = lerp1(x, tx, layer);
  yy = lerp1(yy, ty, layer);
  z = lerp1(z, tz, layer);
  light = .53f * layer * powf(.5f + .5f * cs(b * 2 - ak + band * .48f), 5);
  size = .90f + .13f * layer;
} else if (kind == 6) {
  // Superellipsoid with p gradually moving from sphere to rounded cube. Surface sites are
  // distributed across the faces via a single smooth, invertible radial mapping.
  float face = gate(u, .10f, .36f, .67f, .95f), power = 2 + 8 * face;
  // Keep pattern attached to crystal rather than sliding over its faces.
  float az = a0 + .25f * sn(b), nx = r * cs(az), ny = y, nz = r * sn(az);
  float mag =
      powf(powf(fabsf(nx), power) + powf(fabsf(ny), power) + powf(fabsf(nz), power), 1 / power);
  float radius = lerp1(44, 34.3f, face) / mag;
  x = radius * nx;
  yy = radius * ny;
  z = radius * nz;

  light = .24f * face + .35f * face * powf(.5f + .5f * cs(b * 2 + ny * 5 + nx * 3), 5);
  size = .98f + .08f * face;
} else if (kind == 7) {
  // Arms of a thick logarithmic-like spiral. The inside travels faster, but phase is closed.
  // Ordered radius and arm assignment keep the same point track on every loop.
  float arm = i % 3, rr = 3.5f + 53 * powf(q, .75f);
  float a = arm * TAU / 3 + 2.65f * logf(1 + rr / 10) + b + (w - .5f) * .60f +
            (1 - rr / 58) * .45f * sn(b * 2);
  float thickness = 3 + 7 * bell((rr - 18) / 23);
  float tx = rr * cs(a), ty = (h - .5f) * thickness * 2 + 3 * sn(3 * a + b) * (rr / 58),
        tz = rr * sn(a);
  float m = gate(u, .06f, .30f, .68f, .96f);
  x = lerp1(x, tx, m);
  yy = lerp1(yy, ty, m);
  z = lerp1(z, tz, m);
  light = .35f * m * (1 - rr / 60) + .32f * m * powf(.5f + .5f * cs(4 * a - b * 2), 5);
  size = .80f + .25f * (1 - rr / 58);
} else if (kind == 8) {
  // Two complete spherical layers. Their radii trade energy without creating or deleting
  // particles; bright leading waves travel along both shells.
  float group = i % 2, count = n / 2, j = floorf(i / 2), v2 = (j + .5f) / count, y2 = 1 - 2 * v2,
        rr = sqrtf(1 - y2 * y2);
  float pulse = .5f + .5f * cs(b + group * pi);
  float inner = 22 + 8 * pulse, outer = 43 + 5 * pulse;
  float target = group == 0 ? inner : outer;
  float m = .72f + .28f * sn(b) * sn(b), az = a0 + (group == 0 ? -b : b);
  float wave = cs(y2 * 5.5f - b * 2 + group * .8f), crest = powf(.5f + .5f * wave, 7);
  float rad = lerp1(baseR, target, m) + 2.8f * wave;
  x = rad * rr * cs(az);
  yy = rad * y2;
  z = rad * rr * sn(az);
  light = .63f * crest;
  size = group == 0 ? .78f : .96f;
} else if (kind == 9) {
  // Azimuthal equal-area unfolding: one pole becomes the centre, the other the rim.
  // A cupped membrane stays connected as the viewer sees both sides.
  float m = gate(u, .06f, .31f, .66f, .96f);
  float rad = 54 * sqrtf(v), az = a0 + .36f * sn(b);
  float bowl = 19 * (1 - v) - 4 + 4.4f * sn(3 * az + b * 2) * v;
  float tx = rad * cs(az), ty = bowl, tz = rad * sn(az);
  x = lerp1(x, tx, m);
  yy = lerp1(yy, ty, m);
  z = lerp1(z, tz, m);
  light = .5f * m * powf(.5f + .5f * cs(az - b * 2 + v * 3), 6);
  size = .92f + .1f * m;
} else if (kind == 10) {
  // Closed (2,3) torus knot with a thin cross-section, sampled uniformly along the curve.
  // All points have their own offset; the crossing is real depth, not drawing over itself.
  float m = gate(u, .09f, .33f, .68f, .95f), a = v * TAU + b * .0f + .12f * sn(b);
  float rr = 30 + 11 * cs(3 * a), tx = rr * cs(2 * a), ty = 11 * sn(3 * a), tz = rr * sn(2 * a);
  float aa = q * TAU, spread = 1.9f + 2.4f * w;
  tx += spread * cs(aa) * cs(2 * a);
  tz += spread * cs(aa) * sn(2 * a);
  ty += spread * sn(aa);
  x = lerp1(x, tx, m);
  yy = lerp1(yy, ty, m);
  z = lerp1(z, tz, m);
  light = .4f * m * powf(.5f + .5f * cs(a * 3 - b * 2), 6);
  size = .87f + .15f * m;
}
float tiltX = kind == 2 ? lerp1(-.22f, -.88f, shell) : kind == 3 ? -.16f : .24f + .16f * cs(b);
float tiltY = kind == 1   ? .32f + .22f * sn(b)
              : kind == 3 ? .30f + .16f * sn(b)
                          : .12f + .19f * sn(b);
float tiltZ = kind == 2   ? -.30f + .18f * sn(b)
              : kind == 3 ? -.32f - .14f * sn(b)
              : kind == 1 ? -.10f + .13f * sn(b)
                          : -.22f + .11f * sn(b);
if (kind == 5) {
  tiltX = .24f + .20f * sn(b);
  tiltY = .22f;
  tiltZ = -.20f + .10f * cs(b);
}
if (kind == 6) {
  tiltX = .40f + .18f * sn(b);
  tiltY = b;
  tiltZ = -.16f + .13f * cs(b);
}
if (kind == 7) {
  tiltX = lerp1(-.18f, -.92f, shell);
  tiltY = .18f * sn(b);
  tiltZ = -.26f + .09f * cs(b);
}
if (kind == 8) {
  tiltX = -.27f + .11f * cs(b);
  tiltY = .29f;
  tiltZ = .15f * sn(b);
}
if (kind == 9) {
  tiltX = lerp1(-.18f, -1.11f, shell) + .16f * sn(b);
  tiltY = .26f;
  tiltZ = -.22f + .22f * sn(b);
}
if (kind == 10) {
  tiltX = lerp1(.18f, -1.25f, shell) + .17f * sn(b);
  tiltY = b;
  tiltZ = -.28f;
}
