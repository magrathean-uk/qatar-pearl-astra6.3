// Phoenix date palm trunk relief (docs/DateTrunk.md). Private to Pearl.metal and
// LandscapePlants.cpp. Only the main trunk band of a date palm is tagged; every
// other Bark (Washingtonia, boots, crown shaft, branches, far silhouettes) keeps
// the standard bark.
//
// Tag: Material Bark with u = PEARL_DATETRUNK_U + PEARL_DATETRUNK_STEP*slot + w,
// where w in [0,2] is the plain taper U round the cylinder (LandscapeKit.hpp)
// and v stays arc metres up the trunk from its foot. slot in [0,16): the low
// three bits give the number of cut bases round the trunk (8 + slot&7, chosen
// from the trunk radius so a base is about 15 cm wide), bit 3 a pattern variant.
// The window [63.5, 128.5) lies above every other Bark U in the city (largest is
// the Washingtonia arc, under 13) and keeps 7.6e-6 of a tile in float.
#ifndef PEARL_DATETRUNK_DATA
#define PEARL_DATETRUNK_DATA
#define PEARL_DATETRUNK_U 64.0f
#define PEARL_DATETRUNK_STEP 4.0f
#define PEARL_DATETRUNK_SLOTS 16
#define PEARL_DATETRUNK_CELLS 8
#define PEARL_DATETRUNK_CELL 0.15f   // nominal width of one cut base round the trunk, metres
#define PEARL_DATETRUNK_ROW 0.104f   // rise between staggered rows of bases, metres
#define PEARL_DATETRUNK_MEAN 0.868f  // mean luminance scale of the relief (tests/DateTrunkTest.cpp)
#define PEARL_DATETRUNK_WARM 0.455f  // mean warmth of the relief
#endif

#if !defined(__METAL_VERSION__) && !defined(PEARL_DATETRUNK_PORTABLE)
// Host side: tag the vertices of the main trunk taper.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace pearl::datetrunk {
// Bases round a trunk of mid radius r, and a variant bit from the seed.
inline int slotFor(float midRadius, uint64_t seed) {
    int cells = int(std::lround(2.f * 3.14159265f * midRadius / PEARL_DATETRUNK_CELL));
    cells = std::clamp(cells, PEARL_DATETRUNK_CELLS, PEARL_DATETRUNK_CELLS + 7);
    return (cells - PEARL_DATETRUNK_CELLS) | int((seed >> 1) & 1u) << 3;
}
inline int cellsOf(int slot) { return PEARL_DATETRUNK_CELLS + (slot & 7); }
inline float tagU(float u, int slot) { return PEARL_DATETRUNK_U + PEARL_DATETRUNK_STEP * float(slot) + u; }
inline bool tagged(float u) { return u >= PEARL_DATETRUNK_U - .5f && u < PEARL_DATETRUNK_U + PEARL_DATETRUNK_STEP * PEARL_DATETRUNK_SLOTS + .5f; }
}  // namespace pearl::datetrunk
#endif

