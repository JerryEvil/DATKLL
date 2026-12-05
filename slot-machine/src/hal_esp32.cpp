// hal_esp32.cpp — Hiện thực lớp GPIO trên nền tảng Arduino ESP32.

#include "hal_esp32.h"

#include <Arduino.h>

namespace slot {
namespace {

class GpioEsp32 final : public Gpio {
 public:
  void pinMode(uint8_t pin, PinDir dir) override {
    uint8_t mode = INPUT;
    if (dir == PinDir::kOutput) {
      mode = OUTPUT;
    } else if (dir == PinDir::kInputPullup) {
      mode = INPUT_PULLUP;
    }
    ::pinMode(pin, mode);
  }

  void write(uint8_t pin, bool level) override { ::digitalWrite(pin, level ? HIGH : LOW); }

  bool read(uint8_t pin) override { return ::digitalRead(pin) != LOW; }
};

}  // namespace

Gpio& espGpio() {
  static GpioEsp32 gpio;
  return gpio;
}

}  // namespace slot
