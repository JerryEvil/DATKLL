// rng_lfsr.h — Bộ tạo số giả ngẫu nhiên dùng 3 thanh ghi LFSR 16-bit độc lập.

#pragma once

#include <stdint.h>

namespace slot {

enum class CharSet : uint8_t { kDigits = 0, kDemo, kHex, kCount };

// Trả về tên bộ ký tự đang chọn
const char* charSetName(CharSet cs);

// Thanh ghi dịch hồi tiếp tuyến tính 16-bit (đa thức x^16 + x^14 + x^13 + x^11 + 1)
class Lfsr16 {
 public:
  static constexpr uint16_t kDefaultSeed = 0xACE1u;

  explicit Lfsr16(uint16_t seed = kDefaultSeed);

  // Nạp giá trị khởi tạo khác 0 cho thanh ghi
  void seed(uint16_t s);

  // Dịch một bước và trả về trạng thái 16-bit kế tiếp
  uint16_t next();

  // Trả về trạng thái 16-bit hiện tại
  uint16_t state() const { return state_; }

 private:
  uint16_t state_;
};

// Bộ sinh ký tự độc lập cho 3 guồng quay D1, D2, D3
class ReelRng {
 public:
  ReelRng();

  // Khởi tạo 3 seed khác 0 và khác nhau cho 3 guồng
  void seed(uint16_t s0, uint16_t s1, uint16_t s2);

  // Sinh ký tự kế tiếp cho guồng được chỉ định theo bộ ký tự
  char nextChar(uint8_t reel, CharSet charset);

  // Trả về trạng thái LFSR hiện tại của một guồng
  uint16_t reelState(uint8_t reel) const { return reels_[reel % 3u].state(); }

 private:
  Lfsr16 reels_[3];
};

}  // namespace slot
