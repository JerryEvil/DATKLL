// tft_ui.cpp — Hiện thực giao diện hiển thị trên màn hình TFT ST7789.

#include "tft_ui.h"

#include <SPI.h>
#include <stdio.h>

namespace slot {
namespace {

constexpr uint16_t kColorBg = ST77XX_BLACK;
constexpr uint16_t kColorPanel = 0x18E3u;
constexpr uint16_t kColorBorder = 0x4228u;
constexpr uint16_t kColorMuted = 0x9CD3u;
constexpr uint16_t kColorDarkGreen = 0x0320u;
constexpr uint16_t kColorDarkRed = 0x6000u;

uint8_t lockedMaskOf(const SlotGame& game) {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 3u; ++i) {
    if (game.isReelLocked(i)) {
      mask = uint8_t(mask | (1u << i));
    }
  }
  return mask;
}

uint16_t reelBorderColor(const SlotGame& game, uint8_t idx) {
  if (game.state() == GameState::kEffect || game.state() == GameState::kResult) {
    return (game.outcome() == Outcome::kWin) ? ST77XX_GREEN : ST77XX_RED;
  }
  if (game.state() == GameState::kSpinning || game.state() == GameState::kDecel) {
    return game.isReelLocked(idx) ? ST77XX_GREEN : ST77XX_YELLOW;
  }
  return kColorBorder;
}

}  // namespace

TftUi::TftUi() : tft_(&SPI, pins::kTftCs, pins::kTftDc, pins::kTftRst) {}

void TftUi::begin() {
  SPI.begin(pins::kTftSck, -1, pins::kTftMosi, pins::kTftCs);
  tft_.init(tft::kWidth, tft::kHeight);
  tft_.setRotation(rotation_);
  tft_.setTextWrap(false);
  force_full_ = true;
  drawStaticChrome();
}

uint8_t TftUi::cycleRotation() {
  rotation_ = uint8_t((rotation_ + 1u) % 4u);
  tft_.setRotation(rotation_);
  force_full_ = true;
  drawStaticChrome();
  return rotation_;
}

void TftUi::drawStaticChrome() {
  tft_.fillScreen(kColorBg);
  tft_.fillRect(0, 0, tft::kWidth, 34, kColorPanel);
  tft_.drawFastHLine(0, 34, tft::kWidth, kColorBorder);
  tft_.setTextSize(1);
  tft_.setTextColor(ST77XX_CYAN);
  tft_.setCursor(8, 13);
  tft_.print("SLOT MACHINE");

  tft_.drawFastHLine(8, 173, 224, kColorBorder);
}

void TftUi::drawHeader(const SlotGame& game) {
  tft_.fillRoundRect(98, 6, 62, 22, 4, ST77XX_BLUE);
  tft_.setTextSize(1);
  tft_.setTextColor(ST77XX_WHITE);
  tft_.setCursor(110, 13);
  tft_.print(gameModeName(game.mode()));

  const CharSet cs = (game.state() == GameState::kIdle) ? game.charSet() : game.activeCharSet();
  const uint16_t cs_bg = (cs == CharSet::kDemo) ? ST77XX_ORANGE
                         : (cs == CharSet::kHex) ? ST77XX_MAGENTA
                                                 : 0x2945u;
  tft_.fillRoundRect(166, 6, 66, 22, 4, cs_bg);
  tft_.setTextColor(ST77XX_WHITE);
  tft_.setCursor(184, 13);
  tft_.print(charSetName(cs));
}

void TftUi::drawReels(const SlotGame& game) {
  constexpr int16_t kBoxW = 70;
  constexpr int16_t kBoxH = 82;
  constexpr int16_t kBoxY = 42;
  constexpr int16_t kBoxX[3] = {10, 85, 160};

  for (uint8_t i = 0; i < 3u; ++i) {
    const uint16_t border = reelBorderColor(game, i);
    tft_.fillRoundRect(kBoxX[i], kBoxY, kBoxW, kBoxH, 8, kColorPanel);
    tft_.drawRoundRect(kBoxX[i], kBoxY, kBoxW, kBoxH, 8, border);
    tft_.drawRoundRect(kBoxX[i] + 1, kBoxY + 1, kBoxW - 2, kBoxH - 2, 7, border);

    const char ch = game.reel(i);
    uint16_t fg = ST77XX_WHITE;
    if (game.state() == GameState::kEffect && game.outcome() == Outcome::kWin) {
      fg = ST77XX_GREEN;
    } else if ((game.state() == GameState::kSpinning || game.state() == GameState::kDecel) &&
               game.isReelLocked(i)) {
      fg = ST77XX_GREEN;
    }
    tft_.setTextSize(5);
    tft_.setTextColor(fg);
    tft_.setCursor(kBoxX[i] + 20, kBoxY + 21);
    tft_.print(ch);
  }
}

