// Offline generator for road and shop signs (macOS CoreText + CoreGraphics + ImageIO, no runtime dependency).
// Reads tools/signs/panels.tsv, draws every panel with real CoreText shaping (Arabic joins and bidi come from CTLine),
// writes assets/textures/Sign.png and src/SignsAtlas.hpp (rects in pixels).
// Build and run from the repo root:  bash tools/signs/build-atlas.sh
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <ImageIO/ImageIO.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static const int ROAD = 2048, N = 2 * ROAD, GUT = 14, BLEED = 10;
struct Row { std::string name, kind, en, ar, opt; int w = 0, h = 0, x = 0, y = 0, pad = 0; bool late = false, fixed = false;
  bool sheet = false;            // "=x,y": pinned to a free rectangle anywhere on the 4096 sheet (drawn on the full canvas)
  std::string parent;            // "^name": one legend line packed inside a sheet panel; not a kAtlas entry
  double left = 0, yc = 0; };    // legend line: slab left edge and centre height on the sign (metres)
static CGContextRef g;
static void col(double r, double gg, double b, double a = 1) { CGContextSetRGBFillColor(g, r, gg, b, a); CGContextSetRGBStrokeColor(g, r, gg, b, a); }
static const double RED[3] = {0.78, 0.07, 0.12}, WHITE[3] = {0.97, 0.97, 0.95}, BLACK[3] = {0.05, 0.05, 0.06};
static const double BLUE[3] = {0.0, 0.30, 0.62}, BROWN[3] = {0.40, 0.22, 0.10}, MAROON[3] = {0.541, 0.082, 0.22};
static void C(const double* c, double a = 1) { col(c[0], c[1], c[2], a); }

