// hal_esp32.h — Khai báo lớp GPIO phần cứng ESP32.

#pragma once

#include "hal.h"

namespace slot {

// Trả về đối tượng GPIO dùng chung trên ESP32
Gpio& espGpio();

}  // namespace slot
