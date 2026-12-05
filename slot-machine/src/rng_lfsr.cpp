// rng_lfsr.cpp — Hiện thực bộ tạo số giả ngẫu nhiên 3x LFSR 16-bit.

#include "rng_lfsr.h"

namespace slot {
namespace {

constexpr char kDigitsTable[] = "0123456789";
constexpr char kDemoTable[] = "079";
constexpr char kHexTable[] = "0123456789ABCDEF";

uint16_t sanitizeSeed(uint16_t s, uint16_t fallback) {
  return s != 0u ? s : fallback;
}

}  // namespace

const char* charSetName(CharSet cs) {
  switch (cs) {
    case CharSet::kDigits:
      return "0-9";
    case CharSet::kDemo:
      return "DEMO";
    case CharSet::kHex:
      return "HEX";
    default:
      return "?";
  }
}

Lfsr16::Lfsr16(uint16_t seed_val) : state_(sanitizeSeed(seed_val, kDefaultSeed)) {}

void Lfsr16::seed(uint16_t s) { state_ = sanitizeSeed(s, kDefaultSeed); }

uint16_t Lfsr16::next() {
  if (state_ == 0u) {
    state_ = kDefaultSeed;
  }
  const uint16_t bit =
      uint16_t(((state_ >> 0) ^ (state_ >> 2) ^ (state_ >> 3) ^ (state_ >> 5)) & 1u);
  state_ = uint16_t((state_ >> 1) | (bit << 15));
  return state_;
}

ReelRng::ReelRng() : reels_{Lfsr16(0xACE1u), Lfsr16(0xBEEFu), Lfsr16(0xCAFEu)} {}

void ReelRng::seed(uint16_t s0, uint16_t s1, uint16_t s2) {
  const uint16_t a = sanitizeSeed(s0, 0xACE1u);
  uint16_t b = sanitizeSeed(s1, 0xBEEFu);
  if (b == a) {
    b = uint16_t(a ^ 0x5A5Au);
    b = sanitizeSeed(b, 0xBEEFu);
  }
  uint16_t c = sanitizeSeed(s2, 0xCAFEu);
  while (c == a || c == b || c == 0u) {
    c = uint16_t(c + 0x1357u);
  }
  reels_[0].seed(a);
  reels_[1].seed(b);
  reels_[2].seed(c);
}

char ReelRng::nextChar(uint8_t reel, CharSet charset) {
  const uint16_t val = reels_[reel % 3u].next();
  switch (charset) {
    case CharSet::kDemo:
      return kDemoTable[val % 3u];
    case CharSet::kHex:
      return kHexTable[val % 16u];
    case CharSet::kDigits:
    default:
      return kDigitsTable[val % 10u];
  }
}

}  // namespace slot
