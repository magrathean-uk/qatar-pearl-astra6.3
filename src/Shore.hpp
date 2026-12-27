#pragma once
// Coastal water guide (docs/Shore.md). Portable C++26, shared by tools/coast and the Metal loader.
// File: 32-byte little-endian header, then width*height RG8 texels, row 0 at z0 (north), column 0 at x0 (west).
// R = shelf: 0 open water .. 1 bare sand showing through (art direction, not surveyed depth).
// G = enclosure: 0 open Gulf .. 1 canal, marina basin or inland water (keep the existing calm colour there).
#include <cstdint>
#include <cstring>
namespace pearl::shore {
constexpr char kMagic[8] = {'P', 'S', 'H', 'O', 'R', 'E', '0', '1'};
constexpr uint32_t kVersion = 1, kWidth = 3072, kHeight = 2240;
constexpr float kX0 = -4220.f, kZ0 = -3420.f, kCell = 2.56f;   // covers x [-4220, 3644.32), z [-3420, 2314.4)
constexpr uint64_t kBytes = 32ull + uint64_t(kWidth) * kHeight * 2;
struct Header {
  char magic[8];
  uint32_t version, width, height;
  float x0, z0, cell;
};
static_assert(sizeof(Header) == 32);
inline Header makeHeader() {
  Header h{};
  std::memcpy(h.magic, kMagic, 8);
  h.version = kVersion; h.width = kWidth; h.height = kHeight; h.x0 = kX0; h.z0 = kZ0; h.cell = kCell;
  return h;
}
// The shader hard-codes the same grid, so a file is accepted only when it matches exactly.
inline bool valid(const Header& h, uint64_t fileBytes) {
  return std::memcmp(h.magic, kMagic, 8) == 0 && h.version == kVersion && h.width == kWidth && h.height == kHeight &&
         h.x0 == kX0 && h.z0 == kZ0 && h.cell == kCell && fileBytes == kBytes;
}
}  // namespace pearl::shore
