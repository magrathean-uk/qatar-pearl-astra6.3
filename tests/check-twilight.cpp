// Portable checks for the golden-hour sky layer format, codec, blend weight
// and the committed asset. Usage: check-twilight <repo-root>
#include "GoldenHour.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "FAIL %s\n", what); ++failures; } }
std::vector<uint8_t> synthetic() {
    golden::Header h{};
    std::copy(std::begin(golden::magic), std::end(golden::magic), h.magic);
    h.width = golden::width; h.height = golden::height;
    h.sun[0] = 0; h.sun[1] = .6f; h.sun[2] = .8f; h.scale = 1;
    std::vector<uint8_t> payload(size_t(golden::width) * golden::height * 4);
    for (size_t i = 0; i < size_t(golden::width) * golden::height; ++i) {
        uint32_t v = golden::packRGB9E5(float(i % 977) / 300.f, .25f, float(i % 13) * .01f);
        for (int b = 0; b < 4; ++b) payload[i * 4 + b] = uint8_t(v >> (8 * b));
    }
    h.checksum = golden::fnv1a(payload.data(), payload.size());
    std::vector<uint8_t> file(golden::headerBytes);
    std::memcpy(file.data(), &h, sizeof h);
    file.insert(file.end(), payload.begin(), payload.end());
    return file;
}
float halfToFloat(uint16_t h) {
    int e = (h >> 10) & 31, m = h & 1023;
    return e ? std::ldexp(1.f + m / 1024.f, e - 15) : std::ldexp(m / 1024.f, -14);
}
} // namespace

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    // Shared-exponent codec.
    for (float v : {0.f, 1e-6f, .003f, .061f, .5f, .94f, 1.36f, 7.f, 300.f, 60000.f}) {
        auto c = golden::unpackRGB9E5(golden::packRGB9E5(v, v * .5f, v * .25f));
        check(std::abs(c[0] - v) <= v * .002f + 1e-7f, "rgb9e5 round trip, dominant channel");
        check(std::abs(c[2] - v * .25f) <= v * .002f + 1e-7f, "rgb9e5 round trip, minor channel");
    }
    check(golden::packRGB9E5(-1, 0, 0) == 0, "negative clamps to zero");
    check(golden::packRGB9E5(std::numeric_limits<float>::quiet_NaN(), 0, 0) == 0, "NaN clamps to zero");
    check(golden::unpackRGB9E5(golden::packRGB9E5(1e9f, 0, 0))[0] == 65408.f, "overflow clamps to the format maximum");
    // Blend weight.
    check(golden::weight(-.2f) == 1 && golden::weight(.1f) == 1 && golden::weight(.17f) == 1, "full layer at and below y=.17");
    check(golden::weight(.325f) == 0 && golden::weight(.413f) == 0 && golden::weight(1) == 0, "day sky from y=.325, including the default .413");
    float previous = 1, steepest = 0;
    for (int i = 0; i <= 1000; ++i) {
        float w = golden::weight(.15f + .2f * i / 1000.f);
        steepest = std::max(steepest, previous - w);
        check(w <= previous + 1e-6f, "weight never rises with the sun");
        previous = w;
    }
    check(steepest < .0021f, "no abrupt cut in the blend");
    check(std::abs(golden::weight(.2475f) - .5f) < 1e-3f, "half way at the midpoint");
    // File validation.
    auto file = synthetic();
    golden::Header h{};
    std::vector<uint16_t> rgba;
    check(golden::decode(file.data(), file.size(), h, rgba).empty(), "synthetic file decodes");
    check(rgba.size() == size_t(golden::width) * golden::height * 4 && rgba[3] == 0x3c00, "RGBA16F expansion with alpha one");
    check(std::abs(halfToFloat(rgba[4 * 600]) - 600 / 300.f) < .01f, "decoded texel value");
    check(golden::decode(nullptr, 0, h, rgba) == "missing", "missing file");
    check(golden::decode(file.data(), 20, h, rgba) == "truncated header", "truncated header");
    check(golden::decode(file.data(), file.size() / 2, h, rgba) == "truncated or padded payload", "partial payload");
    auto padded = file; padded.push_back(0);
    check(golden::decode(padded.data(), padded.size(), h, rgba) == "truncated or padded payload", "padded payload");
    auto flipped = file; flipped[golden::headerBytes + 12345] ^= 1;
    check(golden::decode(flipped.data(), flipped.size(), h, rgba) == "checksum mismatch", "corrupt payload");
    auto foreign = file; foreign[0] = 'X';
    check(golden::decode(foreign.data(), foreign.size(), h, rgba) == "bad magic", "foreign file");
    // Committed asset and shader constant agree.
    std::ifstream in(root + "/assets/" + golden::assetPath, std::ios::binary);
    std::vector<uint8_t> asset((std::istreambuf_iterator<char>(in)), {});
    check(asset.size() == golden::fileBytes, "asset size");
    std::string why = golden::decode(asset.data(), asset.size(), h, rgba);
    check(why.empty(), "asset decodes");
    if (why.empty()) {
        check(h.checksum == 0x2d3197bau, "asset payload checksum (docs/GoldenHour.md)");
        check(h.sourceWidth == 4096 && h.sourceHeight == 2048, "asset made from the 4K source");
        std::ifstream shader(root + "/src/GoldenHour.metal.h");
        std::stringstream text; text << shader.rdbuf();
        std::smatch m;
        std::string s = text.str();
        bool found = std::regex_search(s, m, std::regex(R"(pearlGoldenSourceSun = float3\(([-0-9.]+)f, ([-0-9.]+)f, ([-0-9.]+)f\))"));
        check(found, "shader declares the source sun");
        if (found) for (int i = 0; i < 3; ++i) check(std::abs(std::stof(m[i + 1]) - h.sun[i]) < 1e-6f, "shader source sun matches the asset header");
        check(s.find("1.0f - smoothstep(0.17f, 0.325f, sunY)") != std::string::npos &&
              golden::fullBelow == .17f && golden::noneFrom == .325f, "shader and C++ blend edges agree");
        check(h.sun[1] > .1f && h.sun[1] < .16f, "photographed sun is a low sun");
        double mean = 0;
        for (size_t i = 0; i < rgba.size(); i += 4) mean += halfToFloat(rgba[i + 2]);
        mean /= rgba.size() / 4;
        check(mean > .07 && mean < .1, "asset blue mean on the trial exposure");
    }
    if (failures) { std::fprintf(stderr, "%d twilight checks failed\n", failures); return 1; }
    return 0;
}
