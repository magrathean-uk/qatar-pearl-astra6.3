// Traffic bodywork kit (included by Vehicles.cpp inside pearl::vehicles' anonymous namespace, after VehiclesBody.inl).
// Portable C++23. Near-LOD front and rear dressing for the background traffic styles (not the LC300, not the van):
// inset headlamp and tail-lamp units with real depth, projector optics and light-guide DRLs, recessed grilles and
// intakes with a slatted mesh behind the frame, a roadworthy lower bumper, legible Qatar plates, wipers and alloy wheels.
// See docs/TrafficBody.md. Everything here is trim (untinted) except the lower bumper skirts, which are paint.

struct TbUV { float u, v; };

// Quad and triangle that face a wanted direction whatever the corner order (keeps lighting right on two-sided meshes).
void tbQuad(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 want, Color col, Material mat) {
  if (dot(cross(c - a, d - b), want) < 0) std::swap(b, d);
  g.quad(a, b, c, d, col, mat);
}
void tbTri(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 want, Color col, Material mat) {
  if (dot(cross(b - a, c - a), want) < 0) std::swap(b, c);
  g.tri(a, b, c, col, mat);
}
float tbArea(const std::vector<TbUV>& p) { float a = 0; for (size_t i = 0; i < p.size(); i++) { TbUV x = p[i], y = p[(i + 1) % p.size()]; a += x.u * y.v - y.u * x.v; } return 0.5f * a; }
std::vector<TbUV> tbCCW(std::vector<TbUV> p) { if (tbArea(p) < 0) std::reverse(p.begin(), p.end()); return p; }
// Outline grown outwards by d (vertex normals averaged over the two edges, mitred).
std::vector<TbUV> tbGrow(const std::vector<TbUV>& p, float d) {
  std::vector<TbUV> o; size_t n = p.size();
  for (size_t i = 0; i < n; i++) {
    TbUV a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
    float e1x = b.u - a.u, e1y = b.v - a.v, e2x = c.u - b.u, e2y = c.v - b.v;
    float l1 = std::hypot(e1x, e1y) + 1e-9f, l2 = std::hypot(e2x, e2y) + 1e-9f;
    float n1x = e1y / l1, n1y = -e1x / l1, n2x = e2y / l2, n2y = -e2x / l2;   // outward for CCW
    float mx = n1x + n2x, my = n1y + n2y, ml = std::hypot(mx, my) + 1e-9f; mx /= ml; my /= ml;
    float k = d / std::max(0.35f, mx * n1x + my * n1y);
    o.push_back({b.u + mx * k, b.v + my * k});
  }
  return o;
}

