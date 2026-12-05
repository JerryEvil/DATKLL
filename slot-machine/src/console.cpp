// console.cpp — Hiện thực giao tiếp Serial song song trên ESP32-S3.

#include "console.h"

#include <stdarg.h>

#include <Arduino.h>

#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Firmware Slot Machine requires ESP32-S3"
#endif

#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
#define SLOT_USB_SERIAL Serial
#define SLOT_UART_SERIAL Serial0
#else
#define SLOT_USB_SERIAL SerialUSB
#define SLOT_UART_SERIAL Serial
#endif

namespace slot {
namespace {

constexpr uint32_t kUsbWaitMs = 1500;
constexpr uint32_t kUsbWaitStepMs = 10;
constexpr size_t kLineBufferSize = 192;

template <typename Fn>
void forEachPort(Fn fn) {
  fn(SLOT_USB_SERIAL);
  fn(SLOT_UART_SERIAL);
}

}  // namespace

void consoleBegin(uint32_t uart_baud) {
  SLOT_UART_SERIAL.begin(uart_baud);
  SLOT_USB_SERIAL.begin(uart_baud);
  for (uint32_t waited = 0; waited < kUsbWaitMs && !static_cast<bool>(SLOT_USB_SERIAL);
       waited += kUsbWaitStepMs) {
    delay(kUsbWaitStepMs);
  }
}

void consolePrint(const char* text) {
  if (text == nullptr) {
    return;
  }
  forEachPort([&text](Stream& port) { port.print(text); });
}

void consolePrintln(const char* text) {
  consolePrint(text);
  forEachPort([](Stream& port) { port.println(); });
}

void consolePrintf(const char* format, ...) {
  char buffer[kLineBufferSize];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  consolePrint(buffer);
}

int consoleRead() {
  if (SLOT_USB_SERIAL.available() > 0) {
    return SLOT_USB_SERIAL.read();
  }
  if (SLOT_UART_SERIAL.available() > 0) {
    return SLOT_UART_SERIAL.read();
  }
  return -1;
}

}  // namespace slot