// Portable pattern: Metal, or C++ that defines PEARL_DATETRUNK_PORTABLE after
// supplying smoothstep, mix, fract, clamp, abs, max, min, floor, sin, cos and
// sqrt on float plus "uint" (tests/DateTrunkTest.cpp does). Scalars only, so the
// test checks the arithmetic the shader runs.
#if !defined(PEARL_DATETRUNK_PATTERN) && (defined(__METAL_VERSION__) || defined(PEARL_DATETRUNK_PORTABLE))
#define PEARL_DATETRUNK_PATTERN
struct DateTrunkRelief {
    float height;   // metres above the fibre bed
    float sx, sy;   // surface slope, metres per metre, round (+u) and up (+v)
    float shade;    // luminance scale; PEARL_DATETRUNK_MEAN once filtered out
    float warm;     // 0 weathered grey cut face .. 1 warm brown fibre pocket
    float rough;    // filtered roughness
    float keep;     // relief kept, 0..1
};
inline uint dateTrunkHash(int i, int j, uint k) {
    uint h = uint(i) * 0x8da6b343u ^ uint(j) * 0xd8163841u ^ (k + 1u) * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
inline float dateTrunkRand(uint h, uint s) {
    uint x = (h ^ (s * 0x9e3779b9u)) * 0x85ebca6bu;
    x ^= x >> 13; x *= 0xc2b2ae35u; x ^= x >> 16;
    return float(x >> 8) * (1.f / 16777216.f);
}
// Mean roughness at height h (metres up the trunk): the dusty foot is matt.
inline float dateTrunkRoughMean(float h) {
    return .905f + .045f * (1.f - smoothstep(.3f, 2.6f, h));
}
// a: fraction of the way round (0..1, periodic), h: metres up the trunk,
// fw: pixel footprint in base widths (from fwidth), dist: metres to the eye.
inline DateTrunkRelief dateTrunkRelief(float a, float h, uint slot, float fw, float dist) {
    const float TAU = 6.2831853f;
    int cells = PEARL_DATETRUNK_CELLS + int(slot & 7u);
    uint variant = slot >> 3;
    float N = float(cells);
    float x = fract(a) * N;
    // Rows drift round the trunk (whole waves only, so the seam closes).
    float y = h / PEARL_DATETRUNK_ROW + .16f * sin(TAU * a * 2.f + 1.7f * float(variant))
            + .09f * sin(TAU * a * 3.f + .6f + float(cells));
    int j = int(floor(y));
    // Older bases low on the trunk are worn back; fresh sawn ones under the boots stand proud.
    float A = .034f * mix(.5f, 1.f, smoothstep(.4f, 3.2f, h));
    float best = -1.f, second = -1.f, raw = 0.f, cut = 1.f, amp = A, gx = 0.f, gy = 0.f, tone = 1.f, hue = .5f;
    float fs = 0.f, ft = 0.f, th = 0.f, ph = 0.f;
    for (int dj = -1; dj <= 1; dj++) {
        int jj = j + dj;
        uint rh = dateTrunkHash(9973, jj, variant);
        float xr = x + .5f * float(jj) + .42f * (dateTrunkRand(rh, 1u) - .5f);
        float i0 = floor(xr);
        for (int di = -1; di <= 1; di++) {
            float ci = i0 + float(di);
            int iw = int(ci - N * floor(ci / N));            // wrap round the trunk
            uint ch = dateTrunkHash(iw, jj, slot);
            float X = ci + .5f + .30f * (dateTrunkRand(ch, 1u) - .5f);
            float Y = float(jj) + .42f + .28f * (dateTrunkRand(ch, 2u) - .5f);
            float wx = .44f + .16f * dateTrunkRand(ch, 3u);
            float ey = y - Y;
            float wy = ey < 0.f ? .44f + .12f * dateTrunkRand(ch, 4u) : .78f + .26f * dateTrunkRand(ch, 4u);
            float ex = (xr - X) / wx;
            ey /= wy;
            float ak = A * (.72f + .5f * dateTrunkRand(ch, 5u));
            // Ragged, weathered outline instead of a clean ellipse.
            float wob = TAU * dateTrunkRand(ch, 11u);
            float q = (ex * ex + ey * ey) * (1.f + .24f * sin(ex * 4.1f + wob) * cos(ey * 3.3f - wob));
            float r = ak * (1.f - q);
            float c = ak * (.6f + .34f * dateTrunkRand(ch, 6u));   // where the stub was sawn
            float hk = min(r, c);
            if (hk > best) {
                second = best;
                best = hk; raw = r; cut = c; amp = ak;
                gx = r < c ? -2.f * ak * ex / wx * (1.f + .24f * sin(ex * 4.1f + wob) * cos(ey * 3.3f - wob)) : 0.f;
                gy = r < c ? -2.f * ak * ey / wy * (1.f + .24f * sin(ex * 4.1f + wob) * cos(ey * 3.3f - wob)) : -.18f * ak;     // sawn faces lean out and down
                tone = .88f + .24f * dateTrunkRand(ch, 7u);
                hue = dateTrunkRand(ch, 8u);
                fs = (xr - X) * PEARL_DATETRUNK_CELL; ft = (y - Y) * PEARL_DATETRUNK_ROW;
                th = .5f + .5f * (dateTrunkRand(ch, 9u) - .5f);
                ph = TAU * dateTrunkRand(ch, 10u);
            } else {
                second = max(second, hk);
            }
        }
    }
    float bed = max(best, 0.f);
    if (best <= 0.f) { gx = 0.f; gy = 0.f; }
    float keep = (1.f - smoothstep(.10f, .42f, fw)) * (1.f - smoothstep(70.f, 120.f, dist));
    float keepFib = keep * (1.f - smoothstep(.022f, .07f, fw));
    // Fibre mat: two crossing strand sets per base, wavy, strongest in the pockets.
    float open = smoothstep(-.02f, .5f, bed / A);               // 0 pocket .. 1 proud base
    float lam = .011f + .007f * hue;
    float c1 = cos(th), s1 = sin(th), c2 = cos(-.75f * th - .35f), s2 = sin(-.75f * th - .35f);
    float wav = 1.3f * sin(ft * 61.f + ph) + .8f * sin(fs * 47.f - 2.f * ph);
    float p1 = TAU * (fs * c1 + ft * s1) / lam + wav + ph;
    float p2 = TAU * (fs * c2 + ft * s2) / (lam * 1.31f) - wav;
    float fib = .58f * sin(p1) + .42f * sin(p2);
    // Strands belong to one base: fade them out where the next base takes over, so nothing steps.
    float own = smoothstep(0.f, .0025f, best - second);
    fib *= own;
    float fA = .0011f * mix(1.f, .2f, open);
    fA *= own;
    float fx = fA * TAU * (.58f * cos(p1) * c1 / lam + .42f * cos(p2) * c2 / (lam * 1.31f));
    float fy = fA * TAU * (.58f * cos(p1) * s1 / lam + .42f * cos(p2) * s2 / (lam * 1.31f));
    // Worn, sunbleached lip where the sawn face meets the rounded base.
    float e = (raw - cut) / max(amp, 1e-4f);
    float bw = min(fw * 1.6f, .12f);
    float rim = smoothstep(-.09f - bw, 0.f, e) * (1.f - smoothstep(0.f, .05f + bw, e)) * smoothstep(-.02f, .02f, best / A);
    float face = smoothstep(-.03f - bw, 0.f, e) * smoothstep(-.02f, .02f, best / A);
    float lum = .97f * mix(.28f, 1.f, open) * tone;
    lum *= 1.f + .06f * face + .14f * rim * .14f / (.14f + 2.f * bw);
    lum *= 1.f + .10f * fib * keepFib / max(keep, 1e-3f) * mix(1.f, .25f, open);
    // Dust on the foot.
    lum *= 1.f + .06f * (1.f - smoothstep(.3f, 1.8f, h));
    float warm = clamp((1.f - open) * .8f + .25f * hue - .3f * face - .3f * rim + .3f, 0.f, 1.f);
    float rough = mix(.965f, .87f, open) - .07f * rim + .035f * (1.f - smoothstep(.3f, 2.6f, h));
    float rm = dateTrunkRoughMean(h);
    DateTrunkRelief o;
    o.height = bed + fib * fA;
    o.keep = keep;
    o.shade = mix(PEARL_DATETRUNK_MEAN, lum, keep);
    o.warm = mix(PEARL_DATETRUNK_WARM, warm, keep);
    // Relief below a pixel still scatters light: roughen where it is filtered out.
    o.rough = min(mix(rm + .025f * smoothstep(.10f, .42f, fw), rough, keep), .975f);
    float gk = .62f * keep;
    o.sx = gx / PEARL_DATETRUNK_CELL * gk + fx * keepFib;
    o.sy = (gy / PEARL_DATETRUNK_ROW) * gk + fy * keepFib;
    return o;
}
// Colour scale for a vertex colour of luminance cl: restrained warm/grey shift,
// none on lime-washed feet.
inline float dateTrunkChroma(float cl) { return .55f * (1.f - smoothstep(.45f, .8f, cl)); }
#endif

#if defined(__METAL_VERSION__)
namespace dateTrunk {
inline bool tagged(float2 uv) {
    return uv.x >= PEARL_DATETRUNK_U - .5f && uv.x < PEARL_DATETRUNK_U + PEARL_DATETRUNK_STEP * PEARL_DATETRUNK_SLOTS + .5f &&
           uv.y > -4.f && uv.y < 96.f;
}
inline uint slot(float2 uv) {
    return uint(clamp(floor((uv.x - PEARL_DATETRUNK_U + .25f) / PEARL_DATETRUNK_STEP), 0.f, float(PEARL_DATETRUNK_SLOTS - 1)));
}
// The standard bark mapping under the tag: w in [0,2] round, v metres.
inline float2 plain(float2 uv) {
    return tagged(uv) ? float2(uv.x - PEARL_DATETRUNK_U - PEARL_DATETRUNK_STEP * float(slot(uv)), uv.y) : uv;
}
struct Surface { float3 tint, bump; float rough, keep; };
// n: shading normal facing the eye, p: camera-relative position.
inline Surface surface(float2 uv, float3 colour, float3 n, float3 p) {
    uint s = slot(uv);
    float w = uv.x - PEARL_DATETRUNK_U - PEARL_DATETRUNK_STEP * float(s);
    float cells = float(PEARL_DATETRUNK_CELLS + int(s & 7u));
    float a = .5f * w;
    // Footprint in base widths: the larger of round and up, guarded against
    // float steps in the tagged U.
    float fw = max(fwidth(a) * cells, fwidth(uv.y) / PEARL_DATETRUNK_CELL);
    fw = clamp(fw, 1e-4f, 4.f);
    DateTrunkRelief r = dateTrunkRelief(a, uv.y, s, fw, length(p));
    // Frame from the trunk axis, not screen derivatives: round the trunk is
    // up x n (the taper's +U), up the trunk n x round.
    float3 around = cross(float3(0, 1, 0), n);
    float rl = length(around);
    Surface o;
    o.bump = 0;
    if (rl > .2f) {
        around /= rl;
        float3 up = cross(n, around);
        o.bump = -(r.sx * around + r.sy * up);
    }
    float cl = dot(colour, float3(.2126f, .7152f, .0722f));
    float chroma = dateTrunkChroma(cl);
    float3 hue = mix(float3(.985f, .995f, 1.02f), float3(1.075f, .978f, .838f), r.warm);
    float lum = mix(r.shade, 1.f - (1.f - r.shade) * .6f, 1.f - chroma / .55f);
    o.tint = lum * mix(float3(1), hue, chroma / .55f);
    o.rough = r.rough;
    o.keep = r.keep;
    return o;
}
}  // namespace dateTrunk
#endif
