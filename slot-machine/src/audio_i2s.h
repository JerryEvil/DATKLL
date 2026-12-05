// audio_i2s.h — Tổng hợp và phát âm thanh qua giao tiếp I2S (MAX98357A).

#pragma once

#include <ESP_I2S.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdint.h>

#include "config.h"

namespace slot {

// Lớp tổng hợp sóng sin PCM 16-bit không chặn vòng lặp chính trên task FreeRTOS riêng
class AudioI2s {
 public:
  enum class SoundId : uint8_t { kNone = 0, kTick, kWin, kLose };

  // Khởi tạo bus I2S và tác vụ phát âm thanh nền
  bool begin();

  // Phát chuỗi nốt nhạc thông báo thắng
  void playWin();

  // Phát chuỗi nốt trầm thông báo thua
  void playLose();

  // Phát tiếng tick ngắn khi các guồng đang quay
  void playTick();

  // Dừng phát âm thanh ngay lập tức
  void stop();

  // Tăng hoặc giảm âm lượng phần mềm theo bước delta_pct
  uint8_t adjustVolume(int8_t delta_pct);

  // Trả về mức âm lượng hiện tại (%)
  uint8_t volumePct() const { return volume_pct_; }

  // Kiểm tra I2S đã khởi tạo thành công hay chưa
  bool isReady() const { return ready_; }

 private:
  static void taskEntry(void* arg);
  void taskLoop();
  void enqueue(SoundId sound);
  void playTone(uint16_t freq_hz, uint16_t duration_ms, uint32_t seq);
  void writeSilence(uint16_t duration_ms);

  I2SClass i2s_;
  TaskHandle_t task_handle_ = nullptr;
  bool ready_ = false;
  volatile uint8_t volume_pct_ = audio::kDefaultVolumePct;
  volatile SoundId pending_sound_ = SoundId::kNone;
  volatile SoundId active_sound_ = SoundId::kNone;
  volatile uint32_t cmd_seq_ = 0;
};

}  // namespace slot