void TftUi::drawBanner(const SlotGame& game) {
  constexpr int16_t kY = 132;
  constexpr int16_t kH = 34;

  uint16_t bg = kColorPanel;
  uint16_t border = kColorBorder;
  uint16_t fg = ST77XX_WHITE;
  const char* label = "READY - PRESS SPIN";

  switch (game.state()) {
    case GameState::kSpinning:
      border = ST77XX_YELLOW;
      fg = ST77XX_YELLOW;
      label = (game.mode() == GameMode::kMode3) ? "SPINNING (ACCEL)" : "SPINNING...";
      break;
    case GameState::kDecel:
      border = ST77XX_ORANGE;
      fg = ST77XX_ORANGE;
      label = "SLOWING DOWN...";
      break;
    case GameState::kResult:
    case GameState::kEffect:
      if (game.outcome() == Outcome::kWin) {
        bg = kColorDarkGreen;
        border = ST77XX_GREEN;
        fg = ST77XX_GREEN;
        label = "JACKPOT! WIN!";
      } else {
        bg = kColorDarkRed;
        border = ST77XX_RED;
        fg = ST77XX_WHITE;
        label = "LOSE - TRY AGAIN";
      }
      break;
    case GameState::kIdle:
    default:
      break;
  }

  tft_.fillRoundRect(10, kY, 220, kH, 6, bg);
  tft_.drawRoundRect(10, kY, 220, kH, 6, border);

  tft_.setTextSize(2);
  tft_.setTextColor(fg);
  const int16_t text_y = (game.mode() == GameMode::kMode3 &&
                          (game.state() == GameState::kSpinning || game.state() == GameState::kDecel))
                             ? (kY + 5)
                             : (kY + 9);
  tft_.setCursor(18, text_y);
  tft_.print(label);

  if (game.mode() == GameMode::kMode3 &&
      (game.state() == GameState::kSpinning || game.state() == GameState::kDecel)) {
    const uint32_t span = timing::kMode3StopPeriodMs - timing::kMode3MinPeriodMs;
    const uint32_t clamped = game.periodMs() <= timing::kMode3MinPeriodMs
                                 ? timing::kMode3MinPeriodMs
                                 : (game.periodMs() >= timing::kMode3StopPeriodMs
                                        ? timing::kMode3StopPeriodMs
                                        : game.periodMs());
    const int16_t fill_w =
        int16_t((204u * (timing::kMode3StopPeriodMs - clamped)) / (span > 0u ? span : 1u));
    tft_.fillRect(18, kY + 24, 204, 5, kColorBg);
    if (fill_w > 0) {
      tft_.fillRect(18, kY + 24, fill_w, 5, ST77XX_CYAN);
    }
  }
}

void TftUi::drawHistory(const SlotGame& game) {
  tft_.fillRect(0, 176, tft::kWidth, 64, kColorBg);
  tft_.setTextSize(1);
  tft_.setTextColor(kColorMuted);
  char stats[40];
  snprintf(stats, sizeof(stats), "SPINS: %lu   WINS: %lu", (unsigned long)game.totalSpins(),
           (unsigned long)game.totalWins());
  tft_.setCursor(10, 180);
  tft_.print(stats);

  tft_.setCursor(10, 195);
  tft_.print("RECENT:");

  const uint8_t count = game.historyCount();
  if (count == 0) {
    tft_.setCursor(58, 195);
    tft_.print("(none)");
    return;
  }

  for (uint8_t i = 0; i < count; ++i) {
    const SpinRecord& rec = game.history(i);
    const int16_t col = int16_t(i % 3u);
    const int16_t row = int16_t(i / 3u);
    const int16_t x = int16_t(10 + col * 76);
    const int16_t y = int16_t(209 + row * 14);
    tft_.setTextColor(rec.outcome == Outcome::kWin ? ST77XX_GREEN : kColorMuted);
    tft_.setCursor(x, y);
    char item[12];
    snprintf(item, sizeof(item), "%c%c%c M%u", rec.digits[0], rec.digits[1], rec.digits[2],
             unsigned(rec.mode));
    tft_.print(item);
  }
}

void TftUi::render(const SlotGame& game, uint32_t now_ms) {
  const uint8_t locked = lockedMaskOf(game);
  const bool critical_changed = force_full_ || game.state() != last_state_ ||
                                game.mode() != last_mode_ || game.charSet() != last_charset_ ||
                                game.outcome() != last_outcome_ ||
                                game.totalSpins() != last_total_spins_;
  const bool reels_changed = game.reel(0) != last_reels_[0] || game.reel(1) != last_reels_[1] ||
                             game.reel(2) != last_reels_[2] || locked != last_locked_mask_ ||
                             game.periodMs() != last_period_ms_;

  if (!critical_changed && !reels_changed) {
    return;
  }
  if (!critical_changed && (now_ms - last_draw_ms_ < timing::kTftMinRedrawMs)) {
    return;
  }

  if (force_full_ || game.mode() != last_mode_ || game.charSet() != last_charset_) {
    drawHeader(game);
  }
  if (force_full_ || reels_changed || game.state() != last_state_ ||
      game.outcome() != last_outcome_) {
    drawReels(game);
  }
  if (force_full_ || game.state() != last_state_ || game.outcome() != last_outcome_ ||
      (game.mode() == GameMode::kMode3 && game.periodMs() != last_period_ms_)) {
    drawBanner(game);
  }
  if (force_full_ || game.totalSpins() != last_total_spins_) {
    drawHistory(game);
  }

  force_full_ = false;
  last_state_ = game.state();
  last_mode_ = game.mode();
  last_charset_ = game.charSet();
  last_outcome_ = game.outcome();
  last_reels_[0] = game.reel(0);
  last_reels_[1] = game.reel(1);
  last_reels_[2] = game.reel(2);
  last_locked_mask_ = locked;
  last_total_spins_ = game.totalSpins();
  last_period_ms_ = game.periodMs();
  last_draw_ms_ = now_ms;
}

}  // namespace slot
