// led_fx.h — Điều khiển hiệu ứng 3 LED đơn (Xanh lá, Vàng, Đỏ) theo trạng thái game.

#pragma once

#include <stdint.h>

#include "fsm_game.h"
#include "hal.h"

namespace slot {

// Tính mặt nạ 3 bit cho 3 LED dựa trên trạng thái và thời điểm hiện tại
uint8_t computeLedMask(const SlotGame& game, uint32_t now_ms);

// Lớp xuất hiệu ứng ra 3 chân LED qua giao diện GPIO
class LedFx {
 public:
  explicit LedFx(Gpio& gpio);

  // Cấu hình 3 chân LED là ngõ ra và tắt ban đầu
  void begin();

  // Cập nhật hiệu ứng 3 LED theo trạng thái trò chơi
  void update(const SlotGame& game, uint32_t now_ms);

  // Ghi trực tiếp mặt nạ 3 bit ra 3 LED
  void setMask(uint8_t mask);

  // Trả về mặt nạ LED đang hiển thị
  uint8_t currentMask() const { return current_mask_; }

 private:
  Gpio& gpio_;
  uint8_t current_mask_ = 0xFFu;
};

}  // namespace slot