// An inset unit on a face: a rim of width 'rim' standing 'front' proud of the face, outer walls back to the face,
// inner walls 'depth' deep and a back plate. Returns the back-plate offset so optics can be placed inside.
float tbInset(Geo& g, const Face& f, std::vector<TbUV> o, float front, float depth, float rim, Color rimCol, Material rimMat,
              Color wallCol, Color backCol, Material backMat) {
  o = tbCCW(o); std::vector<TbUV> w = tbGrow(o, rim); size_t n = o.size();
  float back = std::max(0.003f, front - depth);
  TbUV cen{0, 0}; for (TbUV q : o) { cen.u += q.u / n; cen.v += q.v / n; }
  for (size_t i = 0; i < n; i++) {
    size_t j = (i + 1) % n;
    Vec3 i0 = f.at(o[i].u, o[i].v, front), i1 = f.at(o[j].u, o[j].v, front), w0 = f.at(w[i].u, w[i].v, front), w1 = f.at(w[j].u, w[j].v, front);
    tbQuad(g, w0, w1, i1, i0, f.n, rimCol, rimMat);   // rim face
    Vec3 out = unit(f.R * (o[j].v - o[i].v) - f.U * (o[j].u - o[i].u));   // outward in the face plane
    tbQuad(g, w0, w1, f.at(w[j].u, w[j].v, 0), f.at(w[i].u, w[i].v, 0), out, wallCol, Tyre);   // outer wall back to the body
    tbQuad(g, i0, i1, f.at(o[j].u, o[j].v, back), f.at(o[i].u, o[i].v, back), -out, wallCol, Tyre);   // inner wall: the recess
    tbTri(g, f.at(cen.u, cen.v, back), f.at(o[i].u, o[i].v, back), f.at(o[j].u, o[j].v, back), f.n, backCol, backMat);
  }
  return back;
}
// Projector cell: chrome reflector bowl, dark lens dome with a bright inner ring.
void tbProjector(Geo& g, const Face& f, float u, float v, float off, float r) {
  Vec3 c = f.at(u, v, off);
  g.lathe(c, f.n, {{r * 1.30f, 0.0f}, {r * 1.05f, 0.012f}}, {0.80f, 0.81f, 0.83f}, Chrome, 14);          // reflector cone
  g.lathe(c + f.n * 0.0115f, f.n, {{r, 0.f}, {r * 0.92f, 0.006f}, {r * 0.55f, 0.010f}, {0, 0.012f}}, {0.13f, 0.16f, 0.21f}, Glass, 14, false, 60);   // lens
  g.lathe(c + f.n * 0.0118f, f.n, {{r * 1.08f, 0.f}, {r * 0.98f, 0.002f}}, {0.92f, 0.94f, 0.97f}, Lamp, 14);   // lit ring
}
// Light guide (DRL, LED tail line) along a path in the face plane.
void tbGuide(Geo& g, const Face& f, std::initializer_list<TbUV> path, float off, float r, Color col) {
  std::vector<Vec3> p; for (TbUV q : path) p.push_back(f.at(q.u, q.v, off));
  g.pipe(p, r, col, Lamp, 6);
}
// Slatted mesh inside a rectangle: vertical slats with a few horizontal ties, all standing on the back plate.
void tbMesh(Geo& g, const Face& f, float u0, float u1, float v0, float v1, float off, float pitch, int ties, Color col) {
  int nv = std::max(2, int((u1 - u0) / pitch));
  for (int i = 1; i < nv; i++) { float u = lerp(u0, u1, float(i) / nv); g.boxAxes(f.at(u, 0.5f * (v0 + v1), off), f.R, f.U, f.n, {0.0035f, 0.5f * (v1 - v0), 0.006f}, col, Metal); }
  for (int k = 1; k <= ties; k++) { float v = lerp(v0, v1, float(k) / (ties + 1)); g.boxAxes(f.at(0.5f * (u0 + u1), v, off + 0.002f), f.R, f.U, f.n, {0.5f * (u1 - u0), 0.0035f, 0.006f}, col, Metal); }
}

