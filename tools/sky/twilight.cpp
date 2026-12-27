// Offline: Radiance RGBE panorama -> golden-hour sky layer (assets/sky/twilight.rgb9e5).
// C++26, portable, single threaded, deterministic. Build and run:
//   g++ -O2 -std=c++26 -Isrc tools/sky/twilight.cpp -o twilight
//   ./twilight citrus_orchard_puresky_4k.hdr assets/sky/twilight.rgb9e5
// The Radiance decoder matches tools/sky/prefilter.cpp. The output is the
// upper hemisphere, area-averaged to 2048x512 (2048x1024 full-sphere density),
// scaled by the trial factor so it reproduces the approved trial E exposure.
#include "GoldenHour.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
constexpr double PI = 3.14159265358979323846;
struct V { float x = 0, y = 0, z = 0; };
struct Image { int w = 0, h = 0; std::vector<V> p; };

[[noreturn]] void fail(const char* why) { std::fprintf(stderr, "twilight: %s\n", why); std::exit(1); }

Image readHDR(const char* path) {
    FILE* f = std::fopen(path, "rb");
    if (!f) { std::perror(path); std::exit(1); }
    char line[256];
    bool format = false;
    while (std::fgets(line, sizeof line, f) && line[0] != '\n' && line[0] != '\r')
        if (std::string(line).find("FORMAT=32-bit_rle_rgbe") != std::string::npos) format = true;
    int w, h;
    if (!format || !std::fgets(line, sizeof line, f) || std::sscanf(line, "-Y %d +X %d", &h, &w) != 2 || w < 8 || w > 32767 || h < 1)
        fail("unsupported HDR header");
    Image a{w, h, std::vector<V>(size_t(w) * h)};
    std::vector<unsigned char> row(size_t(w) * 4);
    for (int y = 0; y < h; y++) {
        unsigned char head[4];
        if (std::fread(head, 1, 4, f) != 4 || head[0] != 2 || head[1] != 2 || ((head[2] << 8) | head[3]) != w) fail("unsupported HDR scanline");
        for (int c = 0; c < 4; c++)
            for (int x = 0; x < w;) {
                int n = std::fgetc(f);
                if (n == EOF || n == 0) fail("invalid HDR RLE");
                if (n > 128) {
                    n -= 128;
                    int b = std::fgetc(f);
                    if (b == EOF || x + n > w) fail("invalid HDR run");
                    while (n--) row[size_t(c) * w + x++] = (unsigned char)b;
                } else {
                    if (x + n > w || std::fread(&row[size_t(c) * w + x], 1, n, f) != size_t(n)) fail("invalid HDR literal");
                    x += n;
                }
            }
        for (int x = 0; x < w; x++) {
            int e = row[3 * size_t(w) + x];
            float s = e ? std::ldexp(1.0f, e - 136) : 0;
            a.p[size_t(y) * w + x] = {row[x] * s, row[w + x] * s, row[2 * size_t(w) + x] * s};
        }
    }
    std::fclose(f);
    return a;
}
float luminance(V c) { return .2126f * c.x + .7152f * c.y + .0722f * c.z; }
V direction(double u, double v) {
    double phi = (u - .5) * 2 * PI, theta = v * PI, s = std::sin(theta);
    return {float(s * std::cos(phi)), float(std::cos(theta)), float(s * std::sin(phi))};
}
} // namespace

