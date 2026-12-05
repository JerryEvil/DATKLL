// diag_v1729.h — Menu kiểm tra phần cứng module LED 7 đoạn V1729 qua Serial.

#pragma once

#include <stdint.h>

#include "display_7seg_v1729.h"

namespace slot {

// Quản lý các chế độ test đoạn và thứ tự digit của V1729
class V1729Diag {
 public:
  explicit V1729Diag(Display7Seg& display) : display_(display) {}

  // In danh sách phím lệnh chẩn đoán ra Serial
  static void printHelp();

  // Xử lý ký tự điều khiển nhận được từ Serial
  void handleKey(int key, uint32_t now_ms);

  // Cập nhật các bước test tự động theo thời gian
  void tick(uint32_t now_ms);

  // Cho biết menu chẩn đoán đang chiếm quyền hiển thị hay không
  bool ownsDisplay() const { return owns_display_; }

 private:
  enum class Step : uint8_t { kNone, kWalkBits, kCountDigits };

  void showBit(uint8_t bit_index);
  void showDigitEverywhere(char ch);
  void stopAutoStep() { step_ = Step::kNone; }

  Display7Seg& display_;
  Step step_ = Step::kNone;
  uint8_t index_ = 0;
  uint32_t t_step_ = 0;
  bool owns_display_ = false;
};

}  // namespace slot