// ---------------------------------------------------------------- Qatar plate
// Bold plate numerals on a 4 x 6 grid (x0 y0 x1 y1, y up), with diagonals where the real face has them, so the digits
// read as numbers rather than a barcode when the plate is 2-18 m away.
const char* tbDigit(char ch) {
  switch (ch) {
    case '0': return "0040404646060600";
    case '1': return "20262615";
    case '2': return "0646464343000040";
    case '3': return "0646464040001343";
    case '4': return "303636020242";
    case '5': return "46060603034343404000";
    case '6': return "46060600004040434303";
    case '7': return "06464610";
    case '8': return "00404046460606000343";
    case '9': return "00404046460606030343";
    default: return "";
  }
}
// The plate: dark holder, white field, maroon band with the serrated edge and QATAR lines, screws, numerals.
void tbPlate(Geo& g, Vec3 c, float zdir, const char* num) {
  const float w = 0.52f, h = 0.11f;
  Face f = zdir > 0 ? rearFace(c) : frontFace(c);
  const Color maroon{0.40f, 0.045f, 0.12f}, ink{0.03f, 0.03f, 0.035f};
  flat(g, f, -w / 2 - 0.012f, w / 2 + 0.012f, -h / 2 - 0.012f, h / 2 + 0.012f, 0, {0.035f, 0.035f, 0.038f}, Sign);       // holder
  flat(g, f, -w / 2, w / 2, -h / 2, h / 2, 0.0015f, {0.91f, 0.90f, 0.86f}, Sign);
  float bx = -w / 2 + 0.17f * w;
  flat(g, f, -w / 2, bx, -h / 2, h / 2, 0.003f, maroon, Sign);
  for (int k = 0; k < 9; k++) {   // serrated edge, nine points into the white as on the flag
    float v0 = -h / 2 + h * k / 9.f, v1 = -h / 2 + h * (k + 1) / 9.f;
    Vec3 a = f.at(bx, v0, 0.003f), b = f.at(bx + 0.012f, 0.5f * (v0 + v1), 0.003f), d = f.at(bx, v1, 0.003f);   // explicit UV: untextured Sign keeps u in [0,1]
    if (dot(cross(b - a, d - a), f.n) < 0) std::swap(b, d);
    g.tri3(g.vtx(a, f.n, 0.5f, 0.5f, maroon, Sign), g.vtx(b, f.n, 0.5f, 0.5f, maroon, Sign), g.vtx(d, f.n, 0.5f, 0.5f, maroon, Sign));
  }
  for (int k = 0; k < 2; k++) flat(g, f, -w / 2 + 0.022f, bx - 0.018f, h * (k ? 0.12f : -0.26f), h * (k ? 0.25f : -0.08f), 0.0045f, {0.88f, 0.86f, 0.82f}, Sign);   // QATAR / Arabic
  for (float su : {-1.f, 1.f}) g.disc(f.at(su * 0.19f + 0.04f, 0.0f, 0.0042f), 0.0055f, f.n, {0.72f, 0.73f, 0.75f}, Metal, 6);   // screws
  int n = int(std::strlen(num)); const float cw = 0.036f, ch = 0.070f, pitch = 0.052f, th = 0.0105f;
  float x = 0.5f * (bx + 0.012f + w / 2) - 0.5f * ((n - 1) * pitch + cw), y = -0.5f * ch;
  for (int i = 0; i < n; i++, x += pitch) {
    const char* q = tbDigit(num[i]); size_t L = std::strlen(q);
    for (size_t k = 0; k + 3 < L; k += 4) {
      float u0 = x + cw * (q[k] - '0') / 4.f, v0 = y + ch * (q[k + 1] - '0') / 6.f, u1 = x + cw * (q[k + 2] - '0') / 4.f, v1 = y + ch * (q[k + 3] - '0') / 6.f;
      flatStroke(g, f, u0 + th * 0.5f * (q[k] == '0') - th * 0.5f * (q[k] == '4'), v0 + th * 0.5f * (q[k + 1] == '0') - th * 0.5f * (q[k + 1] == '6'),
                 u1 + th * 0.5f * (q[k + 2] == '0') - th * 0.5f * (q[k + 2] == '4'), v1 + th * 0.5f * (q[k + 3] == '0') - th * 0.5f * (q[k + 3] == '6'), th, 0.0045f, ink, Sign);
    }
  }
}

