// tft_ui.h — Giao diện hiển thị phụ trên màn hình TFT ST7789 240x240 (SPI).

#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <stdint.h>

#include "config.h"
#include "fsm_game.h"

namespace slot {

// Lớp vẽ trạng thái, 3 guồng số, thanh tốc độ và lịch sử lên màn hình TFT
class TftUi {
 public:
  TftUi();

  // Khởi tạo giao tiếp SPI và vẽ khung giao diện nền
  void begin();

  // Xoay màn hình thêm 90 độ và vẽ lại toàn bộ
  uint8_t cycleRotation();

  // Cập nhật các vùng thay đổi trên màn hình TFT theo trạng thái game
  void render(const SlotGame& game, uint32_t now_ms);

  // Trả về góc xoay màn hình hiện tại (0..3)
  uint8_t rotation() const { return rotation_; }

 private:
  void drawStaticChrome();
  void drawHeader(const SlotGame& game);
  void drawReels(const SlotGame& game);
  void drawBanner(const SlotGame& game);
  void drawHistory(const SlotGame& game);

  Adafruit_ST7789 tft_;
  uint8_t rotation_ = tft::kDefaultRotation;
  bool force_full_ = true;

  GameState last_state_ = GameState::kIdle;
  GameMode last_mode_ = GameMode::kMode1;
  CharSet last_charset_ = CharSet::kDigits;
  Outcome last_outcome_ = Outcome::kNone;
  char last_reels_[3] = {'\0', '\0', '\0'};
  uint8_t last_locked_mask_ = 0xFFu;
  uint32_t last_total_spins_ = 0xFFFFFFFFu;
  uint32_t last_period_ms_ = 0xFFFFFFFFu;
  uint32_t last_draw_ms_ = 0;
};

}  // namespace slot
