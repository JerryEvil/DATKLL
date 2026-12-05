// config.h — Định nghĩa chân GPIO, thông số thời gian, hiển thị, âm thanh và gameplay.

#pragma once

#include <stdint.h>

namespace slot {

// Phân bổ chân GPIO trên ESP32-S3
namespace pins {

// LED 7 đoạn 4 số V1729 (4 x 74HC595)
constexpr uint8_t kDisplayDio = 4;
constexpr uint8_t kDisplaySclk = 5;
constexpr uint8_t kDisplayRclk = 6;

// Ba nút nhấn điều khiển (MODE/CHAR, SPIN, RESET)
constexpr uint8_t kButtonCount = 3;
constexpr uint8_t kButton[kButtonCount] = {7, 8, 11};
constexpr bool kButtonActiveLow = false;
constexpr bool kButtonUseInternalPullup = false;

// Ba LED đơn hiệu ứng (Xanh lá, Vàng, Đỏ)
constexpr uint8_t kLedCount = 3;
constexpr uint8_t kLedGreen = 2;
constexpr uint8_t kLedYellow = 17;
constexpr uint8_t kLedRed = 18;
constexpr uint8_t kLed[kLedCount] = {kLedGreen, kLedYellow, kLedRed};

// Màn hình TFT 1.54" ST7789 (SPI)
constexpr uint8_t kTftSck = 13;
constexpr uint8_t kTftMosi = 14;
constexpr uint8_t kTftCs = 15;
constexpr uint8_t kTftDc = 16;
constexpr uint8_t kTftRst = 21;

// Khuếch đại âm thanh I2S MAX98357A
constexpr uint8_t kI2sBclk = 38;
constexpr uint8_t kI2sLrc = 39;
constexpr uint8_t kI2sDin = 40;

}  // namespace pins

// Hằng số thời gian cho nút nhấn, các chế độ quay và hiệu ứng (ms)
namespace timing {
constexpr uint32_t kTickMs = 5;
constexpr uint32_t kDebounceMs = 20;
constexpr uint32_t kLongPressMs = 1200;
constexpr uint32_t kMode1SpinMs = 2500;
constexpr uint32_t kMode1StopStepMs = 400;
constexpr uint32_t kMode1PeriodMs = 70;
constexpr uint32_t kMode2PeriodMs = 70;
constexpr uint32_t kMode3StartPeriodMs = 200;
constexpr uint32_t kMode3MinPeriodMs = 25;
constexpr uint32_t kMode3StopPeriodMs = 220;
constexpr uint32_t kMode3AccelStepMs = 15;
constexpr uint32_t kMode3DecelStepMs = 15;
constexpr uint32_t kEffectDurationMs = 2200;
constexpr uint32_t kLedBlinkMs = 180;
constexpr uint32_t kTftMinRedrawMs = 45;
}  // namespace timing

// Thông số màn hình TFT ST7789
namespace tft {
constexpr uint16_t kWidth = 240;
constexpr uint16_t kHeight = 240;
constexpr uint8_t kDefaultRotation = 2;
}  // namespace tft

// Thông số âm thanh I2S
namespace audio {
constexpr uint32_t kSampleRate = 16000;
constexpr uint8_t kDefaultVolumePct = 25;
constexpr uint8_t kMaxVolumePct = 60;
}  // namespace audio

// Tham số tỉ lệ thắng của trò chơi
namespace gameplay {
constexpr uint8_t kLuckyWinPercent = 25;
}  // namespace gameplay

// Định danh từng đoạn của LED 7 đoạn
enum Seg : uint8_t { SEG_A = 0, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G, SEG_DP, SEG_COUNT };

// Cấu hình ánh xạ phần cứng của module V1729
struct DisplayConfig {
  uint8_t bit_of_seg[SEG_COUNT];
  uint8_t frame_pos_of_digit[4];
  bool active_low;
};

constexpr DisplayConfig kDisplayConfig = {
    {0, 1, 2, 3, 4, 5, 6, 7},
    {3, 2, 1, 0},
    true,
};

}  // namespace slot