// ---------------------------------------------------------------- headlamps
// Swept inset headlamp for one side. x0/x1: inner/outer edge (|x|), yt: top line. sx: car side. suv: taller unit.
void tbHeadlamp(Geo& T, float zF, float sx, float x0, float x1, float yt, bool suv) {
  Face f = frontFace({0, 0, zF});
  const float hIn = suv ? 0.105f : 0.075f, hOut = suv ? 0.085f : 0.050f;
  auto U = [&](float x) { return -sx * x; };
  std::vector<TbUV> o = {{U(x0), yt - hIn}, {U(lerp(x0, x1, 0.55f)), yt - hIn + 0.010f}, {U(x1), yt - hOut}, {U(x1 + 0.006f), yt - 0.012f},
                         {U(lerp(x0, x1, 0.45f)), yt}, {U(x0 - 0.012f), yt - 0.016f}};
  const Color housing{0.055f, 0.058f, 0.064f}, bezel{0.018f, 0.018f, 0.02f};
  float back = tbInset(T, f, o, 0.030f, 0.024f, 0.008f, bezel, Glass, bezel, housing, Metal);
  float span = x1 - x0, r = suv ? 0.029f : 0.022f, pv = yt - 0.5f * hIn + 0.004f;
  tbProjector(T, f, U(x0 + 0.24f * span), pv, back, r);                         // low beam
  tbProjector(T, f, U(x0 + 0.50f * span), pv + 0.004f, back, r * 0.85f);       // high beam
  // light-guide DRL: along the top edge and down the outer end, the unit's signature
  tbGuide(T, f, {{U(x0 + 0.04f), yt - 0.020f}, {U(x0 + 0.70f * span), yt - 0.014f}, {U(x1 - 0.018f), yt - 0.022f}, {U(x1 - 0.020f), yt - hOut + 0.016f}}, back + 0.007f, 0.0055f, {0.96f, 0.97f, 1.0f});
  if (suv) tbGuide(T, f, {{U(x0 + 0.04f), yt - hIn + 0.016f}, {U(x0 + 0.55f * span), yt - hIn + 0.024f}}, back + 0.007f, 0.0045f, {0.96f, 0.97f, 1.0f});
  // amber indicator cells near the outer end, below the DRL
  for (int k = 0; k < 3; k++) T.boxAxes(f.at(U(x0 + (0.74f + 0.07f * k) * span), yt - 0.5f * (hIn + hOut) + 0.004f, back + 0.004f), f.R, f.U, f.n, {0.012f, 0.008f, 0.004f}, {0.85f, 0.42f, 0.04f}, Lamp);
}

// Body-colour lower bumper skirt from yBot to yTop with its face zb in front of the nose, built round a rectangular
// opening (|x| < ix, iy0 < y < iy1) so an inset intake can sink behind the face instead of being buried in a solid box.
void tbSkirt(Geo& P, float zF, float noseHw, float yBot, float yTop, float zb, float ix, float iy0, float iy1) {
  const float D = 0.13f, zc = zF - zb + 0.5f * D, X = noseHw - 0.015f;
  for (float sx : {-1.f, 1.f}) P.roundedBox({sx * 0.5f * (ix + X), 0.5f * (yBot + yTop), zc}, {X - ix, yTop - yBot, D}, 0.012f, kWhite, Paint, 0, 1);
  P.box({0, 0.5f * (yBot + iy0), zc}, {2 * ix, iy0 - yBot, D}, kWhite, Paint);
  P.box({0, 0.5f * (iy1 + yTop), zc}, {2 * ix, yTop - iy1, D}, kWhite, Paint);
}

