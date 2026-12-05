// fsm_game.cpp — Hiện thực máy trạng thái 3 chế độ quay và xử lý kết quả.

#include "fsm_game.h"

namespace slot {

const char* gameStateName(GameState state) {
  switch (state) {
    case GameState::kIdle:
      return "IDLE";
    case GameState::kSpinning:
      return "SPINNING";
    case GameState::kDecel:
      return "DECEL";
    case GameState::kResult:
      return "RESULT";
    case GameState::kEffect:
      return "EFFECT";
    default:
      return "?";
  }
}

const char* gameModeName(GameMode mode) {
  switch (mode) {
    case GameMode::kMode1:
      return "MODE 1";
    case GameMode::kMode2:
      return "MODE 2";
    case GameMode::kMode3:
      return "MODE 3";
    default:
      return "?";
  }
}

const char* outcomeName(Outcome outcome) {
  switch (outcome) {
    case Outcome::kWin:
      return "WIN";
    case Outcome::kLose:
      return "LOSE";
    case Outcome::kNone:
    default:
      return "NONE";
  }
}

SlotGame::SlotGame(ReelRng& rng) : rng_(rng) {}

uint32_t SlotGame::initialPeriodForMode(GameMode mode) const {
  switch (mode) {
    case GameMode::kMode3:
      return timing::kMode3StartPeriodMs;
    case GameMode::kMode2:
      return timing::kMode2PeriodMs;
    case GameMode::kMode1:
    default:
      return timing::kMode1PeriodMs;
  }
}

void SlotGame::setLuckyWinPercent(uint8_t pct) {
  lucky_win_percent_ = pct > 100u ? 100u : pct;
}

void SlotGame::reset(uint32_t now_ms) {
  (void)now_ms;
  state_ = GameState::kIdle;
  reels_[0] = '0';
  reels_[1] = '0';
  reels_[2] = '0';
  outcome_ = Outcome::kNone;
  locked_mask_ = 0;
  lucky_spin_ = false;
  active_charset_ = charset_;
  period_ms_ = initialPeriodForMode(mode_);
  ++ui_version_;
}

void SlotGame::onModePress(uint32_t now_ms) {
  (void)now_ms;
  if (state_ != GameState::kIdle) {
    return;
  }
  switch (mode_) {
    case GameMode::kMode1:
      mode_ = GameMode::kMode2;
      break;
    case GameMode::kMode2:
      mode_ = GameMode::kMode3;
      break;
    case GameMode::kMode3:
    default:
      mode_ = GameMode::kMode1;
      break;
  }
  period_ms_ = initialPeriodForMode(mode_);
  ++ui_version_;
}

void SlotGame::onModeLongPress(uint32_t now_ms) {
  (void)now_ms;
  if (state_ != GameState::kIdle) {
    return;
  }
  const uint8_t next =
      uint8_t((static_cast<uint8_t>(charset_) + 1u) % static_cast<uint8_t>(CharSet::kCount));
  charset_ = static_cast<CharSet>(next);
  active_charset_ = charset_;
  ++ui_version_;
}

void SlotGame::onSpinPress(uint32_t now_ms) {
  if (state_ != GameState::kIdle) {
    return;
  }
  active_charset_ = charset_;
  lucky_spin_ =
      (lucky_win_percent_ > 0u) && ((rng_.reelState(0) % 100u) < lucky_win_percent_);
  state_ = GameState::kSpinning;
  outcome_ = Outcome::kNone;
  locked_mask_ = 0;
  period_ms_ = initialPeriodForMode(mode_);
  t_spin_start_ = now_ms;
  t_last_step_ = now_ms;
  stepUnlockedReels();
}

void SlotGame::onSpinRelease(uint32_t now_ms) {
  if (state_ != GameState::kSpinning) {
    return;
  }
  if (mode_ == GameMode::kMode2) {
    if (lucky_spin_) {
      reels_[1] = reels_[0];
      reels_[2] = reels_[0];
    }
    locked_mask_ = 0b111u;
    enterResult(now_ms);
  } else if (mode_ == GameMode::kMode3) {
    state_ = GameState::kDecel;
    t_last_step_ = now_ms;
    ++ui_version_;
  }
}

void SlotGame::onResetPress(uint32_t now_ms) {
  total_spins_ = 0;
  total_wins_ = 0;
  history_count_ = 0;
  reset(now_ms);
}

void SlotGame::stepUnlockedReels() {
  for (uint8_t i = 0; i < 3u; ++i) {
    if ((locked_mask_ & uint8_t(1u << i)) == 0u) {
      reels_[i] = rng_.nextChar(i, active_charset_);
    }
  }
  ++step_counter_;
  ++ui_version_;
}

void SlotGame::enterResult(uint32_t now_ms) {
  lucky_spin_ = false;
  state_ = GameState::kResult;
  const bool win = (reels_[0] == reels_[1]) && (reels_[1] == reels_[2]);
  outcome_ = win ? Outcome::kWin : Outcome::kLose;

  ++total_spins_;
  if (win) {
    ++total_wins_;
  }

  for (uint8_t i = kMaxHistory - 1u; i > 0u; --i) {
    history_[i] = history_[i - 1u];
  }
  history_[0].digits[0] = reels_[0];
  history_[0].digits[1] = reels_[1];
  history_[0].digits[2] = reels_[2];
  history_[0].mode = mode_;
  history_[0].outcome = outcome_;
  if (history_count_ < kMaxHistory) {
    ++history_count_;
  }

  state_ = GameState::kEffect;
  t_effect_start_ = now_ms;
  ++ui_version_;
}

void SlotGame::update(uint32_t now_ms) {
  switch (state_) {
    case GameState::kIdle:
      break;

    case GameState::kSpinning:
      if (now_ms - t_last_step_ >= period_ms_) {
        t_last_step_ = now_ms;
        stepUnlockedReels();
        if (mode_ == GameMode::kMode3) {
          if (period_ms_ > timing::kMode3MinPeriodMs + timing::kMode3AccelStepMs) {
            period_ms_ -= timing::kMode3AccelStepMs;
          } else {
            period_ms_ = timing::kMode3MinPeriodMs;
          }
        }
      }
      if (mode_ == GameMode::kMode1 && now_ms - t_spin_start_ >= timing::kMode1SpinMs) {
        state_ = GameState::kDecel;
        locked_mask_ = 0b001u;
        t_decel_mark_ = now_ms;
        ++ui_version_;
      }
      break;

    case GameState::kDecel:
      if (mode_ == GameMode::kMode1) {
        if (now_ms - t_last_step_ >= period_ms_) {
          t_last_step_ = now_ms;
          stepUnlockedReels();
        }
        if (locked_mask_ == 0b001u && now_ms - t_decel_mark_ >= timing::kMode1StopStepMs) {
          if (lucky_spin_) {
            reels_[1] = reels_[0];
          }
          locked_mask_ = 0b011u;
          t_decel_mark_ = now_ms;
          ++ui_version_;
        } else if (locked_mask_ == 0b011u && now_ms - t_decel_mark_ >= timing::kMode1StopStepMs) {
          if (lucky_spin_) {
            reels_[2] = reels_[0];
          }
          locked_mask_ = 0b111u;
          enterResult(now_ms);
        }
      } else if (mode_ == GameMode::kMode3) {
        if (now_ms - t_last_step_ >= period_ms_) {
          t_last_step_ = now_ms;
          period_ms_ += timing::kMode3DecelStepMs;
          if (period_ms_ >= timing::kMode3StopPeriodMs) {
            if (lucky_spin_) {
              reels_[1] = reels_[0];
              reels_[2] = reels_[0];
            }
            locked_mask_ = 0b111u;
            enterResult(now_ms);
          } else {
            stepUnlockedReels();
          }
        }
      }
      break;

    case GameState::kResult:
      enterResult(now_ms);
      break;

    case GameState::kEffect:
      if (now_ms - t_effect_start_ >= timing::kEffectDurationMs) {
        state_ = GameState::kIdle;
        ++ui_version_;
      }
      break;
  }
}

void SlotGame::format7Seg(uint32_t now_ms, char out_text[5], uint8_t& out_dp_mask) const {
  const bool win_blank = (state_ == GameState::kEffect) && (outcome_ == Outcome::kWin) &&
                         (((now_ms - t_effect_start_) / timing::kLedBlinkMs) % 2u != 0u);
  if (win_blank) {
    out_text[0] = ' ';
    out_text[1] = ' ';
    out_text[2] = ' ';
  } else {
    out_text[0] = reels_[0];
    out_text[1] = reels_[1];
    out_text[2] = reels_[2];
  }
  out_text[3] = static_cast<char>('0' + static_cast<uint8_t>(mode_));
  out_text[4] = '\0';

  const CharSet cs = (state_ == GameState::kIdle) ? charset_ : active_charset_;
  uint8_t dp = win_blank ? 0u : 0b0100u;
  if (cs != CharSet::kDigits) {
    dp = uint8_t(dp | 0b1000u);
  }
  out_dp_mask = dp;
}

}  // namespace slot