int main(int argc, char** argv) {
    // 0.0571322 = 0.1 / p95 of the 1024x512 source used by trial E
    // (prefilter.cpp normalisation), kept fixed so the 4K layer matches it.
    double scale = 0.0571322;
    if (argc == 5 && std::string(argv[3]) == "--scale") scale = std::atof(argv[4]);
    else if (argc != 3) { std::fprintf(stderr, "usage: twilight input.hdr output.rgb9e5 [--scale S]\n"); return 2; }
    if (!(scale > 0)) fail("bad scale");
    Image a = readHDR(argv[1]);
    constexpr int W = pearl::golden::width, H = pearl::golden::height, FullH = 2 * H;
    if (a.w % W || a.h % FullH || a.w / W != a.h / FullH) fail("source must be an integer multiple of 2048x1024 with 2:1 aspect");
    const int k = a.w / W;

    std::vector<float> lum(a.p.size());
    for (size_t i = 0; i < a.p.size(); ++i) lum[i] = luminance(a.p[i]);
    float peakSource = *std::max_element(lum.begin(), lum.end());
    size_t q = lum.size() * 95 / 100;
    std::nth_element(lum.begin(), lum.begin() + q, lum.end());
    double p95 = lum[q], prefilterScale = std::min(.1 / std::max(p95, 1e-6), 60000. / std::max<double>(peakSource, 1e-6));

    // Area average k x k source texels into each upper-hemisphere texel.
    std::vector<V> out(size_t(W) * H);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            double r = 0, g = 0, b = 0;
            for (int dy = 0; dy < k; ++dy)
                for (int dx = 0; dx < k; ++dx) {
                    V c = a.p[size_t(y * k + dy) * a.w + x * k + dx];
                    r += c.x; g += c.y; b += c.z;
                }
            double s = scale / (k * k);
            out[size_t(y) * W + x] = {float(r * s), float(g * s), float(b * s)};
        }

    // Source sun: luminance-weighted centroid of the bright core (>= 3/4 of
    // the peak) within 2.5 degrees of the brightest output texel.
    size_t best = 0;
    for (size_t i = 1; i < out.size(); ++i) if (luminance(out[i]) > luminance(out[best])) best = i;
    float peak = luminance(out[best]);
    V centre = direction((best % W + .5) / W, (best / W + .5) / FullH);
    double sx = 0, sy = 0, sz = 0;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            V c = out[size_t(y) * W + x];
            float l = luminance(c);
            if (l < .75f * peak) continue;
            V d = direction((x + .5) / W, (y + .5) / FullH);
            if (d.x * centre.x + d.y * centre.y + d.z * centre.z < std::cos(2.5 * PI / 180)) continue;
            double w = (l - .75f * peak) * std::sin(PI * (y + .5) / FullH);
            sx += d.x * w; sy += d.y * w; sz += d.z * w;
        }
    double n = std::sqrt(sx * sx + sy * sy + sz * sz);
    if (!(n > 0)) fail("no sun found");
    float sun[3] = {float(sx / n), float(sy / n), float(sz / n)};

    pearl::golden::Header header{};
    std::copy(std::begin(pearl::golden::magic), std::end(pearl::golden::magic), header.magic);
    header.width = W; header.height = H;
    std::copy(sun, sun + 3, header.sun);
    header.scale = float(scale);
    header.sourceWidth = uint32_t(a.w); header.sourceHeight = uint32_t(a.h);
    std::vector<uint8_t> payload(size_t(W) * H * 4);
    double maxError = 0, mean[3] = {0, 0, 0};
    for (size_t i = 0; i < out.size(); ++i) {
        uint32_t v = pearl::golden::packRGB9E5(out[i].x, out[i].y, out[i].z);
        for (int b = 0; b < 4; ++b) payload[i * 4 + b] = uint8_t(v >> (8 * b));
        auto back = pearl::golden::unpackRGB9E5(v);
        float m = std::max({out[i].x, out[i].y, out[i].z, 1e-4f});
        maxError = std::max({maxError, std::abs(back[0] - out[i].x) / double(m), std::abs(back[1] - out[i].y) / double(m), std::abs(back[2] - out[i].z) / double(m)});
        mean[0] += out[i].x; mean[1] += out[i].y; mean[2] += out[i].z;
    }
    header.checksum = pearl::golden::fnv1a(payload.data(), payload.size());
    FILE* f = std::fopen(argv[2], "wb");
    if (!f) { std::perror(argv[2]); return 1; }
    bool ok = std::fwrite(&header, sizeof header, 1, f) == 1 && std::fwrite(payload.data(), 1, payload.size(), f) == payload.size();
    ok = std::fclose(f) == 0 && ok;
    if (!ok) fail("write failed");
    std::printf("source=%dx%d box=%d p95=%g prefilter_scale=%g scale=%g peak_source=%g peak_out=%g\n", a.w, a.h, k, p95, prefilterScale, scale, peakSource, peak);
    std::printf("sun=(%.8f,%.8f,%.8f) altitude_deg=%.3f peak_texel=(%zu,%zu)\n", sun[0], sun[1], sun[2], std::asin(sun[1]) * 180 / PI, best % W, best / W);
    std::printf("mean=(%.6f,%.6f,%.6f) rgb9e5_max_rel_error=%.6f checksum=%08x bytes=%zu\n", mean[0] / out.size(), mean[1] / out.size(), mean[2] / out.size(), maxError, header.checksum, sizeof header + payload.size());
    return 0;
}
