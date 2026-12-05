// main.cpp — Trình chạy toàn bộ bộ kiểm thử đơn vị trên máy tính.

#include "harness.h"

int main() {
  testhost::Results r;
  std::printf("[display_7seg_v1729]\n");
  testhost::runDisplayTests(r);
  std::printf("[input_buttons]\n");
  testhost::runInputTests(r);
  std::printf("[rng_lfsr]\n");
  testhost::runRngTests(r);
  std::printf("[fsm_game + led_fx]\n");
  testhost::runFsmTests(r);
  std::printf("\n%d checks, %d failure(s)\n", r.checks, r.failures);
  return r.failures == 0 ? 0 : 1;
}
