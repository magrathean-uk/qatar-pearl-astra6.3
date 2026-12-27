#pragma once
// Golden-hour sky layer: portable file format, shared-exponent codec and the
// day/twilight blend weight. C++26, no platform dependencies. The Metal side
// lives in GoldenHour.metal.h (shader) and GoldenHourMetal.hpp (loader).
//
// assets/sky/twilight.rgb9e5 is a 48 byte little-endian header followed by
// width*height packed RGB9E5 texels (GL_EXT_texture_shared_exponent layout),
// top row first. Rows cover the upper hemisphere only: row 0 is the zenith,
// the bottom edge is the horizon. u = atan2(z,x)/(2*pi)+0.5, as in Sky.metal.h.
// Values are linear relative radiance on the trial scale (see docs/GoldenHour.md).
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace pearl::golden {

inline constexpr char magic[8] = {'P','T','W','L','G','T','1','\0'};
inline constexpr uint32_t width = 2048, height = 512;
inline constexpr size_t headerBytes = 48;
inline constexpr size_t fileBytes = headerBytes + size_t(width) * height * 4;
inline constexpr const char* assetPath = "sky/twilight.rgb9e5";

struct Header {
    char magic[8];
    uint32_t width, height;
    float sun[3];         // direction towards the source sun, +x east, +y up, +z south
    float scale;          // linear multiplier applied to the decoded Radiance input
    uint32_t sourceWidth, sourceHeight;
    uint32_t checksum;    // FNV-1a over the texel payload
    uint32_t reserved;
};
static_assert(sizeof(Header) == headerBytes);

// Blend between the unchanged day sky (0) and the golden-hour layer (1) by
// sun elevation (sun.y of the unit direction). Full layer below 0.17, none
// from 0.325, smoothstep between. The default morning sun (0.413) stays day.
inline constexpr float fullBelow = .17f, noneFrom = .325f;
inline float weight(float sunY) {
    float t = std::clamp((sunY - fullBelow) / (noneFrom - fullBelow), 0.f, 1.f);
    return 1.f - t * t * (3.f - 2.f * t);
}

inline uint32_t fnv1a(const uint8_t* p, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 16777619u; }
    return h;
}

// Shared exponent: 9 bit mantissas, 5 bit exponent, bias 15.
inline uint32_t packRGB9E5(float r, float g, float b) {
    constexpr int N = 9, B = 15;
    constexpr float maxValue = float(511) / 512.f * 65536.f;
    auto clean = [&](float v) { return std::isfinite(v) ? std::clamp(v, 0.f, maxValue) : 0.f; };
    r = clean(r); g = clean(g); b = clean(b);
    float m = std::max({r, g, b});
    if (m <= 0.f) return 0;
    int e = std::max(-B - 1, int(std::floor(std::log2(m)))) + 1 + B;
    float denom = std::ldexp(1.f, e - B - N);
    if (int(std::floor(m / denom + .5f)) == 512) { denom *= 2; ++e; }
    auto q = [&](float v) { return uint32_t(std::min(511.f, std::floor(v / denom + .5f))); };
    return q(r) | (q(g) << 9) | (q(b) << 18) | (uint32_t(e) << 27);
}
inline std::array<float,3> unpackRGB9E5(uint32_t v) {
    float s = std::ldexp(1.f, int(v >> 27) - 15 - 9);
    return {float(v & 511) * s, float((v >> 9) & 511) * s, float((v >> 18) & 511) * s};
}

inline uint16_t toHalf(float f) {
    uint32_t v = std::bit_cast<uint32_t>(std::max(0.f, f));
    int e = int((v >> 23) & 255) - 127 + 15;
    uint32_t m = v & 0x7fffff;
    if (e <= 0) { if (e < -10) return 0; m = (m | 0x800000) >> (1 - e); return uint16_t((m + 0x1000) >> 13); }
    if (e >= 31) return 0x7bff;
    m += 0x1000;
    if (m & 0x800000) { m = 0; if (++e >= 31) return 0x7bff; }
    return uint16_t((e << 10) | (m >> 13));
}

// Validate a whole file in memory and expand it to RGBA16F texels. Returns an
// empty string on success, otherwise the reason (missing, truncated, foreign
// or corrupt data never reaches the GPU).
inline std::string decode(const uint8_t* data, size_t size, Header& header, std::vector<uint16_t>& rgba) {
    if (!data || size == 0) return "missing";
    if (size < headerBytes) return "truncated header";
    std::memcpy(&header, data, headerBytes);
    if (std::memcmp(header.magic, magic, sizeof magic) != 0) return "bad magic";
    if (header.width != width || header.height != height) return "unexpected size";
    if (size != fileBytes) return "truncated or padded payload";
    const uint8_t* texels = data + headerBytes;
    if (fnv1a(texels, size - headerBytes) != header.checksum) return "checksum mismatch";
    float l = std::sqrt(header.sun[0]*header.sun[0] + header.sun[1]*header.sun[1] + header.sun[2]*header.sun[2]);
    if (!(l > .99f && l < 1.01f)) return "bad sun direction";
    rgba.resize(size_t(width) * height * 4);
    for (size_t i = 0; i < size_t(width) * height; ++i) {
        uint32_t v;
        std::memcpy(&v, texels + i * 4, 4);
        auto c = unpackRGB9E5(v);
        rgba[i*4] = toHalf(c[0]); rgba[i*4+1] = toHalf(c[1]); rgba[i*4+2] = toHalf(c[2]); rgba[i*4+3] = 0x3c00;
    }
    return {};
}

} // namespace pearl::golden