// ---------------------------------------------------------------- full-size SUV front (style 4)
void tbSuvFront(Geo& P, Geo& T, float zF, float hw0, float yb0, float ytop0, float noseHw, const char* num) {
  Face f = frontFace({0, 0, zF});
  const Color dark{0.02f, 0.02f, 0.022f}, mesh{0.07f, 0.072f, 0.078f}, chrome{0.84f, 0.85f, 0.87f};
  const float gx = 0.52f * hw0, gy0 = yb0 + 0.175f, gy1 = ytop0 + 0.005f;
  // Grille: thick chrome frame 4.5 cm proud, slatted mesh 3 cm back, three heavy bars and the badge on a dark boss.
  std::vector<TbUV> g = {{-gx, gy0}, {gx, gy0}, {gx + 0.02f, gy1 - 0.03f}, {gx, gy1}, {-gx, gy1}, {-gx - 0.02f, gy1 - 0.03f}};
  float back = tbInset(T, f, g, 0.045f, 0.040f, 0.030f, chrome, Chrome, {0.30f, 0.30f, 0.32f}, dark, Tyre);
  tbMesh(T, f, -gx, gx, gy0, gy1, back + 0.006f, 0.034f, 2, mesh);
  for (int i = 0; i < 3; i++) {
    float v = lerp(gy0 + 0.055f, gy1 - 0.055f, i / 2.f), bw = 2 * gx - 0.05f;
    T.roundedBox(f.at(0, v, back + 0.028f), {bw, 0.034f, 0.030f}, 0.012f, chrome, Chrome, 0, 1);
    T.boxAxes(f.at(0, v - 0.021f, back + 0.020f), f.R, f.U, f.n, {0.5f * bw - 0.01f, 0.004f, 0.010f}, dark, Tyre);   // bar shadow lip
  }
  T.roundedBox(f.at(0, lerp(gy0 + 0.055f, gy1 - 0.055f, 0.5f), back + 0.040f), {0.20f, 0.085f, 0.016f}, 0.03f, {0.03f, 0.03f, 0.035f}, Glass, 0, 1);   // boss
  ellipse(T, Face{f.c + f.n * (back + 0.0485f), f.R, f.U, f.n}, 0, lerp(gy0 + 0.055f, gy1 - 0.055f, 0.5f), 0.075f, 0.032f, 0.006f, chrome, Chrome);   // neutral oval badge on the boss
  // Headlamps: inset units outboard of the grille, under the bonnet edge.
  for (float sx : {-1.f, 1.f}) tbHeadlamp(T, zF, sx, gx + 0.085f, noseHw - 0.03f, ytop0 + 0.005f, true);
  // Lower bumper: body-colour skirt carrying the plate, a recessed intake with mesh, fog pods and sensors.
  const float zb = 0.02f;   // bumper face offset in front of zF
  tbSkirt(P, zF, noseHw, yb0 - 0.13f, yb0, zb, 0.50f * hw0, yb0 - 0.105f, yb0 - 0.035f);
  std::vector<TbUV> in = {{-0.50f * hw0, yb0 - 0.105f}, {0.50f * hw0, yb0 - 0.105f}, {0.46f * hw0, yb0 - 0.035f}, {-0.46f * hw0, yb0 - 0.035f}};
  float ib = tbInset(T, f, in, zb + 0.006f, zb + 0.003f, 0.010f, {0.03f, 0.03f, 0.033f}, Tyre, dark, dark, Tyre);   // back sits in the opening
  tbMesh(T, f, -0.47f * hw0, 0.47f * hw0, yb0 - 0.10f, yb0 - 0.04f, ib + 0.007f, 0.030f, 1, mesh);
  for (float sx : {-1.f, 1.f}) {
    float u = -sx * 0.76f * hw0, v = yb0 - 0.062f;
    std::vector<TbUV> pod = {{u - 0.05f, v - 0.043f}, {u + 0.05f, v - 0.043f}, {u + 0.055f, v + 0.038f}, {u - 0.045f, v + 0.042f}};
    float pb = tbInset(T, f, pod, zb + 0.013f, 0.009f, 0.008f, {0.03f, 0.03f, 0.033f}, Tyre, dark, dark, Tyre);   // pod stands on the skirt face
    T.disc(f.at(u, v + 0.010f, pb + 0.0025f), 0.022f, f.n, {0.80f, 0.81f, 0.83f}, Chrome, 12);
    T.disc(f.at(u, v + 0.010f, pb + 0.004f), 0.015f, f.n, {0.90f, 0.92f, 0.95f}, Lamp, 12);
    T.boxAxes(f.at(u, v - 0.026f, pb + 0.004f), f.R, f.U, f.n, {0.032f, 0.005f, 0.004f}, {0.96f, 0.97f, 1.0f}, Lamp);   // LED fog bar
  }
  T.roundedBox(f.at(0, yb0 - 0.148f, -0.010f), {0.86f, 0.032f, 0.06f}, 0.010f, {0.60f, 0.61f, 0.63f}, Metal, 0, 1);   // silver skid plate under the skirt
  for (int k = -3; k <= 3; k++) T.boxAxes(f.at(k * 0.10f, yb0 - 0.148f, 0.021f), f.R, f.U, f.n, {0.012f, 0.010f, 0.002f}, {0.25f, 0.25f, 0.27f}, Tyre);   // skid ribs
  tbPlate(T, {0, yb0 + 0.075f, zF - 0.006f}, -1.f, num);
  // bonnet shut line and washer jets just above the lamps and grille
  T.boxAxes(f.at(0, ytop0 + 0.028f, 0.0015f), f.R, f.U, f.n, {noseHw - 0.06f, 0.003f, 0.0015f}, {0.02f, 0.02f, 0.02f}, Tyre);
}

