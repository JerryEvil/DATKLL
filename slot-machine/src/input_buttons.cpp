// input_buttons.cpp — Hiện thực FSM chống dội cho các nút nhấn điều khiển.

#include "input_buttons.h"

namespace slot {

const char* buttonName(ButtonId id) {
  switch (id) {
    case ButtonId::kModeChar:
      return "MODE/CHAR";
    case ButtonId::kSpin:
      return "SPIN";
    case ButtonId::kReset:
      return "RESET";
    default:
      return "?";
  }
}

void Button::push(ButtonEvent event) {
  if (queue_count_ < kEventQueueSize) {
    queue_[uint8_t((queue_head_ + queue_count_) % kEventQueueSize)] = event;
    ++queue_count_;
  }
}

ButtonEvent Button::popEvent() {
  if (queue_count_ == 0) {
    return ButtonEvent::kNone;
  }
  const ButtonEvent event = queue_[queue_head_];
  queue_head_ = uint8_t((queue_head_ + 1) % kEventQueueSize);
  --queue_count_;
  return event;
}

void Button::update(uint32_t now_ms, bool raw_pressed) {
  switch (state_) {
    case State::kIdle:
      if (raw_pressed) {
        state_ = State::kDebounceDown;
        t_mark_ = now_ms;
      }
      break;

    case State::kDebounceDown:
      if (!raw_pressed) {
        state_ = State::kIdle;
      } else if (now_ms - t_mark_ >= timing::kDebounceMs) {
        state_ = State::kHeld;
        t_down_ = t_mark_;
        long_fired_ = false;
        push(ButtonEvent::kPress);
      }
      break;

    case State::kHeld:
      if (raw_pressed) {
        if (!long_fired_ && now_ms - t_down_ >= timing::kLongPressMs) {
          long_fired_ = true;
          push(ButtonEvent::kLongPress);
        }
      } else {
        state_ = State::kDebounceUp;
        t_mark_ = now_ms;
        t_up_ = now_ms;
      }
      break;

    case State::kDebounceUp:
      if (raw_pressed) {
        state_ = State::kHeld;
      } else if (now_ms - t_mark_ >= timing::kDebounceMs) {
        state_ = State::kIdle;
        push(ButtonEvent::kRelease);
      }
      break;
  }
}

uint32_t Button::heldMs(uint32_t now_ms) const {
  switch (state_) {
    case State::kHeld:
      return now_ms - t_down_;
    case State::kDebounceUp:
    case State::kIdle:
      return t_up_ - t_down_;
    case State::kDebounceDown:
      return 0;
  }
  return 0;
}

void ButtonPanel::begin(Gpio& gpio) {
  const PinDir dir = pins::kButtonUseInternalPullup ? PinDir::kInputPullup : PinDir::kInput;
  for (uint8_t i = 0; i < static_cast<uint8_t>(ButtonId::kButtonCount); ++i) {
    gpio.pinMode(pins::kButton[i], dir);
  }
}

void ButtonPanel::update(Gpio& gpio, uint32_t now_ms) {
  for (uint8_t i = 0; i < static_cast<uint8_t>(ButtonId::kButtonCount); ++i) {
    const bool level = gpio.read(pins::kButton[i]);
    const bool raw_pressed = pins::kButtonActiveLow ? !level : level;
    buttons_[i].update(now_ms, raw_pressed);
  }
}

}  // namespace slot
