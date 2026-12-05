// fake_gpio.h — Lớp giả lập GPIO và thanh ghi dịch 4 x 74HC595 phục vụ kiểm thử.

#pragma once

#include <cstdint>

#include "hal.h"

using slot::Gpio;
using slot::PinDir;

// Mô phỏng mức chân GPIO và chuỗi 32-bit của 4 IC 74HC595
class FakeGpio final : public Gpio {
 public:
  static constexpr uint8_t kPinCount = 64;

  bool level[kPinCount] = {};
  PinDir mode[kPinCount] = {};

  uint8_t pin_dio = 0;
  uint8_t pin_clock = 0;
  uint8_t pin_latch = 0;

  uint32_t shift_chain = 0;
  uint32_t clock_edges = 0;
  uint32_t latch_edges = 0;
  uint32_t clock_edges_at_latch = 0;
  uint32_t latched = 0;
  uint32_t dio_changes_while_clock_high = 0;

  void pinMode(uint8_t pin, PinDir dir) override {
    if (pin < kPinCount) {
      mode[pin] = dir;
    }
  }

  bool read(uint8_t pin) override { return pin < kPinCount ? level[pin] : true; }

  void write(uint8_t pin, bool value) override {
    if (pin >= kPinCount) {
      return;
    }
    const bool old = level[pin];
    level[pin] = value;
    if (pin == pin_clock) {
      if (!old && value) {
        shift_chain = (shift_chain << 1) | (level[pin_dio] ? 1u : 0u);
        ++clock_edges;
      }
    } else if (pin == pin_dio) {
      if (level[pin_clock]) {
        ++dio_changes_while_clock_high;
      }
    } else if (pin == pin_latch) {
      if (!old && value) {
        latched = shift_chain;
        ++latch_edges;
        clock_edges_at_latch = clock_edges;
      }
    }
  }

  // Trả về byte ở vị trí pos (0..3) trong chuỗi đã chốt
  uint8_t frameByte(uint8_t pos) const {
    return uint8_t((latched >> (8u * (3u - pos))) & 0xFFu);
  }
};