// ---------------------------------------------------------------- sedan, hatch, compact, luxury and pickup front
void tbCarFront(const Spec& S, Geo& P, Geo& T, float zF, float hw0, float yb0, float ytop0, float noseHw, const char* num) {
  Face f = frontFace({0, 0, zF});
  const bool pick = S.kind == 4, lux = S.style == 7, hatch = S.kind == 3;
  const Color dark{0.02f, 0.02f, 0.022f}, mesh{0.08f, 0.082f, 0.088f}, chrome{0.84f, 0.85f, 0.87f}, gloss{0.025f, 0.025f, 0.028f};
  const float gx = (pick ? 0.55f : lux ? 0.36f : 0.40f) * hw0, gy1 = ytop0 - 0.02f, gy0 = pick ? yb0 + 0.16f : std::max(yb0 + 0.155f, gy1 - (lux ? 0.16f : 0.10f));
  // upper grille: trapezoid frame (chrome on luxury and pickup, gloss black otherwise), slatted mesh, neutral badge
  std::vector<TbUV> g = {{-gx + 0.03f, gy0}, {gx - 0.03f, gy0}, {gx, gy1 - 0.02f}, {gx - 0.02f, gy1}, {-gx + 0.02f, gy1}, {-gx, gy1 - 0.02f}};
  bool bright = pick || lux;
  float back = tbInset(T, f, g, 0.030f, 0.030f, bright ? 0.018f : 0.012f, bright ? chrome : gloss, bright ? Chrome : Glass, gloss, dark, Tyre);
  tbMesh(T, f, -gx + 0.01f, gx - 0.01f, gy0 + 0.005f, gy1 - 0.005f, back + 0.007f, lux ? 0.022f : 0.030f, pick ? 2 : 1, lux ? Color{0.55f, 0.56f, 0.58f} : mesh);
  if (pick) for (int i = 0; i < 2; i++) T.roundedBox(f.at(0, lerp(gy0 + 0.06f, gy1 - 0.06f, float(i)), back + 0.024f), {2 * gx - 0.06f, 0.030f, 0.026f}, 0.01f, chrome, Chrome, 0, 1);
  float bv = 0.5f * (gy0 + gy1);
  T.disc(f.at(0, bv, back + 0.021f), 0.030f, f.n, {0.03f, 0.03f, 0.035f}, Glass, 16);
  ellipse(T, Face{f.c + f.n * (back + 0.0215f), f.R, f.U, f.n}, 0, bv, 0.036f, 0.022f, 0.004f, chrome, Chrome);
  for (float sx : {-1.f, 1.f}) tbHeadlamp(T, zF, sx, gx + 0.045f, noseHw - 0.025f, ytop0 - 0.004f, false);
  // lower bumper: body-colour skirt below the nose, a wide recessed intake, corner fog pods, plate between grille and intake
  const float zb = 0.010f;
  float iw = (hatch ? 0.40f : 0.44f) * hw0;
  tbSkirt(P, zF, noseHw, yb0 - 0.11f, yb0, zb, iw + 0.03f, yb0 - 0.09f, yb0 - 0.03f);
  std::vector<TbUV> in = {{-iw - 0.03f, yb0 - 0.09f}, {iw + 0.03f, yb0 - 0.09f}, {iw, yb0 - 0.03f}, {-iw, yb0 - 0.03f}};
  float ib = tbInset(T, f, in, zb + 0.006f, zb + 0.003f, 0.009f, gloss, Glass, dark, dark, Tyre);   // back sits in the opening
  tbMesh(T, f, -iw - 0.02f, iw + 0.02f, yb0 - 0.085f, yb0 - 0.035f, ib + 0.0055f, 0.028f, 1, mesh);
  for (float sx : {-1.f, 1.f}) {
    float u = -sx * 0.70f * hw0, v = yb0 - 0.058f;
    std::vector<TbUV> pod = {{u - 0.055f, v - 0.030f}, {u + 0.055f, v - 0.030f}, {u + 0.065f, v + 0.026f}, {u - 0.045f, v + 0.030f}};
    for (auto& q : pod) q.u = u + (q.u - u) * (sx > 0 ? 1.f : -1.f);   // mirror the slant so both pods sweep outwards
    float pb = tbInset(T, f, pod, zb + 0.011f, 0.008f, 0.007f, gloss, Glass, dark, dark, Tyre);   // pod stands on the skirt face
    T.disc(f.at(u, v, pb + 0.003f), 0.020f, f.n, {0.80f, 0.81f, 0.83f}, Chrome, 12);
    T.disc(f.at(u, v, pb + 0.0045f), 0.014f, f.n, {0.90f, 0.92f, 0.95f}, Lamp, 12);
  }
  tbPlate(T, {0, yb0 + 0.068f, zF - 0.006f}, -1.f, num);
  T.boxAxes(f.at(0, std::max(ytop0 + 0.012f, gy1 + 0.035f), 0.0015f), f.R, f.U, f.n, {noseHw - 0.08f, 0.003f, 0.0015f}, {0.02f, 0.02f, 0.02f}, Tyre);   // bonnet shut line
}

