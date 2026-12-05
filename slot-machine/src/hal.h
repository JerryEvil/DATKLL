// hal.h — Lớp trừu tượng giao tiếp GPIO độc lập phần cứng.

#pragma once

#include <stdint.h>

namespace slot {

enum class PinDir : uint8_t { kInput, kOutput, kInputPullup };

// Giao diện cơ sở cho điều khiển chân GPIO
class Gpio {
 public:
  virtual void pinMode(uint8_t pin, PinDir dir) = 0;
  virtual void write(uint8_t pin, bool level) = 0;
  virtual bool read(uint8_t pin) = 0;
  virtual ~Gpio() = default;
};

}  // namespace slot
