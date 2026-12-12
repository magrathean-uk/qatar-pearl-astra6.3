// Bodywork detail kit (included by Vehicles.cpp inside pearl::vehicles, anonymous namespace). Portable C++20.
// Faces, flat and raised strokes, a small stroke font, the Toyota three-ellipse mark, Qatar plates, wheel-arch lips,
// running boards and the full-size SUV (style 4) tailgate and front. See docs/Bodywork.md.

struct Face {   // a planar patch on the body: u to the viewer's right, v up, n towards the viewer
  Vec3 c, R, U, n;
  Vec3 at(float u, float v, float off = 0) const { return c + R * u + U * v + n * off; }
};
Face rearFace(Vec3 c) { return {c, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; }
Face frontFace(Vec3 c) { return {c, {-1, 0, 0}, {0, 1, 0}, {0, 0, -1}}; }

void flat(Geo& g, const Face& f, float u0, float u1, float v0, float v1, float off, Color col, Material mat) {
  g.quadUV(f.at(u0, v0, off), f.at(u1, v0, off), f.at(u1, v1, off), f.at(u0, v1, off), col, mat, 0, 1, 1, 0);
}
// Flat printed stroke (plates): a quad 'off' in front of the face, square ends overlapping by th/2 so joints close.
void flatStroke(Geo& g, const Face& f, float u0, float v0, float u1, float v1, float th, float off, Color col, Material mat) {
  Vec3 a = f.at(u0, v0, off), b = f.at(u1, v1, off), d = b - a; float L = length(d); if (L < 1e-6f) return; d = d / L;
  Vec3 y = cross(f.n, d) * (th * 0.5f), e = d * (th * 0.5f);
  g.quadUV(a - e - y, b + e - y, b + e + y, a - e + y, col, mat, 0, 1, 1, 0);
}
// Raised stroke (badge letters, bars): a small box standing 'depth' proud of the face, 1 mm sunk into it.
void stroke(Geo& g, const Face& f, float u0, float v0, float u1, float v1, float th, float depth, Color col, Material mat) {
  Vec3 a = f.at(u0, v0), b = f.at(u1, v1), d = b - a; float L = length(d); if (L < 1e-6f) return; d = d / L;
  g.boxAxes((a + b) * 0.5f + f.n * (depth * 0.5f - 0.001f), d, cross(f.n, d), f.n, {L * 0.5f + th * 0.5f, th * 0.5f, depth * 0.5f + 0.001f}, col, mat);
}

// Stroke font on a 4 x 4 grid, groups of four digits x0 y0 x1 y1 (y up). Square, widely spaced like the LC300 badge.
const char* glyph(char ch) {
  switch (ch) {
    case 'A': return "002424401232"; case 'C': return "440404000040"; case 'D': return "000404343443434141303000";
    case 'E': return "4404040000400232"; case 'I': return "2024"; case 'L': return "04000040"; case 'N': return "000404404044";
    case 'R': return "00040444444242022240"; case 'S': return "44040402024242404000"; case 'U': return "040000404044";
    case 'X': return "00444004"; case 'V': return "04202044";
    case '0': return "0040404444040400"; case '1': return "20241324"; case '2': return "04444442420202000040";
    case '3': return "0444444040001242"; case '4': return "040202424440"; case '5': return "44040402024242404000";
    case '6': return "44040400004040424202"; case '7': return "04444410"; case '8': return "00404044440404000242";
    case '9': return "02420204044444404000";
    default: return "";
  }
}
// Centred string at (u, v) on face. raised: boxes of 'depth', else flat quads 'depth' in front.
void text(Geo& g, const Face& f, const char* s, float u, float v, float cw, float ch, float pitch, float th, float depth, bool raised, Color col, Material mat) {
  int n = int(std::strlen(s)); float x = u - 0.5f * ((n - 1) * pitch + cw), y = v - 0.5f * ch;
  for (int i = 0; i < n; i++, x += pitch) {
    const char* q = glyph(s[i]);
    for (size_t k = 0; k + 3 < std::strlen(q); k += 4) {
      float u0 = x + cw * (q[k] - '0') / 4.f, v0 = y + ch * (q[k + 1] - '0') / 4.f, u1 = x + cw * (q[k + 2] - '0') / 4.f, v1 = y + ch * (q[k + 3] - '0') / 4.f;
      if (raised) stroke(g, f, u0, v0, u1, v1, th, depth, col, mat); else flatStroke(g, f, u0, v0, u1, v1, th, depth, col, mat);
    }
  }
}
void ellipse(Geo& g, const Face& f, float u, float v, float rx, float ry, float r, Color col, Material mat) {
  // A pressed oval with concentric bevels. A constant-radius pipe folds
  // over itself at the tight ends of the inner, horizontal ellipse.
  const int steps=rx<.025f ? 12:28;
  uint32_t base=uint32_t(g.m.v.size());
  for (int k=0;k<steps;++k) {
    float a=2*kPi*k/steps, x=std::cos(a), y=std::sin(a);
    Vec3 radial=unit(f.R*(x*ry)+f.U*(y*rx));
    for (int j=0;j<4;++j) {
      float q=std::array{1.f,.56f,-.56f,-1.f}[j];
      auto p=f.at(u+(rx+q*r)*x,v+(ry+q*r)*y,(j==1 || j==2)?1.63f*r:0);
      auto n=unit(f.n+radial*std::array{2.f,.29f,-.29f,-2.f}[j]);
      g.vtx(p,n,float(k)/steps,j/3.f,col,mat);
    }
  }
  for (int k=0;k<steps;++k) for (int j=0;j<3;++j) {
    auto a=base+k*4+j, b=base+((k+1)%steps)*4+j;
    g.quad4(a,b,b+1,a+1);
  }
}
void toyotaMark(Geo& g, const Face& f, float u, float v, float w) {   // w = overall width
  float rx = 0.5f * w, ry = 0.34f * w, r = 0.038f * w;
  ellipse(g, f, u, v, rx, ry, r, kChrome, Chrome);
  ellipse(g, f, u, v + 0.40f * ry, 0.66f * rx, 0.34f * ry, r, kChrome, Chrome);
  ellipse(g, f, u, v - 0.16f * ry, 0.26f * rx, 0.70f * ry, r, kChrome, Chrome);
}

// Qatar private plate (520 x 110 mm): white field, maroon band on the viewer's left, black numerals. Fictitious numbers.
void plate(Geo& g, Vec3 c, float w, float h, float zdir, const char* num = "290417") {
  Face f = zdir > 0 ? rearFace(c) : frontFace(c);
  flat(g, f, -w / 2 - 0.008f, w / 2 + 0.008f, -h / 2 - 0.008f, h / 2 + 0.008f, 0, {0.05f, 0.05f, 0.05f}, Sign);
  flat(g, f, -w / 2, w / 2, -h / 2, h / 2, 0.0015f, {0.90f, 0.89f, 0.84f}, Sign);
  flat(g, f, -w / 2, -w / 2 + 0.19f * w, -h / 2, h / 2, 0.003f, {0.40f, 0.045f, 0.12f}, Sign);
  for (int k = 0; k < 2; k++) flat(g, f, -w / 2 + 0.03f * w, -w / 2 + 0.16f * w, h * (k ? 0.10f : -0.28f), h * (k ? 0.24f : -0.10f), 0.0045f, {0.86f, 0.84f, 0.80f}, Sign);   // QATAR / Arabic lines
  text(g, f, num, 0.095f * w, 0, 0.085f * w * 0.62f, 0.62f * h, 0.112f * w, 0.008f, 0.0045f, false, {0.04f, 0.04f, 0.045f}, Sign);
}

// Wheel-arch lip: a rounded paint flare on the arch edge plus a black liner edge, closing the stepped loft cut.
void archLip(Geo& P, Geo& T, float x, float sx, float zc, float yc, float Ra, float clipY, bool cladding) {
  float a0 = std::asin(clampf((clipY - yc) / (Ra * 1.03f), -1.f, 1.f));   // clipY: sill line, the flare must not hang below it
  std::vector<Vec3> path, liner; const int N = 22;
  for (int k = 0; k <= N; k++) {
    float a = lerp(a0, kPi - a0, float(k) / N), s = std::sin(a), co = std::cos(a);
    path.push_back({x + sx * 0.004f, yc + Ra * 1.03f * s, zc + Ra * 1.03f * co});
    liner.push_back({x - sx * 0.012f, yc + Ra * 0.985f * s, zc + Ra * 0.985f * co});
  }
  if (cladding) P.pipe(path, 0.028f, {0.05f, 0.05f, 0.055f}, Tyre, 8); else P.pipe(path, 0.024f, kWhite, Paint, 8);
  T.pipe(liner, 0.016f, {0.02f, 0.02f, 0.022f}, Tyre, 6);
}

// Body-side running board with a chrome step strip (SUVs).
void runningBoard(Geo& P, Geo& T, float sx, float hw0, float y, float zA, float zB) {
  P.roundedBox({sx * (hw0 - 0.07f), y, 0.5f * (zA + zB)}, {0.17f, 0.05f, zB - zA}, 0.02f, {0.05f, 0.05f, 0.055f}, Tyre);
  T.roundedBox({sx * (hw0 + 0.012f), y + 0.012f, 0.5f * (zA + zB)}, {0.018f, 0.022f, zB - zA - 0.06f}, 0.008f, kChrome, Chrome, 0, 1);
}

struct RearKit { float zR, hwR, yTop, yBot, c, belt, z0, tR0, tR1, hw0; const char* num; };
// LC300-style tailgate: spoiler with high stop lamp, rear glass dressing, chrome garnish, wraparound ruby lamps
// (brake overlay in B), sculpted plate overhang with handle and camera, badges, plate, bumper step, valance and reflectors.
void suvRear(const RearKit& k, const Curve& roofC, Geo& P, Geo& T, Geo& B) {
  const Color ruby{0.30f, 0.012f, 0.02f}, led{0.62f, 0.05f, 0.04f}, brake{1.0f, 0.06f, 0.04f}, dark{0.03f, 0.03f, 0.033f};
  const float zR = k.zR; Face F = rearFace({0, 0, zR});
  // spoiler over the glass, gently drooping rearwards, with the centre stop lamp under its trailing edge
  float zs = k.z0 + k.tR0, ys = roofC(k.tR0);
  P.obox({0, ys - 0.016f, zs + 0.075f}, {k.hw0 * 1.34f, 0.035f, 0.19f}, kWhite, Paint, 0, -0.10f, 0);
  T.obox({0, ys - 0.012f, zs + 0.158f}, {0.62f, 0.016f, 0.02f}, {0.22f, 0.02f, 0.02f}, Lamp, 0, -0.10f, 0);
  B.obox({0, ys - 0.012f, zs + 0.161f}, {0.60f, 0.012f, 0.02f}, brake, Lamp, 0, -0.10f, 0);
  // rear glass dressing: defrost lines, headrest silhouettes behind the tint, wiper at the base
  auto glassAt = [&](float y, float off) {   // point and normal on the glass centre line at height y
    float lo = k.tR0, hi = k.tR1;
    for (int it = 0; it < 24; it++) { float m = 0.5f * (lo + hi); if (roofC(m) + 0.014f > y) lo = m; else hi = m; }
    float t = 0.5f * (lo + hi), dy = (roofC(t + 0.01f) - roofC(t - 0.01f)) / 0.02f; Vec3 n = unit(Vec3{0, 1, -dy});
    return std::pair<Vec3, Vec3>{Vec3{0, y, k.z0 + t} + n * off, n};
  };
  float gTop = roofC(k.tR0) - 0.05f, gBot = roofC(k.tR1) + 0.04f;
  for (float sx : {-1.f, 1.f}) {
    auto [p, n] = glassAt(lerp(gBot, gTop, 0.30f), 0.0018f); Face gf{p, {1, 0, 0}, cross(n, Vec3{1, 0, 0}), n};
    flat(T, gf, sx * 0.30f - 0.11f, sx * 0.30f + 0.11f, -0.07f, 0.06f, 0, {0.16f, 0.17f, 0.18f}, Glass);
    flat(T, gf, sx * 0.30f - 0.09f, sx * 0.30f + 0.09f, 0.06f, 0.09f, 0, {0.16f, 0.17f, 0.18f}, Glass);
  }
  { auto [p, n] = glassAt(gBot + 0.035f, 0.012f); Face gf{p, {1, 0, 0}, cross(n, Vec3{1, 0, 0}), n};
    stroke(T, gf, 0.02f, 0, -0.40f, 0.012f, 0.014f, 0.012f, dark, Tyre); T.disc(gf.at(0.03f, 0, 0.006f), 0.02f, n, dark, Tyre, 10); }
  // chrome garnish across the tailgate top and the full-width ruby lamp groups wrapping round the corners
  stroke(T, F, -0.80f * k.hwR, k.yTop + 0.005f, 0.80f * k.hwR, k.yTop + 0.005f, 0.022f, 0.012f, kChrome, Chrome);   // garnish at the glass base
  // Lamp groups: top edge on the garnish line, tall at the outer corner, tapering inwards; LED cells high on the outside,
  // a dark lower strip with small red cells and the reversing lens low and inboard.
  float ly = k.yTop - 0.085f;
  for (float sx : {-1.f, 1.f}) {
    float u0 = sx * 0.47f, um = sx * 0.70f, u1 = sx * (k.hwR - 0.01f);
    T.roundedBox({0.5f * (u0 + um), ly + 0.025f, zR - 0.02f}, {std::fabs(um - u0), 0.11f, 0.07f}, 0.018f, ruby, Lamp, 0, 1);
    T.roundedBox({0.5f * (um + u1), ly, zR - 0.02f}, {std::fabs(u1 - um), 0.16f, 0.07f}, 0.02f, ruby, Lamp, 0, 1);
    T.beam({sx * (k.hwR - 0.005f), ly + 0.005f, zR - 0.01f}, {sx * (k.hw0 * 0.93f), ly + 0.01f, zR - 0.20f}, 0.03f, 0.15f, ruby, Lamp);   // corner wrap along the rounded quarter
    stroke(T, F, u0 + sx * 0.03f, ly + 0.05f, u1 - sx * 0.05f, ly + 0.045f, 0.012f, 0.017f, led, Lamp);   // LED tail line
    for (int j = 0; j < 4; j++) T.roundedBox({sx * (k.hwR - 0.045f - 0.028f * (j % 2)), ly + 0.035f - 0.03f * (j / 2), zR + 0.012f}, {0.018f, 0.018f, 0.01f}, 0.004f, led, Lamp, 0, 1);   // corner cells
    T.roundedBox({0.5f * (u0 + u1), ly - 0.072f, zR + 0.004f}, {std::fabs(u1 - u0) - 0.02f, 0.022f, 0.012f}, 0.005f, {0.05f, 0.05f, 0.055f}, Tyre, 0, 1);   // dark lower strip
    for (int j = 0; j < 4; j++) T.roundedBox({sx * (0.70f + 0.035f * j), ly - 0.072f, zR + 0.011f}, {0.022f, 0.012f, 0.006f}, 0.003f, led, Lamp, 0, 1);
    T.roundedBox({sx * 0.56f, ly - 0.012f, zR + 0.012f}, {0.12f, 0.03f, 0.012f}, 0.006f, {0.86f, 0.86f, 0.84f}, Lamp, 0, 1);   // reversing lamp
    B.roundedBox({0.5f * (u0 + u1), ly + 0.035f, zR + 0.0165f}, {std::fabs(u1 - u0) - 0.05f, 0.07f, 0.004f}, 0.0015f, brake, Lamp, 0, 1);
    B.beam({sx * (k.hwR + 0.0f), ly + 0.012f, zR - 0.02f}, {sx * (k.hw0 * 0.935f), ly + 0.015f, zR - 0.19f}, 0.034f, 0.11f, brake, Lamp);
  }
  // sculpted overhang carrying the badges; plate recess below with handle and camera in its shadow
  float yo = ly - 0.11f;
  P.roundedBox({0, yo, zR + 0.01f}, {1.00f, 0.15f, 0.05f}, 0.022f, kWhite, Paint, 0, 2);
  Face O = rearFace({0, 0, zR + 0.035f});
  stroke(T, O, -0.18f, yo, 0.18f, yo, 0.02f, 0.006f, kChrome, Chrome);
  T.roundedBox({0, yo - 0.083f, zR + 0.012f}, {0.20f, 0.016f, 0.035f}, 0.006f, kChrome, Chrome, 0, 1);    // handle under the lip
  T.disc({0.06f, yo - 0.08f, zR + 0.03f}, 0.012f, {0, -0.6f, 0.8f}, dark, Glass, 10);                       // camera
  for (float sx : {-1.f, 1.f}) P.roundedBox({sx * 0.36f, yo - 0.17f, zR + 0.005f}, {0.05f, 0.20f, 0.03f}, 0.015f, kWhite, Paint, 0, 1);   // recess cheeks
  plate(T, {0, yo - 0.19f, zR + 0.004f}, 0.52f, 0.11f, 1.f, k.num);
  // body-coloured bumper face with chrome step strip, black valance and tow cover
  P.roundedBox({0, k.yBot + 0.07f, zR + 0.015f}, {2 * k.hwR - 0.06f, 0.15f, 0.06f}, 0.03f, kWhite, Paint, 0, 2);
  stroke(T, F, -0.62f * k.hwR, k.yBot + 0.15f, 0.62f * k.hwR, k.yBot + 0.15f, 0.014f, 0.05f, kChrome, Chrome);
  P.roundedBox({0, k.yBot - 0.03f, zR - 0.03f}, {2 * k.hwR - 0.14f, 0.16f, 0.10f}, 0.03f, {0.04f, 0.04f, 0.045f}, Tyre);
  T.roundedBox({0, k.yBot + 0.02f, zR + 0.05f}, {0.12f, 0.05f, 0.02f}, 0.01f, {0.07f, 0.07f, 0.075f}, Tyre, 0, 1);
  for (float sx : {-1.f, 1.f}) T.roundedBox({sx * (k.hwR - 0.07f), k.yBot + 0.07f, zR + 0.05f}, {0.09f, 0.03f, 0.012f}, 0.005f, {0.48f, 0.03f, 0.03f}, Lamp, 0, 1);   // reflectors
}

// Full-size SUV front: four heavy chrome bars on a dark mesh, slim headlamps with an LED underline, wide lower
// intake and the vertical corner fins round the fog lamps.
void suvFront(Geo& P, Geo& T, float zF, float hw0, float yb0, float ytop0) {
  const Color dark{0.02f, 0.02f, 0.022f}, mesh{0.045f, 0.045f, 0.05f};
  float gx = 0.60f * hw0, gy0 = yb0 + 0.11f, gy1 = ytop0 - 0.01f, gym = 0.5f * (gy0 + gy1);
  T.roundedBox({0, gym, zF + 0.02f}, {2 * gx + 0.06f, gy1 - gy0 + 0.05f, 0.07f}, 0.025f, {0.62f, 0.63f, 0.65f}, Chrome);
  T.roundedBox({0, gym, zF + 0.012f}, {2 * gx, gy1 - gy0, 0.07f}, 0.015f, mesh, Tyre);
  for (int i = 0; i < 4; i++) {
    float y = lerp(gy0 + 0.04f, gy1 - 0.04f, i / 3.f), wv = 2 * gx - 0.02f - 0.04f * (3 - i);
    T.roundedBox({0, y, zF - 0.028f}, {wv, 0.042f, 0.05f}, 0.012f, {0.86f, 0.87f, 0.89f}, Chrome, 0, 1);
    T.roundedBox({0, y - 0.024f, zF - 0.012f}, {wv - 0.02f, 0.008f, 0.03f}, 0.003f, dark, Tyre, 0, 1);   // bar shadow
  }
  for (float sx : {-1.f, 1.f}) {
    float lx0 = gx + 0.03f, lx1 = hw0 * 0.90f, ly = ytop0 - 0.045f;   // slim lamp flush in the fascia under the hood edge
    T.roundedBox({sx * 0.5f * (lx0 + lx1), ly, zF + 0.05f}, {lx1 - lx0, 0.095f, 0.11f}, 0.03f, {0.10f, 0.115f, 0.13f}, Glass, 0, 1);
    T.beam({sx * (lx1 - 0.02f), ly, zF + 0.04f}, {sx * (hw0 * 0.945f), ly + 0.005f, zF + 0.15f}, 0.075f, 0.03f, {0.10f, 0.115f, 0.13f}, Glass);   // wrap onto the wing
    for (int j = 0; j < 3; j++) T.roundedBox({sx * lerp(lx0 + 0.06f, lx1 - 0.06f, j / 2.f), ly + 0.01f, zF - 0.012f}, {0.075f, 0.045f, 0.012f}, 0.01f, {0.75f, 0.77f, 0.80f}, Chrome, 0, 1);
    T.roundedBox({sx * 0.5f * (lx0 + lx1), ly - 0.042f, zF - 0.014f}, {lx1 - lx0 - 0.03f, 0.011f, 0.01f}, 0.004f, {0.92f, 0.95f, 1.0f}, Lamp, 0, 1);   // LED line
    T.roundedBox({sx * (lx0 + 0.01f), ly - 0.01f, zF - 0.014f}, {0.011f, 0.07f, 0.01f}, 0.004f, {0.92f, 0.95f, 1.0f}, Lamp, 0, 1);
    for (int j = 0; j < 4; j++) T.obox({sx * (hw0 * 0.80f + 0.035f * j), yb0 + 0.10f, zF + 0.01f + 0.012f * j}, {0.014f, 0.17f, 0.06f}, dark, Tyre, sx * 0.35f, 0, 0.12f * sx);
    T.disc({sx * hw0 * 0.70f, yb0 + 0.06f, zF - 0.004f}, 0.03f, {0, 0, -1}, {0.85f, 0.87f, 0.9f}, Chrome, 12);
  }
  T.roundedBox({0, yb0 + 0.05f, zF + 0.02f}, {2 * gx + 0.10f, 0.16f, 0.06f}, 0.03f, dark, Tyre);   // lower intake
  for (int i = 0; i < 3; i++) T.roundedBox({0, yb0 + 0.01f + 0.04f * i, zF - 0.012f}, {2 * gx, 0.01f, 0.012f}, 0.003f, mesh, Tyre, 0, 1);
  P.roundedBox({0, yb0 - 0.05f, zF + 0.06f}, {2 * hw0 * 0.86f, 0.10f, 0.12f}, 0.04f, kWhite, Paint);   // body-colour lower lip
  T.roundedBox({0, yb0 - 0.035f, zF + 0.0f}, {2 * hw0 * 0.62f, 0.035f, 0.02f}, 0.01f, {0.04f, 0.04f, 0.045f}, Tyre);   // dark slot in the lip
  T.roundedBox({0, yb0 - 0.065f, zF + 0.0f}, {0.70f, 0.05f, 0.03f}, 0.010f, {0.55f, 0.56f, 0.58f}, Metal);              // skid plate
}

// Glazing variation: smoke tint darkening towards the belt, slightly lighter towards the roof.
void tintGlass(Mesh& m, float belt, float H) {
  for (Vertex& v : m.v) {
    if (v.mat != Glass || std::fabs(v.c.x - kGlass.x) > 1e-4f || std::fabs(v.c.z - kGlass.z) > 1e-4f) continue;
    float f = clampf((v.p.y - belt) / std::max(0.2f, H - belt), 0.f, 1.f);
    v.c = {lerp(0.032f, 0.085f, f), lerp(0.040f, 0.100f, f), lerp(0.050f, 0.118f, f)};
  }
}