// ---------------------------------------------------------------- rear lamps
// Inset tail lamp with a ruby back, an LED light-guide C, reversing lens and the brake overlay just inside the rim.
void tbTailLamp(Geo& T, Geo& B, float zR, float sx, float xc, float yc, float w, float h) {
  Face f = rearFace({0, 0, zR});
  auto U = [&](float x) { return sx * x; };
  float xi = xc - 0.5f * w, xo = xc + 0.5f * w;
  std::vector<TbUV> o = {{U(xi), yc - 0.30f * h}, {U(xo - 0.02f), yc - 0.5f * h}, {U(xo), yc - 0.30f * h}, {U(xo), yc + 0.5f * h}, {U(xi + 0.02f), yc + 0.42f * h}, {U(xi - 0.01f), yc + 0.05f * h}};
  float back = tbInset(T, f, o, 0.022f, 0.016f, 0.007f, {0.03f, 0.012f, 0.014f}, Glass, {0.05f, 0.02f, 0.02f}, {0.30f, 0.012f, 0.016f}, Lamp);
  tbGuide(T, f, {{U(xi + 0.03f), yc + 0.30f * h}, {U(xo - 0.025f), yc + 0.34f * h}, {U(xo - 0.025f), yc - 0.28f * h}, {U(xi + 0.06f), yc - 0.18f * h}}, back + 0.004f, 0.004f, {0.78f, 0.06f, 0.05f});
  T.boxAxes(f.at(U(xi + 0.30f * w), yc + 0.02f, back + 0.003f), f.R, f.U, f.n, {0.16f * w, 0.10f * h, 0.003f}, {0.88f, 0.88f, 0.86f}, Lamp);   // reversing lens
  // brake overlay: fan over the inner outline, 4 mm in front of the light guide and 2 mm behind the rim face
  o = tbCCW(o); TbUV cen{0, 0}; for (TbUV q : o) { cen.u += q.u / o.size(); cen.v += q.v / o.size(); }
  for (size_t i = 0; i < o.size(); i++) { size_t j = (i + 1) % o.size();
    tbTri(B, f.at(cen.u, cen.v, 0.0195f), f.at(o[i].u, o[i].v, 0.0195f), f.at(o[j].u, o[j].v, 0.0195f), f.n, {1.0f, 0.05f, 0.04f}, Lamp); }
}

