// test_fsm.cpp — Kiểm thử máy trạng thái 3 chế độ, hiển thị, lịch sử và 3 LED.

#include "harness.h"

#include <cstdint>
#include <cstring>

#include "fake_gpio.h"
#include "fsm_game.h"
#include "led_fx.h"

using namespace slot;
using testhost::Results;

namespace {

void advanceGame(SlotGame& game, uint32_t& now, uint32_t duration_ms) {
  for (uint32_t t = 0; t < duration_ms; t += timing::kTickMs) {
    now += timing::kTickMs;
    game.update(now);
  }
}

// Kiểm tra chu trình quay tự động và dừng tuần tự của Mode 1
void testMode1StaggeredStopAndCycle(Results& r) {
  ReelRng rng;
  rng.seed(0x1111u, 0x2222u, 0x3333u);
  SlotGame game(rng);
  uint32_t now = 1000;
  game.reset(now);

  CHECK(game.state() == GameState::kIdle);
  CHECK(game.mode() == GameMode::kMode1);

  game.onSpinPress(now);
  CHECK(game.state() == GameState::kSpinning);
  game.onSpinRelease(now + 50);
  CHECK(game.state() == GameState::kSpinning);

  advanceGame(game, now, timing::kMode1SpinMs);
  CHECK(game.state() == GameState::kDecel);
  CHECK(game.isReelLocked(0));
  CHECK(!game.isReelLocked(1));
  CHECK(!game.isReelLocked(2));

  advanceGame(game, now, timing::kMode1StopStepMs);
  CHECK(game.state() == GameState::kDecel);
  CHECK(game.isReelLocked(0));
  CHECK(game.isReelLocked(1));
  CHECK(!game.isReelLocked(2));

  advanceGame(game, now, timing::kMode1StopStepMs);
  CHECK(game.state() == GameState::kEffect);
  CHECK(game.isReelLocked(2));
  CHECK(game.outcome() == Outcome::kWin || game.outcome() == Outcome::kLose);
  CHECK(game.totalSpins() == 1u);

  advanceGame(game, now, timing::kEffectDurationMs);
  CHECK(game.state() == GameState::kIdle);
}

// Kiểm tra giữ quay và dừng ngay khi thả nút của Mode 2
void testMode2HoldAndImmediateStop(Results& r) {
  ReelRng rng;
  rng.seed(0x4321u, 0x8765u, 0x1357u);
  SlotGame game(rng);
  uint32_t now = 1000;
  game.reset(now);
  game.setLuckyWinPercent(0);

  game.onModePress(now);
  CHECK(game.mode() == GameMode::kMode2);

  game.onSpinPress(now);
  CHECK(game.state() == GameState::kSpinning);
  advanceGame(game, now, 350);
  CHECK(game.state() == GameState::kSpinning);

  const char d0 = game.reel(0);
  const char d1 = game.reel(1);
  const char d2 = game.reel(2);
  game.onSpinRelease(now);
  CHECK(game.state() == GameState::kEffect);
  CHECK(game.reel(0) == d0 && game.reel(1) == d1 && game.reel(2) == d2);
  CHECK(game.totalSpins() == 1u);
}

// Kiểm tra tăng tốc khi giữ và giảm tốc khi thả nút của Mode 3
void testMode3AccelAndDecel(Results& r) {
  ReelRng rng;
  rng.seed(0xAAAAu, 0x5555u, 0x9999u);
  SlotGame game(rng);
  uint32_t now = 1000;
  game.reset(now);

  game.onModePress(now);
  game.onModePress(now);
  CHECK(game.mode() == GameMode::kMode3);

  game.onSpinPress(now);
  CHECK(game.periodMs() == timing::kMode3StartPeriodMs);

  advanceGame(game, now, 2500);
  CHECK(game.state() == GameState::kSpinning);
  CHECK(game.periodMs() == timing::kMode3MinPeriodMs);

  game.onSpinRelease(now);
  CHECK(game.state() == GameState::kDecel);
  advanceGame(game, now, 3000);
  CHECK(game.state() == GameState::kEffect || game.state() == GameState::kIdle);
  CHECK(game.totalSpins() == 1u);
}

// Kiểm tra phân định thắng/thua, dấu chấm phân cách và nhấp nháy LED 7 đoạn
void testWinLoseAndFormat7Seg(Results& r) {
  ReelRng rng;
  rng.seed(0x1001u, 0x2002u, 0x3003u);
  SlotGame game(rng);
  uint32_t now = 1000;
  game.reset(now);

  game.onModePress(now);
  game.onModeLongPress(now);
  CHECK(game.charSet() == CharSet::kDemo);

  char text[5];
  uint8_t dp = 0;
  game.format7Seg(now, text, dp);
  CHECK(text[3] == '2');
  CHECK(dp == 0b1100u);

  bool saw_win = false;
  bool saw_lose = false;
  for (int i = 0; i < 120 && !(saw_win && saw_lose); ++i) {
    game.onSpinPress(now);
    advanceGame(game, now, 80);
    game.onSpinRelease(now);
    CHECK(game.state() == GameState::kEffect);
    const bool match = (game.reel(0) == game.reel(1)) && (game.reel(1) == game.reel(2));
    if (match) {
      CHECK(game.outcome() == Outcome::kWin);
      game.format7Seg(now, text, dp);
      CHECK(text[0] == game.reel(0) && text[1] == game.reel(1) && text[2] == game.reel(2));
      CHECK(text[3] == '2');
      CHECK(dp == 0b1100u);
      game.format7Seg(now + timing::kLedBlinkMs, text, dp);
      CHECK(text[0] == ' ' && text[1] == ' ' && text[2] == ' ' && text[3] == '2');
      CHECK(dp == 0b1000u);
      saw_win = true;
    } else {
      CHECK(game.outcome() == Outcome::kLose);
      game.format7Seg(now, text, dp);
      CHECK(text[0] == game.reel(0) && text[1] == game.reel(1) && text[2] == game.reel(2));
      CHECK(text[3] == '2');
      CHECK(dp == 0b1100u);
      game.format7Seg(now + timing::kLedBlinkMs, text, dp);
      CHECK(text[0] == game.reel(0) && text[1] == game.reel(1) && text[2] == game.reel(2));
      CHECK(text[3] == '2');
      CHECK(dp == 0b1100u);
      saw_lose = true;
    }
    advanceGame(game, now, timing::kEffectDurationMs);
  }
  CHECK(saw_win);
  CHECK(saw_lose);
  CHECK(game.historyCount() >= 2u && game.historyCount() <= SlotGame::kMaxHistory);
}

// Kiểm tra khóa chuyển chế độ khi đang quay và xử lý RESET từ mọi trạng thái
void testEdgeCasesAndReset(Results& r) {
  ReelRng rng;
  rng.seed(0x1234u, 0x5678u, 0x9ABCu);
  SlotGame game(rng);
  uint32_t now = 1000;
  game.reset(now);

  char text[5];
  uint8_t dp = 0;
  game.format7Seg(now, text, dp);
  CHECK(dp == 0b0100u);

  game.onModePress(now);
  game.onModeLongPress(now);
  game.onModeLongPress(now);
  CHECK(game.charSet() == CharSet::kHex);

  game.format7Seg(now, text, dp);
  CHECK(dp == 0b1100u);

  game.onSpinPress(now);
  game.onModePress(now);
  game.onModeLongPress(now);
  CHECK(game.mode() == GameMode::kMode2);
  CHECK(game.charSet() == CharSet::kHex);

  game.onSpinRelease(now);
  CHECK(game.state() == GameState::kEffect);
  game.onSpinPress(now + 100);
  CHECK(game.state() == GameState::kEffect);

  game.onResetPress(now + 200);
  CHECK(game.state() == GameState::kIdle);
  CHECK(game.totalSpins() == 0u);
  CHECK(game.historyCount() == 0u);
}

// Kiểm tra mặt nạ điều khiển 3 LED ở trạng thái chờ và đang quay
void testLedEffects(Results& r) {
  ReelRng rng;
  rng.seed(0x2468u, 0x1357u, 0x9BDFu);
  SlotGame game(rng);
  FakeGpio gpio;
  LedFx leds(gpio);

  uint32_t now = 1000;
  leds.begin();
  game.reset(now);

  leds.update(game, now);
  CHECK(leds.currentMask() == 0b010u);

  game.onModePress(now);
  game.onSpinPress(now);
  leds.update(game, now);
  const uint8_t m0 = leds.currentMask();
  CHECK(m0 == 0b001u || m0 == 0b010u || m0 == 0b100u);
  advanceGame(game, now, timing::kMode2PeriodMs);
  leds.update(game, now);
  CHECK(leds.currentMask() != m0);
}

// Kiểm tra cơ chế tỉ lệ thắng Lucky Boost trên Mode 1 và Mode 2
void testLuckyBoost(Results& r) {
  ReelRng rng;
  rng.seed(0x1357u, 0x2468u, 0xABCDu);
  SlotGame game(rng);
  uint32_t now = 1000;
  game.reset(now);

  CHECK(game.luckyWinPercent() == gameplay::kLuckyWinPercent);

  game.onModePress(now);
  bool seen_digit[10] = {};
  uint8_t distinct_win_digits = 0;
  for (int i = 0; i < 200; ++i) {
    game.onSpinPress(now);
    advanceGame(game, now, 80);
    game.onSpinRelease(now);
    CHECK(game.state() == GameState::kEffect);
    if (game.outcome() == Outcome::kWin) {
      const char d = game.reel(0);
      CHECK(game.reel(1) == d && game.reel(2) == d);
      if (d >= '0' && d <= '9' && !seen_digit[d - '0']) {
        seen_digit[d - '0'] = true;
        ++distinct_win_digits;
      }
    }
    advanceGame(game, now, timing::kEffectDurationMs);
  }
  CHECK(game.totalWins() >= 25u && game.totalWins() <= 85u);
  CHECK(distinct_win_digits >= 3u);

  game.onResetPress(now);
  game.onModePress(now);
  game.onModePress(now);
  CHECK(game.mode() == GameMode::kMode1);
  game.setLuckyWinPercent(100);
  game.onSpinPress(now);
  advanceGame(game, now, timing::kMode1SpinMs);
  CHECK(game.state() == GameState::kDecel);
  const char d1 = game.reel(0);
  advanceGame(game, now, timing::kMode1StopStepMs);
  CHECK(game.reel(1) == d1);
  advanceGame(game, now, timing::kMode1StopStepMs);
  CHECK(game.state() == GameState::kEffect);
  CHECK(game.reel(2) == d1);
  CHECK(game.outcome() == Outcome::kWin);
}

}  // namespace

namespace testhost {

void runFsmTests(Results& r) {
  testMode1StaggeredStopAndCycle(r);
  testMode2HoldAndImmediateStop(r);
  testMode3AccelAndDecel(r);
  testWinLoseAndFormat7Seg(r);
  testEdgeCasesAndReset(r);
  testLedEffects(r);
  testLuckyBoost(r);
}

}  // namespace testhost
