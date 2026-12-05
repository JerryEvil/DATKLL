// test_rng.cpp — Kiểm thử bộ sinh số ngẫu nhiên LFSR 16-bit.

#include "harness.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "rng_lfsr.h"

using namespace slot;
using testhost::Results;

namespace {

// Kiểm tra chu kỳ cực đại 65.535 trạng thái khác 0 của LFSR 16-bit
void testFullPeriod65535(Results& r) {
  Lfsr16 lfsr(1u);
  std::vector<uint8_t> seen(65536u, 0u);
  uint32_t steps = 0;
  uint16_t s = lfsr.state();
  while (seen[s] == 0u) {
    seen[s] = 1u;
    ++steps;
    s = lfsr.next();
    if (steps > 65536u) {
      break;
    }
  }
  CHECK(steps == 65535u);
  CHECK(s == 1u);
  CHECK(seen[0] == 0u);
}

// Kiểm tra cơ chế bảo vệ tránh rơi vào trạng thái 0
void testZeroSeedGuard(Results& r) {
  Lfsr16 a(0u);
  CHECK(a.state() != 0u);
  a.seed(0u);
  CHECK(a.state() != 0u);
  CHECK(a.next() != 0u);
}

// Kiểm tra tính độc lập của 3 guồng LFSR
void testThreeReelsIndependent(Results& r) {
  ReelRng rng;
  rng.seed(1u, 1u, 1u);
  CHECK(rng.reelState(0) != rng.reelState(1));
  CHECK(rng.reelState(1) != rng.reelState(2));
  CHECK(rng.reelState(0) != rng.reelState(2));

  bool all_same = true;
  for (int i = 0; i < 20; ++i) {
    const char c0 = rng.nextChar(0, CharSet::kDigits);
    const char c1 = rng.nextChar(1, CharSet::kDigits);
    const char c2 = rng.nextChar(2, CharSet::kDigits);
    if (!(c0 == c1 && c1 == c2)) {
      all_same = false;
    }
  }
  CHECK(!all_same);
}

// Kiểm tra phân bố tần số 10.000 lượt và tính hợp lệ của 3 bộ ký tự
void testDistribution10kAndCharSets(Results& r) {
  ReelRng rng;
  rng.seed(0x1234u, 0x5678u, 0x9ABCu);

  uint32_t counts[10] = {};
  for (int i = 0; i < 10000; ++i) {
    const char ch = rng.nextChar(0, CharSet::kDigits);
    CHECK(ch >= '0' && ch <= '9');
    ++counts[ch - '0'];
  }
  for (int d = 0; d < 10; ++d) {
    CHECK(counts[d] >= 900u && counts[d] <= 1100u);
  }

  bool seen_demo[3] = {};
  for (int i = 0; i < 100; ++i) {
    const char ch = rng.nextChar(1, CharSet::kDemo);
    CHECK(ch == '0' || ch == '7' || ch == '9');
    if (ch == '0') seen_demo[0] = true;
    if (ch == '7') seen_demo[1] = true;
    if (ch == '9') seen_demo[2] = true;
  }
  CHECK(seen_demo[0] && seen_demo[1] && seen_demo[2]);

  for (int i = 0; i < 200; ++i) {
    const char ch = rng.nextChar(2, CharSet::kHex);
    const bool valid = (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F');
    CHECK(valid);
  }
}

}  // namespace

namespace testhost {

void runRngTests(Results& r) {
  testFullPeriod65535(r);
  testZeroSeedGuard(r);
  testThreeReelsIndependent(r);
  testDistribution10kAndCharSets(r);
}

}  // namespace testhost