// ---------------------------------------------------------------- wipers
void tbWiper(Geo& T, Vec3 pivot, Vec3 tip, Vec3 up) {
  const Color blk{0.025f, 0.025f, 0.028f};
  T.beam(pivot, tip, 0.011f, 0.008f, blk, Tyre);                                   // arm
  Vec3 d = unit(tip - pivot), side = unit(cross(up, d));
  Vec3 m = tip - d * 0.03f + up * 0.006f;
  T.beam(m - side * 0.0f - d * 0.26f, m + d * 0.20f, 0.016f, 0.010f, blk, Tyre);   // blade along the arm, resting on the glass
  T.disc(pivot + up * 0.006f, 0.017f, up, {0.04f, 0.04f, 0.045f}, Tyre, 10);        // pivot cap
}

// ---------------------------------------------------------------- alloy wheel face (non-LC300, near LOD)
// Twin-spoke (cars) or split six-spoke (SUV, pickup) face with a dished centre, lug nuts, a centre cap and a ventilated
// disc behind the spokes. xo: outer face plane of the rim, rimR: rim radius.
void tbWheelFace(Geo& g, float xo, float rimR, bool truck) {
  const Color alloy{0.70f, 0.71f, 0.73f}, dark{0.22f, 0.22f, 0.24f};
  g.lathe({xo + 0.003f, 0, 0}, {1, 0, 0}, {{0.080f, 0}, {rimR - 0.040f, 0}, {rimR - 0.040f, 0.003f}, {0.080f, 0.003f}}, {0.40f, 0.39f, 0.37f}, Metal, 24, true);   // disc face behind the spokes
  int n = truck ? 6 : 5;
  for (int i = 0; i < n; i++) {
    float a = 2 * kPi * (i + 0.5f) / n;
    for (float s : {-1.f, 1.f}) {
      float ai = a + s * 0.20f, ao = a + s * (truck ? 0.10f : 0.13f);
      Vec3 in{xo + 0.020f, 0.060f * std::cos(ai), 0.060f * std::sin(ai)}, out{xo + 0.012f, (rimR - 0.010f) * std::cos(ao), (rimR - 0.010f) * std::sin(ao)};
      Vec3 d = out - in; float L = length(d); d = d / L;
      Vec3 tg = unit(cross(Vec3{1, 0, 0}, d)); Vec3 ax = cross(d, tg);   // right handed: d x tg = ax (roughly +x)
      g.boxAxes((in + out) * 0.5f, d, tg, ax, {0.5f * L, truck ? 0.012f : 0.010f, 0.009f}, alloy, Metal);
    }
    Vec3 nut{xo + 0.030f, 0.050f * std::cos(a), 0.050f * std::sin(a)};
    g.tube(nut - Vec3{0.006f, 0, 0}, nut + Vec3{0.006f, 0, 0}, 0.0085f, {0.80f, 0.81f, 0.83f}, Chrome, 6);
  }
  g.lathe({xo + 0.012f, 0, 0}, {1, 0, 0}, {{0.072f, 0}, {0.066f, 0.014f}, {0.040f, 0.024f}, {0, 0.028f}}, alloy, Metal, 18);   // dished hub
  g.disc({xo + 0.0405f, 0, 0}, 0.027f, {1, 0, 0}, {0.16f, 0.165f, 0.175f}, Metal, 14);   // centre cap, graphite
  g.lathe({xo + 0.0395f, 0, 0}, {1, 0, 0}, {{0.029f, 0}, {0.027f, 0.003f}}, dark, Metal, 14);
}
