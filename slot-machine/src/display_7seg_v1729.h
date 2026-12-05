// display_7seg_v1729.h — Driver điều khiển module LED 7 đoạn 4 số V1729 (4 x 74HC595).

#pragma once

#include <stdint.h>

#include "config.h"
#include "hal.h"

namespace slot {

// Tạo mặt nạ bit cho một đoạn LED
constexpr uint8_t segMask(Seg seg) { return uint8_t(1u << static_cast<uint8_t>(seg)); }

constexpr uint8_t kNoSegments = 0x00;
constexpr uint8_t kAllSegments = 0xFF;

// Chuyển ký tự thành mặt nạ 8 đoạn LED
uint8_t glyphToSegs(char ch);

// Chuyển mặt nạ đoạn thành byte dữ liệu 74HC595 theo cấu hình module
uint8_t segsToByte(const DisplayConfig& cfg, uint8_t segs);

// Đóng khung 4 byte gửi nối tiếp cho 4 digit từ trái sang phải
void buildFrame(const DisplayConfig& cfg, const uint8_t segs[4], uint8_t out_frame[4]);

// Lớp điều khiển module LED 7 đoạn 4 số V1729
class Display7Seg {
 public:
  Display7Seg(const DisplayConfig& cfg, Gpio& gpio, uint8_t pin_dio, uint8_t pin_sclk,
              uint8_t pin_rclk);

  // Khởi tạo 3 chân điều khiển và xóa trắng màn hình
  void begin();

  // Tắt toàn bộ 4 digit
  void clear();

  // Hiển thị tối đa 4 ký tự lên V1729
  void write(const char* text);

  // Hiển thị tối đa 4 ký tự kèm mặt nạ dấu thập phân dp_mask
  void write(const char* text, uint8_t dp_mask);

  // Gửi trực tiếp khung 4 byte ra chuỗi 74HC595
  void writeRawFrame(const uint8_t frame[4]);

  // Trả về cấu hình hiển thị hiện tại
  const DisplayConfig& config() const { return cfg_; }

 private:
  void send(const uint8_t frame[4]);

  const DisplayConfig& cfg_;
  Gpio& gpio_;
  const uint8_t pin_dio_;
  const uint8_t pin_sclk_;
  const uint8_t pin_rclk_;
};

}  // namespace slot
