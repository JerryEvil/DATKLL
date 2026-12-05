// fsm_game.h — Máy trạng thái trò chơi Slot Machine 5 trạng thái và 3 chế độ quay.

#pragma once

#include <stdint.h>

#include "config.h"
#include "rng_lfsr.h"

namespace slot {

enum class GameState : uint8_t { kIdle = 0, kSpinning, kDecel, kResult, kEffect };

enum class GameMode : uint8_t { kMode1 = 1, kMode2 = 2, kMode3 = 3 };

enum class Outcome : uint8_t { kNone = 0, kWin, kLose };

// Bản ghi kết quả của một lượt quay
struct SpinRecord {
  char digits[3] = {'0', '0', '0'};
  GameMode mode = GameMode::kMode1;
  Outcome outcome = Outcome::kNone;
};

// Trả về tên trạng thái FSM hiện tại
const char* gameStateName(GameState state);

// Trả về tên chế độ quay hiện tại
const char* gameModeName(GameMode mode);

// Trả về tên kết quả lượt quay
const char* outcomeName(Outcome outcome);

// Lớp điều khiển luồng trò chơi, 3 chế độ quay, kiểm tra thắng thua và lịch sử lượt quay
class SlotGame {
 public:
  static constexpr uint8_t kMaxHistory = 5;

  explicit SlotGame(ReelRng& rng);

  // Đưa máy về trạng thái chờ, giữ nguyên chế độ và bộ ký tự hiện tại
  void reset(uint32_t now_ms);

  // Chuyển đổi vòng tròn giữa Mode 1, Mode 2 và Mode 3 khi ở trạng thái chờ
  void onModePress(uint32_t now_ms);

  // Chuyển đổi vòng tròn giữa các bộ ký tự quay khi nhấn giữ ở trạng thái chờ
  void onModeLongPress(uint32_t now_ms);

  // Bắt đầu quay theo chế độ hiện tại
  void onSpinPress(uint32_t now_ms);

  // Xử lý sự kiện nhả nút quay cho Mode 2 và Mode 3
  void onSpinRelease(uint32_t now_ms);

  // Khởi tạo lại trạng thái và thống kê từ mọi trạng thái
  void onResetPress(uint32_t now_ms);

  // Cập nhật máy trạng thái và nhịp quay theo thời gian
  void update(uint32_t now_ms);

  // Thiết lập tỉ lệ hỗ trợ thắng (0..100%)
  void setLuckyWinPercent(uint8_t pct);

  // Trả về tỉ lệ hỗ trợ thắng hiện tại
  uint8_t luckyWinPercent() const { return lucky_win_percent_; }

  // Định dạng chuỗi 4 ký tự và mặt nạ dấu thập phân cho LED 7 đoạn
  void format7Seg(uint32_t now_ms, char out_text[5], uint8_t& out_dp_mask) const;

  GameState state() const { return state_; }
  GameMode mode() const { return mode_; }
  CharSet charSet() const { return charset_; }
  CharSet activeCharSet() const { return active_charset_; }
  Outcome outcome() const { return outcome_; }
  char reel(uint8_t index) const { return reels_[index < 3u ? index : 0u]; }
  bool isReelLocked(uint8_t index) const {
    return index < 3u && ((locked_mask_ & uint8_t(1u << index)) != 0u);
  }
  uint32_t periodMs() const { return period_ms_; }
  uint32_t stepCounter() const { return step_counter_; }
  uint32_t effectStartMs() const { return t_effect_start_; }
  uint32_t totalSpins() const { return total_spins_; }
  uint32_t totalWins() const { return total_wins_; }
  uint8_t historyCount() const { return history_count_; }
  const SpinRecord& history(uint8_t index) const {
    return history_[index < history_count_ ? index : 0u];
  }
  uint32_t uiVersion() const { return ui_version_; }

 private:
  void stepUnlockedReels();
  void enterResult(uint32_t now_ms);
  uint32_t initialPeriodForMode(GameMode mode) const;

  ReelRng& rng_;
  GameState state_ = GameState::kIdle;
  GameMode mode_ = GameMode::kMode1;
  CharSet charset_ = CharSet::kDigits;
  CharSet active_charset_ = CharSet::kDigits;
  Outcome outcome_ = Outcome::kNone;
  char reels_[3] = {'0', '0', '0'};
  uint8_t locked_mask_ = 0;

  uint32_t period_ms_ = timing::kMode1PeriodMs;
  uint32_t t_spin_start_ = 0;
  uint32_t t_last_step_ = 0;
  uint32_t t_decel_mark_ = 0;
  uint32_t t_effect_start_ = 0;

  uint32_t step_counter_ = 0;
  uint32_t total_spins_ = 0;
  uint32_t total_wins_ = 0;
  SpinRecord history_[kMaxHistory] = {};
  uint8_t history_count_ = 0;
  uint32_t ui_version_ = 0;
  uint8_t lucky_win_percent_ = gameplay::kLuckyWinPercent;
  bool lucky_spin_ = false;
};

}  // namespace slot
