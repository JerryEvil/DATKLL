// input_buttons.h — Đọc và chống dội bằng FSM cho 3 nút nhấn điều khiển.

#pragma once

#include <stdint.h>

#include "config.h"
#include "hal.h"

namespace slot {

enum class ButtonId : uint8_t { kModeChar = 0, kSpin, kReset, kButtonCount };
static_assert(static_cast<uint8_t>(ButtonId::kButtonCount) == pins::kButtonCount,
              "pins::kButton size mismatch");

enum class ButtonEvent : uint8_t { kNone = 0, kPress, kLongPress, kRelease };

// Trả về tên chuỗi của từng nút nhấn
const char* buttonName(ButtonId id);

// FSM chống dội và phát sự kiện cho một nút nhấn
class Button {
 public:
  enum class State : uint8_t { kIdle, kDebounceDown, kHeld, kDebounceUp };

  // Cập nhật trạng thái nút theo chu kỳ lấy mẫu
  void update(uint32_t now_ms, bool raw_pressed);

  // Lấy sự kiện tiếp theo từ hàng đợi sự kiện
  ButtonEvent popEvent();

  // Kiểm tra nút có đang được giữ hay không
  bool isHeld() const { return state_ == State::kHeld; }

  // Trả về trạng thái FSM hiện tại của nút
  State state() const { return state_; }

  // Trả về thời gian giữ nút tính bằng mili-giây
  uint32_t heldMs(uint32_t now_ms) const;

 private:
  void push(ButtonEvent event);

  static constexpr uint8_t kEventQueueSize = 4;

  State state_ = State::kIdle;
  uint32_t t_mark_ = 0;
  uint32_t t_down_ = 0;
  uint32_t t_up_ = 0;
  bool long_fired_ = false;
  ButtonEvent queue_[kEventQueueSize] = {};
  uint8_t queue_head_ = 0;
  uint8_t queue_count_ = 0;
};

// Quản lý cụm 3 nút MODE/CHAR, SPIN và RESET
class ButtonPanel {
 public:
  // Khởi tạo chế độ chân cho cả 3 nút nhấn
  void begin(Gpio& gpio);

  // Đọc tín hiệu GPIO và cập nhật chống dội cho cả 3 nút
  void update(Gpio& gpio, uint32_t now_ms);

  // Truy cập đối tượng nút theo ButtonId
  Button& button(ButtonId id) { return buttons_[static_cast<uint8_t>(id)]; }
  const Button& button(ButtonId id) const { return buttons_[static_cast<uint8_t>(id)]; }

 private:
  Button buttons_[static_cast<uint8_t>(ButtonId::kButtonCount)];
};

}  // namespace slot