// Text: font by name, shrunk to fit maxW, ink centred on (cx,cy). Arabic shaping and direction are done by CoreText.
static double drawText(const std::string& utf8, const char* font, double size, double cx, double cy, double maxW,
                       double maxH = N, double kern = 0) {   // kern: extra tracking in pixels (0 leaves the run untouched)
  CFStringRef s = CFStringCreateWithBytes(nullptr, (const UInt8*)utf8.data(), utf8.size(), kCFStringEncodingUTF8, false);
  CFStringRef fn = CFStringCreateWithCString(nullptr, font, kCFStringEncodingUTF8);
  double sz = size;
  for (int pass = 0; pass < 2; pass++) {
    CTFontRef f = CTFontCreateWithName(fn, sz, nullptr);
    CFNumberRef kn = CFNumberCreate(nullptr, kCFNumberDoubleType, &kern);
    CFStringRef keys[3] = {kCTFontAttributeName, kCTForegroundColorFromContextAttributeName, kCTKernAttributeName};
    CFTypeRef vals[3] = {f, kCFBooleanTrue, kn};
    CFDictionaryRef d = CFDictionaryCreate(nullptr, (const void**)keys, (const void**)vals, kern != 0 ? 3 : 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFRelease(kn);
    CFAttributedStringRef as = CFAttributedStringCreate(nullptr, s, d);
    CTLineRef line = CTLineCreateWithAttributedString(as);
    CGContextSetTextMatrix(g, CGAffineTransformIdentity);   // measure in plain text space (y up from the baseline)
    CGRect b = CTLineGetImageBounds(line, g);
    if (pass == 0 && (b.size.width > maxW || b.size.height > maxH)) {
      sz *= std::min(maxW / b.size.width, maxH / b.size.height);
      CFRelease(line); CFRelease(as); CFRelease(d); CFRelease(f); continue;
    }
    CGContextSetTextMatrix(g, CGAffineTransformMakeScale(1, -1));
    CGContextSetTextPosition(g, cx - b.origin.x - b.size.width / 2, cy + b.origin.y + b.size.height / 2);
    CTLineDraw(line, g);
    CFRelease(line); CFRelease(as); CFRelease(d); CFRelease(f);
    break;
  }
  CFRelease(s); CFRelease(fn);
  return sz;
}
static const char* LATIN = "HelveticaNeue-Bold";
static const char* ARAB = "GeezaPro-Bold";
static void poly(const std::vector<CGPoint>& p, bool stroke = false, double lw = 0) {
  CGContextBeginPath(g); CGContextMoveToPoint(g, p[0].x, p[0].y);
  for (size_t i = 1; i < p.size(); i++) CGContextAddLineToPoint(g, p[i].x, p[i].y);
  CGContextClosePath(g);
  if (stroke) { CGContextSetLineWidth(g, lw); CGContextSetLineJoin(g, kCGLineJoinRound); CGContextDrawPath(g, kCGPathFillStroke); } else CGContextFillPath(g);
}
static void rect(double x, double y, double w, double h) { CGContextFillRect(g, CGRectMake(x, y, w, h)); }
static void disc(double cx, double cy, double r) { CGContextFillEllipseInRect(g, CGRectMake(cx - r, cy - r, 2 * r, 2 * r)); }
static void line(double x0, double y0, double x1, double y1, double w) { CGContextSetLineWidth(g, w); CGContextSetLineCap(g, kCGLineCapRound); CGContextBeginPath(g); CGContextMoveToPoint(g, x0, y0); CGContextAddLineToPoint(g, x1, y1); CGContextStrokePath(g); }

// Warning triangle in a tile: sharp outer triangle (the mesh uses it), rounded white field. Returns nothing; shape constants are shared with C++.
static const double TRI_APEX_Y = 20, TRI_BASE_Y = 424, TRI_HALF = 210;  // tile 448: apex (224,20), base corners (14,424) (434,424)
static void triangleSign(int T) {
  C(RED); rect(0, 0, T, T);
  CGPoint a{T / 2.0, TRI_APEX_Y}, b{T / 2.0 - TRI_HALF, TRI_BASE_Y}, c{T / 2.0 + TRI_HALF, TRI_BASE_Y};
  CGPoint m{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3};
  double k = 0.745;
  auto sc = [&](CGPoint p) { return CGPoint{m.x + (p.x - m.x) * k, m.y + (p.y - m.y) * k}; };
  C(WHITE); poly({sc(a), sc(b), sc(c)}, true, 26);
}
static void pedestrian(double ox, double oy) {
  // The two lit crossings on Street 201 use this particular leftward stride.
  // Keep the forward foot clear of the cream edge when the tile shrinks.
  CGContextSaveGState(g);
  CGContextTranslateCTM(g, ox-224, oy-270);
  C(BLACK, .63);
  for (double x : {124., 159., 194., 229., 264., 299.}) line(x,304,x+23,304,3.7);
  line(94,365,354,365,3.7);
  C(BLACK);
  disc(214,157,16.6);
  // Forearm, flared cuff and trailing arm.
  poly({{218,172},{205,173},{194,187},{177,213},{165,228},{150,237},{151,246},
        {158,247},{178,237},{190,228},{203,213},{216,194}});
  poly({{218,173},{235,178},{248,187},{263,205},{271,219},{278,240},
        {278,254},{265,256},{260,245},{255,226},{244,211},{239,212},{239,187}});
  // Separate shoes below the thobe.
  poly({{186,311},{201,322},{190,350},{183,355},{159,346},{154,340},
        {161,338},{177,340}});
  poly({{261,301},{278,316},{290,331},{290,337},{277,354},{269,355},
        {269,348},{274,335},{254,320}});
  // Soft folds about the waist, sloping shoulder, asymmetric swinging hem.
  poly({{209,166},{222,166},{225,176},{238,181},{248,202},{243,212},
        {245,236},{251,261},{261,285},{276,305},{280,318},{267,325},
        {249,329},{222,331},{194,330},{174,327},{171,320},{181,297},
        {194,272},{203,253},{206,239},{204,222},{198,211},{198,191},
        {205,178}});
  CGContextRestoreGState(g);
}
static void arrowHead(double x, double y, double dx, double dy, double len, double wid) {   // tip at x,y pointing along (dx,dy)
  double nx = -dy, ny = dx;
  poly({{x, y}, {x - dx * len + nx * wid, y - dy * len + ny * wid}, {x - dx * len - nx * wid, y - dy * len - ny * wid}});
}
static void tilePed(int T) { triangleSign(T); pedestrian(T / 2.0, 270); }
static void tileCross(int T) {
  triangleSign(T); C(BLACK); rect(T / 2.0 - 12, 150, 24, 215); rect(T / 2.0 - 100, 262, 200, 24);
}
static void tileRound(int T) {
  triangleSign(T); C(BLACK);
  double cx = T / 2.0, cy = 276, r = 66;
  for (int k = 0; k < 3; k++) {
    double t0 = (90 + 120 * k + 12) * M_PI / 180, t1 = t0 + 78 * M_PI / 180;
    CGContextSetLineWidth(g, 17); CGContextSetLineCap(g, kCGLineCapButt); CGContextBeginPath(g);
    for (int s = 0; s <= 24; s++) { double t = t0 + (t1 - t0) * s / 24; double x = cx + r * cos(t), y = cy - r * sin(t); if (!s) CGContextMoveToPoint(g, x, y); else CGContextAddLineToPoint(g, x, y); }
    CGContextStrokePath(g);
    double ex = cx + r * cos(t1), ey = cy - r * sin(t1), dx = -sin(t1), dy = -cos(t1);
    arrowHead(ex + dx * 22, ey + dy * 22, dx, dy, 30, 20);
  }
}
static void tileHump(int T) {
  triangleSign(T); C(BLACK);
  CGContextBeginPath(g); CGContextMoveToPoint(g, T / 2.0 - 100, 322); CGContextAddCurveToPoint(g, T / 2.0 - 70, 220, T / 2.0 + 70, 220, T / 2.0 + 100, 322); CGContextClosePath(g); CGContextFillPath(g);
  rect(T / 2.0 - 112, 322, 224, 16);
}
static void tileSpeed(const Row& r) {
  int T = r.w; C(RED); rect(0, 0, T, T);
  C(WHITE); disc(T / 2.0, T / 2.0, T * 0.355);
  C(BLACK); drawText(r.en, LATIN, r.en.size() > 2 ? T * 0.30 : T * 0.40, T / 2.0, T / 2.0, T * 0.52);
}
static void tileStop(const Row& r) {
  int T = r.w; C(RED); rect(0, 0, T, T);
  auto oct = [&](double R) { std::vector<CGPoint> p; for (int k = 0; k < 8; k++) { double t = (22.5 + 45 * k) * M_PI / 180; p.push_back({T / 2.0 + R * cos(t), T / 2.0 + R * sin(t)}); } return p; };
  C(WHITE); poly(oct(T * 0.5)); C(RED); poly(oct(T * 0.5 * 0.925));
  C(WHITE); drawText(r.ar, ARAB, T * 0.30, T / 2.0, T * 0.36, T * 0.46); drawText(r.en, LATIN, T * 0.2, T / 2.0, T * 0.63, T * 0.66);
}
static void tileArrow(const Row& r) {
  int T = r.w; C(BLUE); rect(0, 0, T, T); C(WHITE); disc(T / 2.0, T / 2.0, T * 0.5 - 8); C(BLUE); disc(T / 2.0, T / 2.0, T * 0.5 - 20);
  C(WHITE); double s = r.opt == "left" ? -1 : 1;
  line(T / 2.0 - s * 48, T / 2.0 + 56, T / 2.0 - s * 48, T / 2.0 - 8, 24);
  line(T / 2.0 - s * 48, T / 2.0 - 8, T / 2.0 + s * 12, T / 2.0 - 8, 24);
  arrowHead(T / 2.0 + s * 66, T / 2.0 - 8, s, 0, 52, 42);
}
static void tileBus(const Row& r) {
  int W = r.w, H = r.h; C(BLUE); rect(0, 0, W, H); C(WHITE); rect(10, 10, W - 20, H - 20); C(BLUE); rect(16, 16, W - 32, H - 32);
  C(WHITE); CGContextFillRect(g, CGRectMake(24, 28, 120, 80)); C(BLUE); rect(32, 38, 30, 32); rect(70, 38, 30, 32); rect(108, 38, 28, 32);
  C(WHITE); disc(52, 118, 11); disc(118, 118, 11);
  C(WHITE); drawText(r.en, LATIN, 52, W * 0.68, H * 0.30, W * 0.44); drawText(r.ar, ARAB, 54, W * 0.5, H * 0.72, W * 0.8);
}
static void tileFlag(const Row& r) {
  int W = r.w, H = r.h; C(MAROON); rect(0, 0, W, H);
  double x0 = W * 0.30, tooth = H / 9.0, depth = W * 0.085;
  C(WHITE); std::vector<CGPoint> p{{0, 0}, {x0, 0}};
  for (int k = 0; k < 9; k++) { p.push_back({x0 + depth, tooth * (k + 0.5)}); p.push_back({x0, tooth * (k + 1)}); }
  p.push_back({0, (double)H}); poly(p);
}
static void tileGo(const Row& r) {   // Retain the original GO panel and its atlas rectangle.
  int T = r.w; const double GREEN[3] = {0.0, 0.50, 0.24};
  C(GREEN); rect(0, 0, T, T); C(WHITE); disc(T / 2.0, T / 2.0, T * 0.5 - 6); C(GREEN); disc(T / 2.0, T / 2.0, T * 0.5 - 20);
  C(WHITE); drawText(r.ar, ARAB, T * 0.27, T / 2.0, T * 0.36, T * 0.52); drawText(r.en, LATIN, T * 0.24, T / 2.0, T * 0.64, T * 0.56);
}
// Marina Quartier, W_2081. The centre band sits inside a deep, white
// framed board. Set the two independent runs by ink width as on the plate.
static void tileMarina(const Row& r) {
  C(WHITE); rect(0,0,r.w,r.h);
  col(.065,.084,.077);
  CGContextSaveGState(g);
  CGContextTranslateCTM(g,r.w*.5,0);
  CGContextScaleCTM(g,1.29,1);
  drawText(r.ar,"KufiStandardGK",54,0,32,244,41);
  CGContextRestoreGState(g);
  drawText(r.en,LATIN,40,r.w*.5,80,314,34);
}
static void tileNotice(const Row& r) {
  C(WHITE); rect(0,0,r.w,r.h);
  C(RED); disc(21,17,11); C(WHITE); disc(21,17,9);
  C(BLACK); disc(21,11,2); line(21,14,21,20,3);
  line(21,19,17,24,2); line(21,19,24,24,2); line(17,17,24,15,2);
  C(RED); line(14,10,28,24,2); rect(7,30,29,16);
  C(BLACK); poly({{58,5},{70,27},{46,27}});
  col(.99,.86,.09); poly({{58,9},{67,25},{49,25}}); rect(44,30,29,16);
  C(BLACK); poly({{58,12},{61,12},{58,17},{61,17},{56,24},{57,19},{55,19}});
  C(RED); disc(21,64,11); C(BLUE); disc(21,64,9);
  C(RED); line(14,57,28,71,2); line(14,71,28,57,2); rect(44,53,29,35);
  C(WHITE); drawText(r.en,LATIN,13,58,78,24);
  for (int i=0;i<3;++i) {
    C(WHITE); rect(10,33+4*i,23-2*i,1); rect(47,57+4*i,23-2*i,1);
    C(BLACK); rect(47,33+4*i,23-2*i,1); rect(10,79+4*i,23-2*i,1);
  }
  col(.43,.49,.42); rect(6,98,68,3);
}
// Keep fine concentric grille wires in the mip chain. The casing, inlet
// louvres, rim and service pipework are separate solids in SignsModels.
static void tileFan(const Row& r) {
  col(.63,.64,.61); rect(0,0,r.w,r.h);
  CGContextTranslateCTM(g,54,54);
  col(.15,.16,.16); disc(0,0,49);
  for (int i=0;i<5;++i) {
    col(.35,.36,.35);
    CGContextBeginPath(g); CGContextMoveToPoint(g,2,5);
    CGContextAddCurveToPoint(g,28,4,45,11,45,2);
    CGContextAddCurveToPoint(g,41,-23,25,-30,6,-3); CGContextFillPath(g);
    CGContextRotateCTM(g,M_PI*2/5);
  }
  col(.59,.60,.59);
  CGContextSetLineWidth(g,1.4);
  for (int d=13;d<50;d+=5) CGContextStrokeEllipseInRect(g,CGRectMake(-d,-d,2*d,2*d));
  for (int i=0;i<8;++i) {
    line(0,0,48,0,1.35); CGContextRotateCTM(g,M_PI/4);
  }
  col(.71,.72,.69); disc(0,0,10); col(.43,.44,.43); disc(0,0,6);
}
static void tileStripe(const Row& r) {
  C(WHITE); rect(0,0,r.w,r.h);
  // One reflective repeat along a white boom, mirrored on the other half.
  col(.74,.055,.085); poly({{41,0},{76,0},{25,96},{-10,96}});
  poly({{99,28},{202,28},{181,68},{78,68}});
  C(WHITE); poly({{128,39},{169,39},{161,56},{120,56}});
}
// Teatro car park portal boards (#22, Q_8494, Q_8507). Teal oblong with a
// slight corner radius, Arabic over condensed capitals, a split arrowhead at
// the right and a yellow clearance strip with black hatching along the foot.
static void roundRect(double x, double y, double w, double h, double rad) {
  CGPathRef p = CGPathCreateWithRoundedRect(CGRectMake(x, y, w, h), rad, rad, nullptr);
  CGContextAddPath(g, p); CGContextFillPath(g); CGPathRelease(p);
}
static void hatch(double x0, double x1, double y, double h) {
  CGContextSaveGState(g);
  CGContextClipToRect(g, CGRectMake(x0, y, x1 - x0, h));
  C(BLACK);
  for (double x = x0 - h; x < x1 + h; x += 13) poly({{x, y + h}, {x + 6, y + h}, {x + 6 + h, y}, {x + h, y}});
  CGContextRestoreGState(g);
}
static void tileTeatro(const Row& r) {
  const double W = r.w, H = r.h, FOOT = 13;
  col(.05, .26, .20); rect(0, 0, W, H);                       // box edge behind the rounded corners
  col(.07, .52, .42); roundRect(1, 1, W - 2, H - 2, 7);
  // Clearance strip: dark yellow with hatched blocks, clipped to the rounded foot.
  CGContextSaveGState(g);
  CGPathRef clip = CGPathCreateWithRoundedRect(CGRectMake(1, 1, W - 2, H - 2), 7, 7, nullptr);
  CGContextAddPath(g, clip); CGContextClip(g); CGPathRelease(clip);
  double fy = H - 1 - FOOT;
  col(.86, .69, .07); rect(0, fy, W, FOOT + 1);
  if (r.opt == "parking") { hatch(0, W * .08, fy + 2, FOOT - 4); hatch(W * .62, W * .93, fy + 2, FOOT - 4); }
  else hatch(W * .60, W * .93, fy + 2, FOOT - 4);
  col(.04, .30, .23); rect(0, fy - 1.5, W, 1.5);
  CGContextRestoreGState(g);
  // Split arrowhead: two white halves either side of a thin seam.
  double ax = W - 40, top = 13, base = fy - 13, half = 23;
  C(WHITE); poly({{ax, top}, {ax - half, base}, {ax - 1.6, base - 7}, {ax - 1.6, top + 9}});
  col(.88, .89, .88); poly({{ax, top}, {ax + half, base}, {ax + 1.6, base - 7}, {ax + 1.6, top + 9}});
  // Lettering, centred over one another in the field left of the arrow.
  double tx = (14 + (W - 80)) / 2.0, tw = W - 80 - 24;
  C(WHITE);
  drawText(r.ar, ARAB, 40, tx, 31, tw, 33);
  drawText(r.en, "HelveticaNeue-CondensedBold", 26, tx, 67, tw, 19);
}
// Cobalt down-arrow plaque above the PARKING ENTRANCE board. Its tiny
// lettering is unreadable in the references, so the lower field stays plain.
static void tilePlaque(const Row& r) {
  const double W = r.w, H = r.h;
  col(.02, .30, .70); rect(0, 0, W, H);
  C(WHITE);
  CGContextSetLineWidth(g, 2.6);
  CGPathRef p = CGPathCreateWithRoundedRect(CGRectMake(6, 6, W - 12, H - 12), 5, 5, nullptr);
  CGContextAddPath(g, p); CGContextStrokePath(g); CGPathRelease(p);
  double cx = W / 2.0;
  CGContextSetLineCap(g, kCGLineCapButt); CGContextSetLineWidth(g, 10);
  CGContextBeginPath(g); CGContextMoveToPoint(g, cx, 17); CGContextAddLineToPoint(g, cx, 56); CGContextStrokePath(g);
  arrowHead(cx, 78, 0, 1, 26, 17);
}
static void tileBlade(const Row& r) {
  int W = r.w, H = r.h; C(BLUE); rect(0, 0, W, H); C(WHITE); rect(7, 7, W - 14, H - 14); C(BLUE); rect(11, 11, W - 22, H - 22);
  C(WHITE); drawText(r.ar, ARAB, 46, W / 2.0, H * 0.31, W - 56); drawText(r.en, LATIN, 38, W / 2.0, H * 0.72, W - 56);
}
// Surveyed Pearl Boulevard entry portal (Q_12720 to Q_12728). Each print is drawn in local units at its physical aspect
// (left 5.5 x 3.4 m, right 3.8 x 3.5 m; 992 units wide) and squeezed into its 992 x 272 tile by the CTM, so the mesh's
// stretch back to those sizes gives undistorted lettering. Lines come from r.en / r.ar split on '|'.
static void rrect(double x, double y, double w, double h, double rad, bool stroke, double lw);
static std::vector<std::string> bars(const std::string& s) {
  std::vector<std::string> v; std::stringstream ss(s); for (std::string t; std::getline(ss, t, '|');) v.push_back(t); v.resize(3); return v;
}
static void textAt(const std::string& s, const char* font, double size, double x, double cy, double maxW, double maxH, int align) {
  if (!align) { drawText(s, font, size, x, cy, maxW, maxH); return; }   // align -1: ink starts at x, +1: ink ends at x
  CFStringRef cs = CFStringCreateWithBytes(nullptr, (const UInt8*)s.data(), s.size(), kCFStringEncodingUTF8, false);
  CFStringRef fn = CFStringCreateWithCString(nullptr, font, kCFStringEncodingUTF8); CTFontRef f = CTFontCreateWithName(fn, size, nullptr);
  CFStringRef k[1] = {kCTFontAttributeName}; CFTypeRef v[1] = {f};
  CFDictionaryRef d = CFDictionaryCreate(nullptr, (const void**)k, (const void**)v, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  CFAttributedStringRef as = CFAttributedStringCreate(nullptr, cs, d); CTLineRef ln = CTLineCreateWithAttributedString(as);
  CGContextSetTextMatrix(g, CGAffineTransformIdentity); CGRect b = CTLineGetImageBounds(ln, g);
  CFRelease(ln); CFRelease(as); CFRelease(d); CFRelease(f); CFRelease(fn); CFRelease(cs);
  double w = b.size.width * std::min({1.0, maxW / b.size.width, maxH / b.size.height});
  drawText(s, font, size, x - align * w / 2, cy, maxW, maxH);
}
static void downArrow(double cx, double top) { rect(cx - 27, top, 54, 24); poly({{cx - 58, top + 24}, {cx + 58, top + 24}, {cx, top + 78}}); }
static void tileGantryTab(const Row& r) {   // Qanat Quartier tab over the Viva Bahriya / Medina Centrale board, two down arrows
  const double W = 992, H = W * 3.4 / 5.5; auto en = bars(r.en), ar = bars(r.ar);
  CGContextScaleCTM(g, r.w / W, r.h / H);
  col(.23, .16, .11); rect(0, 0, W, H);                                        // muted backing right of the tab
  C(WHITE); rrect(14, 0, 530, 236, 12, false, 0); C(BROWN); rrect(23, 9, 512, 218, 7, false, 0);
  C(WHITE); textAt(ar[0], ARAB, 66, 279, 82, 430, 66, 0); textAt(en[0], LATIN, 54, 279, 172, 470, 52, 0);
  rrect(0, 226, W, H - 226, 12, false, 0); C(BROWN); rrect(9, 235, W - 18, H - 244, 7, false, 0);
  C(WHITE); textAt(ar[1], ARAB, 66, 262, 320, 420, 66, 0); textAt(ar[2], ARAB, 66, 736, 320, 430, 66, 0);
  textAt(en[1], LATIN, 50, 262, 413, 430, 56, 0); textAt(en[2], LATIN, 50, 736, 413, 470, 56, 0);
  rect(9, 470, W - 18, 7); downArrow(179, 502); downArrow(784, 502);
}
static void tileGantryExit(const Row& r) {   // Porto Arabia / Gewan Island over the white EXIT band with its up-right arrow
  const double W = 992, H = W * 3.5 / 3.8; auto en = bars(r.en), ar = bars(r.ar);
  CGContextScaleCTM(g, r.w / W, r.h / H);
  C(WHITE); rect(0, 0, W, H); C(BROWN); rrect(11, 11, W - 22, H - 22, 9, false, 0);
  C(WHITE); textAt(ar[0], ARAB, 96, 944, 128, 800, 96, 1); textAt(ar[1], ARAB, 96, 944, 280, 800, 96, 1);
  textAt(en[0], LATIN, 76, 44, 428, 880, 72, -1); textAt(en[1], LATIN, 76, 44, 518, 880, 72, -1);
  rect(20, 566, W - 40, H - 586);
  C(BLACK); textAt(ar[2], ARAB, 92, 318, 672, 330, 92, 0); textAt(en[2], LATIN, 64, 318, 806, 260, 50, 0);
  poly({{603, 797}, {629, 823}, {786, 666}, {760, 640}}); arrowHead(824, 598, .7071, -.7071, 92, 56);   // square-cut shaft, 37 units wide
}
static void tileGantry(const Row& r) {
  if (r.opt == "tab") { tileGantryTab(r); return; }
  if (r.opt == "exit") { tileGantryExit(r); return; }
  int W = r.w, H = r.h; C(BROWN); rect(0, 0, W, H); C(WHITE); rect(10, 10, W - 20, H - 20); C(BROWN); rect(17, 17, W - 34, H - 34);
  C(WHITE);
  // pearl pictogram: ring with a lit pearl, standing on two waves
  double pc = H / 2.0 - 14;
  disc(108, pc, 52);
  C(BROWN); disc(92, pc - 18, 10); C(WHITE);
  line(52, pc + 90, 82, pc + 78, 8); line(82, pc + 78, 112, pc + 90, 8); line(112, pc + 90, 142, pc + 78, 8); line(142, pc + 78, 168, pc + 90, 8);
  double tx = 190 + (W - 190 - 140) / 2.0, tw = W - 190 - 140 - 20;
  drawText(r.ar, ARAB, 90, tx, H * 0.31, tw); drawText(r.en, LATIN, 72, tx, H * 0.70, tw);
  double ax = W - 78, ay = H / 2.0;
  if (r.opt == "up") { line(ax, ay + 70, ax, ay - 14, 24); arrowHead(ax, ay - 74, 0, -1, 64, 46); }
  else if (r.opt == "left") { line(ax + 60, ay, ax - 14, ay, 24); arrowHead(ax - 74, ay, -1, 0, 64, 46); }
  else { line(ax - 60, ay, ax + 14, ay, 24); arrowHead(ax + 74, ay, 1, 0, 64, 46); }
}

// The short hanging name and the full fascia share one signwriter's mark.
// Colours are sRGB. A pale enamel carries dark type even in full sun.
struct Livery { const char* mark; const char* latin; unsigned field, ink, metal; };
static constexpr Livery shops[] = {
  {"wheat",  "Baskerville-SemiBold",    0x592630, 0xffedc7, 0xeeb866},
  {"sail",   "AvenirNext-DemiBold",     0x142939, 0xf9ecd6, 0xeabc77},
  {"flacon", "Optima-Bold",             0x231c28, 0xffdfa3, 0xd9a868},
  {"pot",    "Baskerville-SemiBold",    0x103e38, 0xffebbb, 0xe5b572},
  {"flower", "Georgia-BoldItalic",      0xf4ddcf, 0x562037, 0x984756},
  {"silk",   "Baskerville-SemiBold",    0x453040, 0xfdebd8, 0xdca098},
  {"shell",  "Optima-Bold",             0xf5ebd5, 0x12414a, 0x95713a},
  {"book",   "Palatino-Bold",           0x273a35, 0xffedc2, 0xe9b56d},
  {"fish",   "AvenirNext-DemiBold",     0x124758, 0xfff4db, 0xa0ded8},
  {"almond", "Baskerville-SemiBoldItalic", 0xf8eacd, 0x713336, 0xb1743c},
  {"bean",   "AvenirNext-Bold",         0x32201c, 0xffe1ae, 0xedaa6d},
  {"oven",   "Georgia-Bold",            0xf2dfb9, 0x63321d, 0xa95029}
};
static void ink(unsigned rgb, double a=1) {
  col((rgb>>16)/255., ((rgb>>8)&255)/255., (rgb&255)/255., a);
}

// Draw each mark about (0,0) inside a 200 px square in top-down coordinates.
static void petal(double x, double y, double angle, double w, double h) {
  CGContextSaveGState(g);
  CGContextTranslateCTM(g,x,y);
  CGContextRotateCTM(g,angle);
  CGContextBeginPath(g);
  CGContextMoveToPoint(g,0,0);
  CGContextAddCurveToPoint(g,-w,-h*.3,-w*.6,-h*.7,0,-h);
  CGContextAddCurveToPoint(g,w*.6,-h*.7,w,-h*.3,0,0);
  CGContextFillPath(g);
  CGContextRestoreGState(g);
}
static void shopMark(const Livery& s) {
  std::string m=s.mark;
  ink(s.metal);
  if (m=="wheat") {
    line(0,-30,0,87,9);
    petal(0,-40,0,23,57);
    for (int side:{-1,1}) for (int j=0;j<3;j++)
      petal(side*8,-4+j*37,side*.9,19,58);
  } else if (m=="sail") {
    poly({{-77,34},{61,34},{91,18},{62,61},{-53,61}});
    poly({{-69,21},{-5,-90},{-5,21}});
    ink(s.ink);
    poly({{5,-67},{65,11},{5,21},{17,-14}});
    line(-42,80,46,80,7);
  } else if (m=="flacon") {
    poly({{-29,-90},{29,-90},{19,-64},{-19,-64}});
    rect(-16,-55,32,18);
    poly({{-18,-30},{18,-30},{62,4},{62,62},{39,88},{-39,88},{-62,62},{-62,4}});
    ink(s.field);
    poly({{0,-15},{48,16},{48,55},{30,73},{-30,73},{-48,55},{-48,16}});
    ink(s.ink);
    poly({{0,2},{15,31},{0,60},{-15,31}});
  } else if (m=="pot") {
    // Dallah with a curved handle, beaked spout and pear-shaped body.
    CGContextSetLineWidth(g,12);
    CGContextStrokeEllipseInRect(g,CGRectMake(24,-28,58,85));
    poly({{-18,-43},{-65,-34},{-91,-56},{-65,0},{-22,22}});
    disc(0,35,47);
    rect(-28,-43,56,65);
    rect(-42,76,84,11);
    poly({{-45,-51},{0,-83},{45,-51}});
    disc(0,-88,10);
    ink(s.field); rect(-30,-24,60,8);
    line(-35,48,35,48,7);
  } else if (m=="flower") {
    for (int j=0;j<8;j++) {
      double a=M_PI*j/4;
      petal(24*sin(a),-24*cos(a),a,24,71);
    }
    ink(s.ink); disc(0,0,15);
  } else if (m=="silk") {
    for (int j=-1;j<=1;j++) {
      double x=j*43.;
      CGContextBeginPath(g); CGContextMoveToPoint(g,x-22,89);
      CGContextAddCurveToPoint(g,x-77,5,x+58,-24,x+18,-90);
      CGContextAddCurveToPoint(g,x+92,-24,x-36,18,x-22,89);
      CGContextFillPath(g);
    }
  } else if (m=="shell") {
    for (int j=-3;j<=3;j++) {
      double a=.325*j;
      petal(40*sin(a),60-40*cos(a),a,14,100-6*std::abs(j));
    }
    ink(s.ink); disc(0,60,24);
  } else if (m=="book") {
    for (double d:{-1.,1.}) {
      poly({{d*6,-42},{d*69,-68},{d*69,37},{d*6,65}});
      line(d*17,78,d*87,48,8); line(d*87,48,d*87,-41,8);
      ink(s.field);
      for (int j=0;j<3;j++) line(d*21,j*21-24,d*54,j*21-38,6);
      ink(s.metal);
    }
  } else if (m=="fish") {
    petal(-57,0,M_PI/2,82,149);
    poly({{-88,-49},{-44,0},{-88,49}});
    ink(s.field); disc(52,-5,8);
    line(22,-42,10,0,8); line(10,0,22,42,8);
    ink(s.ink);
    line(-42,70,0,62,7); line(0,62,42,70,7);
  } else if (m=="almond") {
    petal(0,88,0,36,145);
    for (double d:{-1.,1.}) petal(d*24,87,d*.51,25,111);
    ink(s.ink); disc(0,-80,12);
  } else if (m=="bean") {
    CGContextSaveGState(g); CGContextRotateCTM(g,.48);
    CGContextFillEllipseInRect(g,CGRectMake(-62,-86,124,172));
    ink(s.field); CGContextSetLineWidth(g,12); CGContextBeginPath(g);
    CGContextMoveToPoint(g,-6,-86); CGContextAddCurveToPoint(g,-60,-24,58,25,6,86);
    CGContextStrokePath(g); CGContextRestoreGState(g);
  } else if (m=="oven") {
    disc(0,19,84); rect(-84,19,168,38);
    ink(s.field); disc(0,20,59); rect(-59,20,118,65); rect(-90,57,180,47);
    ink(s.metal); rect(-92,68,184,13);
    petal(-23,43,.56,22,70); petal(7,43,.63,16,41);
  }
}
static void shopTile(const Row& r) {
  const auto* s=std::find_if(std::begin(shops),std::end(shops),[&](auto& l){ return r.opt==l.mark; });
  if (s==std::end(shops) || r.ar.empty() || r.en.empty()) {
    std::fprintf(stderr,"bad shop panel %s\n",r.name.c_str()); std::exit(3);
  }
  ink(s->field); rect(0,0,r.w,r.h);
  double x=r.w*.5, y=r.h*.5;
  bool round=r.kind=="enamel";
  ink(s->metal);
  if (round) {
    CGContextSetLineWidth(g,9);
    CGContextStrokeEllipseInRect(g,CGRectMake(29,29,r.w-58,r.h-58));
    for (int side:{-1,1}) disc(x+side*239,y,10);
  } else if (r.opt=="wheat" || r.opt=="pot" || r.opt=="book" || r.opt=="oven") {
    // Cut ends of the rules short of the real brass moulding.
    for (double v:{28.,r.h-28.}) {
      line(54,v,r.w-54,v,5);
      for (double u:{32.,r.w-32.}) poly({{u-10,v},{u,v-9},{u+10,v},{u,v+9}});
    }
  } else if (r.opt=="almond" || r.opt=="flower") {
    // Small corner fans on the two pale pastry and flower signs.
    for (double u:{42.,r.w-42.}) for (double v:{36.,r.h-36.}) {
      double dx=u<x ? 1 : -1, dy=v<y ? 1 : -1;
      line(u,v+dy*64,u,v,6); line(u,v,u+dx*96,v,6);
      disc(u+dx*25,v+dy*24,9);
    }
  }
  CGContextSaveGState(g);
  CGContextTranslateCTM(g,x,y);
  shopMark(*s);
  CGContextRestoreGState(g);
  ink(s->ink);
  if (round) {
    drawText(r.ar,ARAB,126,x,y-162,355,108);
    drawText(r.en,s->latin,105,x,y+161,365,95);
  } else {
    if (r.opt=="sail" || r.opt=="flacon") {
      auto space=r.en.find(' ');
      drawText(r.en.substr(0,space),s->latin,180,x*.48,y-41,741,131);
      drawText(r.en.substr(space+1),"AvenirNext-DemiBold",76,x*.48,y+89,677,56);
    } else {
      drawText(r.en,s->latin,155,x*.48,y,782,153);
    }
    drawText(r.ar,ARAB,182,x*1.52,y,781,174);
  }
}

// Street 100, Beach Centrale (Q_9102 to Q_9114): the cream bilingual No Parking panel and the white tow
// plaque under the blue no-parking disc. Drawn, not traced. The lower legend is set soft and small, as it
// reads in the frames: a reconstructed bilingual caption (the frames resolve only its line shapes, not its words).
static void towFrame(double W, double H, double r, double g0, double b) {
  col(.07, .07, .075); rect(0, 0, W, H);
  CGPathRef p = CGPathCreateWithRoundedRect(CGRectMake(3, 3, W - 6, H - 6), 5, 5, nullptr);
  col(r, g0, b); CGContextAddPath(g, p); CGContextFillPath(g); CGPathRelease(p);
  col(.10, .10, .11); CGContextSetLineWidth(g, 1.6);
  CGPathRef q = CGPathCreateWithRoundedRect(CGRectMake(6.5, 6.5, W - 13, H - 13), 3.5, 3.5, nullptr);
  CGContextAddPath(g, q); CGContextStrokePath(g); CGPathRelease(q);
}
static void tileNoParking(const Row& r) {
  const double W = r.w, H = r.h;
  towFrame(W, H, .93, .90, .80);
  col(.06, .06, .07);
  drawText(r.ar, ARAB, 40, W / 2, H * .37, W - 34, H * .40);
  drawText(r.en, "HelveticaNeue-Medium", 22, W / 2, H * .72, W - 64, H * .19);
}
static void towWheel(double x, double y, double rad) {
  col(.10, .10, .11); disc(x, y, rad); col(.96, .96, .94); disc(x, y, rad * .38);
}
// Floresta circle approach sign (docs/FashtPanel.md): the legend lines are white CoreText runs on slabs whose
// background follows the panel's vertical cobalt gradient, so a slab laid over the untextured panel disappears.
// Keep FG, FD and FPAD equal to fashtpanel::kGrad, kLegendPxPerM and kLegendPad in src/FashtPanel.hpp.
static const double FG[][4] = {{0.60, .040, .160, .460}, {2.20, .055, .210, .560}, {3.80, .095, .290, .650}, {4.60, .150, .370, .720}, {5.30, .210, .440, .780}};
static const double FD = 196, FPAD = 6, FROW = 25;
static void fashtGrad(double y, double out[3]) {
  const int n = sizeof(FG) / sizeof(FG[0]);
  if (y <= FG[0][0]) { for (int c = 0; c < 3; c++) out[c] = FG[0][c + 1]; return; }
  for (int i = 1; i < n; i++) if (y <= FG[i][0]) {
    double t = (y - FG[i - 1][0]) / (FG[i][0] - FG[i - 1][0]);
    for (int c = 0; c < 3; c++) out[c] = FG[i - 1][c + 1] + (FG[i][c + 1] - FG[i - 1][c + 1]) * t;
    return;
  }
  for (int c = 0; c < 3; c++) out[c] = FG[n - 1][c + 1];
}
static const char* fashtFont(const Row& r) { return r.ar.empty() ? LATIN : ARAB; }
static double fashtSize(const Row& r) { return r.ar.empty() ? (r.kind == "fashttitle" ? 17.0 : 22.5) : (r.kind == "fashttitle" ? 19.0 : 24.0); }
static double advance(const std::string& utf8, const char* font, double size) {
  CFStringRef s = CFStringCreateWithBytes(nullptr, (const UInt8*)utf8.data(), utf8.size(), kCFStringEncodingUTF8, false);
  CFStringRef fn = CFStringCreateWithCString(nullptr, font, kCFStringEncodingUTF8);
  CTFontRef f = CTFontCreateWithName(fn, size, nullptr);
  CFStringRef keys[1] = {kCTFontAttributeName}; CFTypeRef vals[1] = {f};
  CFDictionaryRef d = CFDictionaryCreate(nullptr, (const void**)keys, (const void**)vals, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  CFAttributedStringRef as = CFAttributedStringCreate(nullptr, s, d);
  CTLineRef line = CTLineCreateWithAttributedString(as);
  double w = CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr);
  CFRelease(line); CFRelease(as); CFRelease(d); CFRelease(f); CFRelease(fn); CFRelease(s);
  return w;
}
// One legend line, drawn in sheet pixels at (r.x, r.y): gradient rows then the white run, ink centred in the slab.
static void fashtLine(const Row& r) {
  for (int j = 0; j < r.h; j++) {
    double c[3]; fashtGrad(r.yc + (r.h / 2.0 - (j + .5)) / FD, c);
    col(c[0], c[1], c[2]); rect(r.x, r.y + j, r.w, 1);
  }
  C(WHITE);
  drawText(r.ar.empty() ? r.en : r.ar, fashtFont(r), fashtSize(r), r.x + r.w / 2.0, r.y + r.h / 2.0, r.w, r.h - 4);
}
static void tileTowPlaque(const Row& r) {
  const double W = r.w, H = r.h;
  towFrame(W, H, .955, .955, .94);
  // Tow truck facing left, its boom lifting the front of a car behind it.
  CGContextSaveGState(g);
  CGContextTranslateCTM(g, W / 2 - 66, 13);
  const double R = .80, G = .09, Bl = .12;
  col(R, G, Bl);
  poly({{2, 26}, {2, 15}, {6, 8}, {13, 6}, {22, 6}, {22, 26}});                  // cab
  col(.96, .96, .94); poly({{7, 15}, {9, 10}, {18, 10}, {18, 15}});              // cab window
  col(R, G, Bl);
  poly({{22, 14}, {64, 14}, {64, 26}, {22, 26}});                                // bed
  poly({{40, 14}, {44, 14}, {72, 4}, {74, 7}});                                  // boom
  CGContextSetLineWidth(g, 1.6); CGContextBeginPath(g); CGContextMoveToPoint(g, 73, 6); CGContextAddLineToPoint(g, 75, 13); CGContextStrokePath(g);
  // the towed car, nose up on the hook, tail down to the right
  poly({{72, 12}, {80, 9}, {88, 3}, {104, 6}, {116, 13}, {128, 18}, {129, 25}, {74, 18}});
  col(.96, .96, .94); poly({{86, 7}, {90, 5}, {102, 7}, {108, 12}, {86, 10}});
  towWheel(13, 26, 5); towWheel(50, 26, 5); towWheel(84, 18.5, 4.5); towWheel(118, 23.5, 4.5);
  CGContextRestoreGState(g);
  // Soft legend: Arabic over English, two outward arrows at the foot.
  auto soft = [&](const std::string& s, const char* font, double size, double cy, double maxW, double maxH) {
    col(.12, .12, .14, .40); drawText(s, font, size, W / 2 + .6, cy + .4, maxW, maxH);
    col(.12, .12, .14, .80); drawText(s, font, size, W / 2, cy, maxW, maxH);
  };
  // r.ar holds the two Arabic lines split by '|': No Parking over Tow Away Zone, matching r.en over r.opt.
  const size_t bar = r.ar.find('|');
  soft(r.ar.substr(0, bar), ARAB, 15, 51, W - 44, 12);
  soft(bar == std::string::npos ? std::string() : r.ar.substr(bar + 1), ARAB, 13, 64, W - 60, 11);
  soft(r.en, "HelveticaNeue-Bold", 12, 79, W - 52, 9.5);
  soft(r.opt, "HelveticaNeue-Bold", 12, 92, W - 54, 9.5);
  col(.10, .10, .11);
  CGContextSetLineCap(g, kCGLineCapButt); CGContextSetLineWidth(g, 2.2);
  for (int s : {-1, 1}) {
    double x0 = W / 2 + s * 18, x1 = W / 2 + s * 52, y = H - 16;
    CGContextBeginPath(g); CGContextMoveToPoint(g, x0, y); CGContextAddLineToPoint(g, x1 - s * 5, y); CGContextStrokePath(g);
    poly({{x1, y}, {x1 - s * 7, y - 3.6}, {x1 - s * 7, y + 3.6}});
  }
}

// Al Safliya Street entrance arch (Q_12739, Q_12741): the pale crest on the orange arch in front of the UDC towers. Drawn, not
// traced. The mesh cuts the convex top, so the corner triangles above y = 24 at the edges carry only the ground colour.
static void tilePearlCrest(const Row& r) {
  const double W = r.w, H = r.h, cx = W / 2;
  col(.935, .935, .92); rect(0, 0, W, H);
  col(.80, .80, .79); rect(0, H - 3, W, 3);                     // shadowed lower lip
  CGContextSetLineCap(g, kCGLineCapRound);
  auto wave = [&](double y, double lw) {                         // tapering swell, rising to the right
    CGContextSetLineWidth(g, lw); CGContextBeginPath(g); CGContextMoveToPoint(g, cx - 19, y - 1.5);
    CGContextAddCurveToPoint(g, cx - 8, y + 2.5, cx + 7, y + 2.5, cx + 18, y - 3); CGContextStrokePath(g); };
  col(.08, .30, .62); wave(17.5, 2.2); col(.16, .60, .70); wave(21, 1.8);
  col(.62, .56, .36); disc(cx, 10, 4.6);                         // the pearl, gold, in a blue swirl
  col(.08, .30, .62); CGContextSetLineWidth(g, 1.5);
  CGContextAddArc(g, cx, 10, 6.4, M_PI * .05, M_PI * .95, 0); CGContextStrokePath(g);
  col(.14, .14, .16);
  CGContextSaveGState(g); CGContextTranslateCTM(g, cx, 0); CGContextScaleCTM(g, 1.6, 1);   // the logotype is wide and low
  drawText("اللؤلؤة", "GeezaPro", 19, 0, 32.5, 50, 13.5); CGContextRestoreGState(g);
  drawText("THE PEARL", "Optima-Bold", 14, cx, 48, 100, 10, 1.6);
  drawText("QATAR", "Optima-Bold", 7, cx - 10, 62, 40, 5.2, 1.6);
  drawText("قطر", "GeezaPro-Bold", 9, cx + 14, 61.5, 20, 7);
}
// Bilingual direction sign on the right of the same approach (Q_12736, Q_12738): dark blue plate, white rim, hairline split.
static void tileIslandFork(const Row& r) {
  const double W = r.w, H = r.h;
  col(.95, .96, .97); rect(0, 0, W, H);
  col(.06, .23, .58);
  CGPathRef p = CGPathCreateWithRoundedRect(CGRectMake(2, 2, W - 4, H - 4), 3, 3, nullptr); CGContextAddPath(g, p); CGContextFillPath(g); CGPathRelease(p);
  col(.95, .96, .97); rect(2, H / 2 - .6, W - 4, 1.2);
  auto left = [&](const char* s, const char* f, double sz, double y, double mh) { double a = std::min(advance(s, f, sz), 104.0); drawText(s, f, sz, 8 + a / 2, y, 104, mh); };
  const char* ar[2] = {"جزيرة اللؤلؤة", "جزيرة جيوان"};
  const char* en[2] = {"The Pearl Island", "Gewan Island"};
  for (int i = 0; i < 2; i++) {
    double y0 = i * H / 2;
    left(ar[i], ARAB, 13, y0 + 13, 12); left(en[i], "HelveticaNeue-Medium", 12, y0 + 28, 9);
    double ax = W - 15, ay = y0 + 20, dx = i ? .7071 : 0, dy = i ? -.7071 : -1;   // up, then north-east
    line(ax - dx * 9, ay - dy * 9, ax + dx * 3, ay + dy * 3, 2.6); arrowHead(ax + dx * 10, ay + dy * 10, dx, dy, 8, 5);
  }
}

// Al Safliya Street entrance verge posts (Q_12728 to Q_12734, beside the blue gate booths). The three tiles are stored on
// their side: each is drawn in its upright frame and turned 90 degrees clockwise on the sheet, so the sign's top faces +x.
static void sideways(const Row& r, double& W, double& H) {   // upright W x H = tile h x w
  W = r.h; H = r.w; CGContextTranslateCTM(g, r.w, 0); CGContextRotateCTM(g, M_PI / 2);
}
static void rrect(double x, double y, double w, double h, double rad, bool stroke = false, double lw = 0) {
  CGPathRef p = CGPathCreateWithRoundedRect(CGRectMake(x, y, w, h), rad, rad, nullptr); CGContextAddPath(g, p);
  if (stroke) { CGContextSetLineWidth(g, lw); CGContextStrokePath(g); } else CGContextFillPath(g);
  CGPathRelease(p);
}
static const char* ROADFONT = "DINAlternate-Bold";
// Tractor and box semi-trailer, cab to the left, as on the plate: x0 is the cab nose, yb the tyre bottoms.
static void lorry(double x0, double yb) {
  const double ink[3] = {.06, .06, .07};
  C(ink);
  poly({{x0, yb - 2.2}, {x0, yb - 7.4}, {x0 + .7, yb - 8.6}, {x0 + 6.6, yb - 8.6}, {x0 + 7.3, yb - 7.8}, {x0 + 7.3, yb - 2.2}});   // cab
  rect(x0 + 8.2, yb - 9.4, 28.8, 6.6);                                                     // box trailer, taller than the cab
  rect(x0, yb - 3.2, 37, 1.3);                                                             // chassis rail
  rect(x0 + 6.6, yb - 4.4, 3.4, 1.4);                                                      // fifth wheel
  for (double wx : {2.6, 9.6, 12.4, 30.2, 33.0}) disc(x0 + wx, yb - 1.5, 1.55);           // steer, drive tandem, trailer tandem
  col(.96, .96, .94); rect(x0 + 1.2, yb - 7.6, 3.0, 2.2);                                  // windscreen
}
static void tileWeightLimit(const Row& r) {
  double W, H; sideways(r, W, H);                       // upright 76 x 126 px for 0.87 x 1.44 m
  col(.95, .95, .93); rect(0, 0, W, H);
  C(BLACK); rrect(.55, .55, W - 1.1, H - 1.1, 4, true, 1.1);          // plate edge
  rrect(3.1, 3.1, W - 6.2, H - 6.2, 3, true, 1.5);                     // keyline
  drawText("WEIGHT", ROADFONT, 14, W / 2, 20, W - 13, 10.6, .3);
  drawText("LIMIT", ROADFONT, 14, W / 2, 38, W - 13, 10.6, .3);
  const char* t[3] = {"40T", "40T", "32T"};
  for (int i = 0; i < 3; i++) {
    double yb = 63 + i * 22.5;
    lorry(6.5, yb);
    C(BLACK); drawText(t[i], ROADFONT, 12, 58.5, yb - 4.6, 22, 9.2, .2);
  }
}
// No motorcycles: red ring and slash over a black side-on motorbike, facing right, on white. The mesh is a disc.
static void tileNoBike(const Row& r) {
  double W, H; sideways(r, W, H);
  const double cx = W / 2, cy = H / 2, R = std::min(W, H) / 2;
  col(.96, .96, .94); rect(0, 0, W, H);
  col(.80, .08, .10); disc(cx, cy, R - 1.6);
  col(.96, .96, .94); disc(cx, cy, R - 8.6);
  const double ink[3] = {.05, .05, .06}; C(ink);
  CGContextSetLineCap(g, kCGLineCapRound); CGContextSetLineJoin(g, kCGLineJoinRound);
  auto ring = [&](double x, double y) { CGContextSetLineWidth(g, 3.6); CGContextStrokeEllipseInRect(g, CGRectMake(x - 6.0, y - 6.0, 12.0, 12.0)); disc(x, y, 1.6); };
  const double ry = 45.5, rx = 24.5, fx = 51.5;
  ring(rx, ry); ring(fx, ry);
  line(rx, ry, 34, 41, 2.6);                                                                    // swing arm
  line(fx, ry, 46.5, 30.0, 2.8);                                                                // fork
  line(44.5, 28.6, 50.5, 27.2, 2.2);                                                            // handlebar
  poly({{46.0, 31.5}, {50.5, 30.5}, {51.5, 33.5}, {48.0, 35.0}});                                 // headlamp
  poly({{33.5, 33.0}, {36.5, 30.0}, {45.0, 30.0}, {47.0, 32.5}, {44.0, 36.5}, {35.0, 36.5}});    // tank
  poly({{22.5, 33.0}, {34.5, 33.4}, {35.5, 36.8}, {26.5, 37.2}});                                // seat and tail
  poly({{33.0, 36.0}, {45.0, 36.0}, {46.5, 41.0}, {42.5, 45.5}, {35.0, 45.5}, {32.0, 41.0}});    // engine block
  line(38, 45, 21.5, 41.5, 2.0);                                                                // exhaust
  line(20.5, 38.0, 27.5, 36.0, 2.0);                                                            // rear mudguard
  line(47.5, 37.8, 55.5, 39.5, 1.6);                                                            // front mudguard
  col(.80, .08, .10); line(cx - (R - 8.6) * .7071, cy - (R - 8.6) * .7071, cx + (R - 8.6) * .7071, cy + (R - 8.6) * .7071, 6.4);   // slash over the symbol
  CGContextSetLineCap(g, kCGLineCapButt);
}
// Time plate under the no-motorcycle disc: white with a heavy rounded black border and an inner keyline.
static void tileNightHours(const Row& r) {
  double W, H; sideways(r, W, H);                       // upright 76 x 38 px for 0.74 x 0.37 m
  col(.95, .95, .93); rect(0, 0, W, H);
  C(BLACK); rrect(.4, .4, W - .8, H - .8, 5.5);
  col(.95, .95, .93); rrect(2.6, 2.6, W - 5.2, H - 5.2, 3.8);
  C(BLACK); rrect(4.3, 4.3, W - 8.6, H - 8.6, 2.6, true, .9);
  drawText("9PM-7AM", ROADFONT, 16, W / 2, H / 2, W - 15, 13.5, .3);
}

int main(int argc, char** argv) {
  std::string root = argc > 1 ? argv[1] : ".";
  std::vector<Row> rows;
  std::ifstream in(root + "/tools/signs/panels.tsv");
  if (!in) { std::fprintf(stderr, "cannot read panels.tsv\n"); return 1; }
  for (std::string l; std::getline(in, l);) {
    if (l.empty() || l[0] == '#') continue;
    std::vector<std::string> f; std::stringstream ss(l); for (std::string t; std::getline(ss, t, '\t');) f.push_back(t);
    while (f.size() < 8) f.push_back("");
    Row r; r.name = f[0]; r.kind = f[1]; r.w = std::atoi(f[2].c_str()); r.h = std::atoi(f[3].c_str()); r.en = f[4]; r.ar = f[5]; r.opt = f[6];
    r.pad = std::atoi(f[7].c_str()); r.late = !f[7].empty();
    // "@x,y" pins a late panel to a free road-quadrant pixel rectangle outside the shelves.
    if (!f[7].empty() && f[7][0] == '=') { r.pad = 0; r.fixed = r.sheet = std::sscanf(f[7].c_str(), "=%d,%d", &r.x, &r.y) == 2; if (!r.fixed) { std::fprintf(stderr, "bad position for %s\n", r.name.c_str()); return 1; } }
    if (!f[7].empty() && f[7][0] == '^') {
      r.pad = 0; r.parent = f[7].substr(1);
      bool centred = !r.opt.empty() && r.opt[0] == 'c';
      if (std::sscanf(r.opt.c_str() + (centred ? 1 : 0), centred ? ",%lf" : "%lf,%lf", centred ? &r.yc : &r.left, &r.yc) != (centred ? 1 : 2)) { std::fprintf(stderr, "bad line %s\n", r.name.c_str()); return 1; }
      r.w = int(std::ceil(advance(r.ar.empty() ? r.en : r.ar, fashtFont(r), fashtSize(r)) + 2 * FPAD)); r.h = int(FROW);
      r.left = centred ? -r.w / 2.0 / FD : r.left - FPAD / FD;
    }
    if (!f[7].empty() && f[7][0] == '@') { r.pad = 0; r.fixed = std::sscanf(f[7].c_str(), "@%d,%d", &r.x, &r.y) == 2; if (!r.fixed) { std::fprintf(stderr, "bad position for %s\n", r.name.c_str()); return 1; } }
    rows.push_back(r);
  }
  // Preserve every road panel's original pixel rectangle. Give the wider
  // fascias the right half and enamel signs the lower left quadrant.
  struct Shelf { int start, end, bottom, gap, x, y, height=0; };
  Shelf roads{0,ROAD,ROAD,GUT,GUT/2,GUT/2};
  Shelf fascias{ROAD,N,N,32,ROAD+16,16}, discs{0,ROAD,N,32,16,ROAD+16};
  int used=0;
  for (Row& r : rows) {
    if (r.fixed || !r.parent.empty()) continue;
    auto& s=r.kind=="fascia" ? fascias : r.kind=="enamel" ? discs : roads;
    s.x+=r.pad;   // optional extra lead-in so a new panel's bleed leaves its neighbour's bleed untouched
    if (s.x+r.w+s.gap/2>s.end) {
      s.x=s.start+s.gap/2; s.y+=s.height+s.gap; s.height=0;
    }
    if (r.w<=0 || r.h<=0 || s.x+r.w+s.gap/2>s.end || s.y+r.h+s.gap/2>s.bottom) {
      std::fprintf(stderr,"atlas overflow at %s\n",r.name.c_str()); return 2;
    }
    r.x=s.x; r.y=s.y; s.x+=r.w+s.gap; s.height=std::max(s.height,r.h);
    used=std::max(used,r.y+r.h+s.gap/2);
  }
  // Legend lines pack row by row inside their sheet panel; each line is its own slab, so no gutter is needed.
  for (Row& p : rows) if (p.sheet) {
    int x = p.x, y = p.y;
    for (Row& r : rows) if (r.parent == p.name) {
      if (x + r.w > p.x + p.w) { x = p.x; y += r.h; }
      if (r.w > p.w || y + r.h > p.y + p.h) { std::fprintf(stderr, "legend overflow at %s\n", r.name.c_str()); return 2; }
      r.x = x; r.y = y; x += r.w;
    }
  }
  for (const Row& r : rows) if (!r.parent.empty()) {
    bool found = false; for (const Row& p : rows) found |= p.sheet && p.name == r.parent;
    if (!found) { std::fprintf(stderr, "line %s has no sheet panel %s\n", r.name.c_str(), r.parent.c_str()); return 2; }
  }
  for (const Row& r : rows) if (r.sheet) {
    bool bad = r.w <= 0 || r.h <= 0 || r.x - BLEED < 0 || r.y - BLEED < 0 || r.x + r.w + BLEED > N || r.y + r.h + BLEED > N;
    for (const Row& o : rows) if (&o != &r && o.parent.empty())
      bad |= r.x - BLEED < o.x + o.w + BLEED && o.x - BLEED < r.x + r.w + BLEED && r.y - BLEED < o.y + o.h + BLEED && o.y - BLEED < r.y + r.h + BLEED;
    if (bad) { std::fprintf(stderr, "sheet panel %s overlaps another panel's bleed or leaves the sheet\n", r.name.c_str()); return 2; }
  }
  for (const Row& r : rows) if (r.fixed && !r.sheet) {
    bool bad = r.w <= 0 || r.h <= 0 || r.x - BLEED < 0 || r.y - BLEED < 0 || r.x + r.w + BLEED > ROAD || r.y + r.h + BLEED > ROAD;
    // One BLEED of clearance is enough: late panels bleed first, so where two bleeds meet the older texels win
    // unchanged and the late panel keeps the rest of its own bleed (7 px for the Safliya strip panels).
    for (const Row& o : rows) if (&o != &r && o.kind != "fascia" && o.kind != "enamel" && !o.sheet && o.parent.empty())
      bad |= r.x - BLEED < o.x + o.w && o.x - BLEED < r.x + r.w && r.y - BLEED < o.y + o.h && o.y - BLEED < r.y + r.h;
    if (bad) { std::fprintf(stderr, "fixed panel %s overlaps or leaves the road quadrant\n", r.name.c_str()); return 2; }
  }
  CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  std::vector<unsigned char> px(size_t(N) * N * 4, 255);
  // Retain the 2048-high drawing transform for exact road antialiasing.
  auto canvas=[&](int side) {
    g = CGBitmapContextCreate(px.data(), side, side, 8, N * 4, cs, kCGImageAlphaNoneSkipLast);
    CGContextSetAllowsAntialiasing(g, true); CGContextSetShouldAntialias(g, true); CGContextSetShouldSmoothFonts(g, false);
    CGContextSetInterpolationQuality(g, kCGInterpolationHigh);
    CGContextTranslateCTM(g, 0, side); CGContextScaleCTM(g, 1, -1);
  };
  canvas(ROAD);
  C(BLACK); rect(0, 0, ROAD, ROAD);
  for (const Row& r : rows) {
    if (r.kind=="fascia" || r.kind=="enamel" || r.sheet || !r.parent.empty()) continue;
    CGContextSaveGState(g);
    CGContextClipToRect(g, CGRectMake(r.x, r.y, r.w, r.h));
    CGContextTranslateCTM(g, r.x, r.y);
    Row l = r;
    if (r.kind == "tri_ped") tilePed(r.w); else if (r.kind == "tri_cross") tileCross(r.w); else if (r.kind == "tri_round") tileRound(r.w);
    else if (r.kind == "tri_hump") tileHump(r.w); else if (r.kind == "speed") tileSpeed(l); else if (r.kind == "stop") tileStop(l);
    else if (r.kind == "arrow") tileArrow(l); else if (r.kind == "busstop") tileBus(l); else if (r.kind == "flag") tileFlag(l);
    else if (r.kind == "go") tileGo(l); else if (r.kind == "blade") tileBlade(l); else if (r.kind == "gantry") tileGantry(l);
    else if (r.kind=="marina") tileMarina(r);
    else if (r.kind=="notice") tileNotice(r);
    else if (r.kind=="fan") tileFan(r);
    else if (r.kind=="stripe") tileStripe(r);
    else if (r.kind=="teatro") tileTeatro(r);
    else if (r.kind=="plaque") tilePlaque(r);
    else if (r.kind=="noparking") tileNoParking(r);
    else if (r.kind=="towplaque") tileTowPlaque(r);
    else if (r.kind=="pearlcrest") tilePearlCrest(r);
    else if (r.kind=="islandfork") tileIslandFork(r);
    else if (r.kind=="weightlimit") tileWeightLimit(r);
    else if (r.kind=="nobike") tileNoBike(r);
    else if (r.kind=="nighthours") tileNightHours(r);
    else { std::fprintf(stderr, "unknown kind %s\n", r.kind.c_str()); return 3; }
    CGContextRestoreGState(g);
  }
  CGContextRelease(g);
  canvas(N);
  C(BLACK); rect(ROAD,0,ROAD,N); rect(0,ROAD,ROAD,ROAD);
  for (const Row& r : rows) if (r.kind=="fascia" || r.kind=="enamel") {
    CGContextSaveGState(g);
    CGContextClipToRect(g, CGRectMake(r.x, r.y, r.w, r.h));
    CGContextTranslateCTM(g, r.x, r.y);
    shopTile(r);
    CGContextRestoreGState(g);
  }
  // Sheet panels: the panel ground is the gradient's darkest stop, then every legend line in place.
  for (const Row& p : rows) if (p.sheet) {
    CGContextSaveGState(g);
    CGContextClipToRect(g, CGRectMake(p.x, p.y, p.w, p.h));
    col(FG[0][1], FG[0][2], FG[0][3]); rect(p.x, p.y, p.w, p.h);
    for (const Row& r : rows) if (r.parent == p.name) fashtLine(r);
    CGContextRestoreGState(g);
  }
  // bleed: replicate each panel's edge pixels outward so mips and bilinear taps never pull in neighbours
  auto P = [&](int xx, int yy) { return &px[(size_t(yy) * N + xx) * 4]; };
  // Rows with an eighth column were added after the sheet was frozen. They bleed first, so where their
  // bleed meets an older panel's bleed the older texels win and stay byte for byte as they were.
  std::vector<const Row*> order;
  for (const Row& r : rows) if (r.late && r.parent.empty()) order.push_back(&r);
  for (const Row& r : rows) if (!r.late) order.push_back(&r);
  for (const Row* rp : order) {
    const Row& r = *rp;
    for (int k = 1; k <= BLEED; k++) {
      for (int yy = r.y; yy < r.y + r.h; yy++) {
        if (r.x - k >= 0) std::copy(P(r.x, yy), P(r.x, yy) + 4, P(r.x - k, yy));
        if (r.x + r.w - 1 + k < N) std::copy(P(r.x + r.w - 1, yy), P(r.x + r.w - 1, yy) + 4, P(r.x + r.w - 1 + k, yy));
      }
    }
    for (int k = 1; k <= BLEED; k++) {
      for (int xx = std::max(0, r.x - BLEED); xx < std::min(N, r.x + r.w + BLEED); xx++) {
        if (r.y - k >= 0) std::copy(P(xx, r.y), P(xx, r.y) + 4, P(xx, r.y - k));
        if (r.y + r.h - 1 + k < N) std::copy(P(xx, r.y + r.h - 1), P(xx, r.y + r.h - 1) + 4, P(xx, r.y + r.h - 1 + k));
      }
    }
  }
  CGImageRef img = CGBitmapContextCreateImage(g);
  std::string out = root + "/assets/textures/Sign.png";
  CFStringRef path = CFStringCreateWithCString(nullptr, out.c_str(), kCFStringEncodingUTF8);
  CFURLRef url = CFURLCreateWithFileSystemPath(nullptr, path, kCFURLPOSIXPathStyle, false);
  CGImageDestinationRef dst = CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, nullptr);
  CGImageDestinationAddImage(dst, img, nullptr);
  if (!CGImageDestinationFinalize(dst)) { std::fprintf(stderr, "png write failed\n"); return 4; }
  // header with rects
  std::ofstream h(root + "/src/SignsAtlas.hpp");
  h << "#pragma once\n// GENERATED by tools/signs/make_atlas.mm from tools/signs/panels.tsv. Do not edit; rerun tools/signs/build-atlas.sh.\n"
       "// Rects are pixels in assets/textures/Sign.png (" << N << " x " << N << ", top left origin). Mesh UV u = 2 + x/" << N << ", v = y/" << N << ".\n"
       "#include <cstddef>\nnamespace pearl::signs {\nconstexpr int kAtlasSize = " << N << ", kAtlasBleed = " << BLEED << ";\n"
       "constexpr float kTriApexY = " << TRI_APEX_Y << ".0f, kTriBaseY = " << TRI_BASE_Y << ".0f, kTriHalf = " << TRI_HALF << ".0f;  // triangle tiles: apex (w/2, apexY), base (w/2 -/+ half, baseY)\n"
       "struct AtlasPanel { const char* name; const char* kind; int x, y, w, h; };\nconstexpr AtlasPanel kAtlas[] = {\n";
  for (const Row& r : rows) if (r.parent.empty()) h << "  {\"" << r.name << "\", \"" << r.kind << "\", " << r.x << ", " << r.y << ", " << r.w << ", " << r.h << "},\n";
  h << "};\nconstexpr size_t kAtlasCount = sizeof(kAtlas) / sizeof(kAtlas[0]);\n";
  // Legend lines inside sheet panels: pixel slab, plus the slab's left edge and centre height on its sign in metres.
  h << "struct AtlasLine { const char* name; const char* panel; int x, y, w, h; float left, y0; };\nconstexpr AtlasLine kAtlasLines[] = {\n";
  char buf[64];
  for (const Row& r : rows) if (!r.parent.empty()) {
    h << "  {\"" << r.name << "\", \"" << r.parent << "\", " << r.x << ", " << r.y << ", " << r.w << ", " << r.h << ", ";
    std::snprintf(buf, sizeof buf, "%.4ff, %.4ff},\n", r.left, r.yc); h << buf;
  }
  h << "};\nconstexpr size_t kAtlasLineCount = sizeof(kAtlasLines) / sizeof(kAtlasLines[0]);\n}\n";
  std::printf("%zu panels, %d of %d rows used\n", rows.size(), used, N);
  return 0;
}
