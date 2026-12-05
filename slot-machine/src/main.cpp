// main.cpp — Điểm vào chính điều phối nút nhấn, FSM trò chơi, hiển thị, LED và âm thanh I2S.

#include <Arduino.h>
#include <esp_system.h>
#include <string.h>

#include "audio_i2s.h"
#include "config.h"
#include "console.h"
#include "diag_v1729.h"
#include "display_7seg_v1729.h"
#include "fsm_game.h"
#include "hal_esp32.h"
#include "input_buttons.h"
#include "led_fx.h"
#include "rng_lfsr.h"
#include "tft_ui.h"

using namespace slot;

namespace {

constexpr uint8_t kButtonCount = static_cast<uint8_t>(ButtonId::kButtonCount);

Display7Seg display(kDisplayConfig, espGpio(), pins::kDisplayDio, pins::kDisplaySclk,
                    pins::kDisplayRclk);
ButtonPanel buttons;
V1729Diag diag(display);
ReelRng rng;
SlotGame game(rng);
LedFx leds(espGpio());
TftUi tft_ui;
AudioI2s audio_out;

uint32_t g_last_tick_ms = 0;
char g_last_7seg[5] = {'\0', '\0', '\0', '\0', '\0'};
uint8_t g_last_dp = 0xFFu;
GameState g_logged_state = GameState::kIdle;
uint32_t g_last_step_counter = 0;
uint32_t g_last_tick_sound_ms = 0;

// Khởi tạo seed cho 3 thanh ghi LFSR từ bộ tạo số ngẫu nhiên phần cứng ESP32-S3
void seedRngFromHardware() {
  const uint32_t r0 = esp_random();
  const uint32_t r1 = esp_random();
  rng.seed(uint16_t(r0), uint16_t(r0 >> 16), uint16_t(r1 ^ (r1 >> 16)));
}

// In thông tin cấu hình phần cứng và các phím lệnh Serial khi khởi động
void printBanner() {
  consolePrintln("");
  consolePrintln("===============================================");
  consolePrintln(" SLOT MACHINE - ESP32-S3");
  consolePrintln("===============================================");
  consolePrintf("V1729: DIO=%u SCLK=%u RCLK=%u\r\n", unsigned(pins::kDisplayDio),
                unsigned(pins::kDisplaySclk), unsigned(pins::kDisplayRclk));
  consolePrintf("Buttons (%s, %s): MODE/CHAR=%u SPIN=%u RESET=%u\r\n",
                pins::kButtonActiveLow ? "active-LOW" : "active-HIGH",
                pins::kButtonUseInternalPullup ? "INPUT_PULLUP" : "INPUT",
                unsigned(pins::kButton[0]), unsigned(pins::kButton[1]),
                unsigned(pins::kButton[2]));
  consolePrintf("LEDs: GREEN=%u YELLOW=%u RED=%u\r\n", unsigned(pins::kLedGreen),
                unsigned(pins::kLedYellow), unsigned(pins::kLedRed));
  consolePrintf("TFT ST7789: SCK=%u MOSI=%u CS=%u DC=%u RST=%u\r\n", unsigned(pins::kTftSck),
                unsigned(pins::kTftMosi), unsigned(pins::kTftCs), unsigned(pins::kTftDc),
                unsigned(pins::kTftRst));
  consolePrintf("Audio I2S: BCLK=%u LRC=%u DIN=%u (%s, vol=%u%%)\r\n",
                unsigned(pins::kI2sBclk), unsigned(pins::kI2sLrc), unsigned(pins::kI2sDin),
                audio_out.isReady() ? "OK" : "FAILED", unsigned(audio_out.volumePct()));
  consolePrintf("Gameplay: LuckyBoost=%u%%\r\n", unsigned(game.luckyWinPercent()));
  consolePrintln(
      "Serial: 'h'=diag ('5' exit) | 'r'=rotate TFT | 't'=test sound | '+'/'-'=vol | 'l'=lucky");
}

// Đọc hàng đợi sự kiện từ 3 nút nhấn và chuyển tới máy trạng thái trò chơi
void handleButtons(uint32_t now_ms) {
  for (uint8_t i = 0; i < kButtonCount; ++i) {
    const ButtonId id = static_cast<ButtonId>(i);
    Button& btn = buttons.button(id);
    for (ButtonEvent event = btn.popEvent(); event != ButtonEvent::kNone;
         event = btn.popEvent()) {
      switch (event) {
        case ButtonEvent::kPress:
          consolePrintf("[%8lu ms] %-9s PRESS\r\n", (unsigned long)now_ms, buttonName(id));
          if (id == ButtonId::kModeChar) {
            game.onModePress(now_ms);
            consolePrintf("  -> %s | CharSet=%s\r\n", gameModeName(game.mode()),
                          charSetName(game.charSet()));
          } else if (id == ButtonId::kSpin) {
            game.onSpinPress(now_ms);
          } else if (id == ButtonId::kReset) {
            audio_out.stop();
            game.onResetPress(now_ms);
            consolePrintln("  -> RESET to IDLE");
          }
          break;

        case ButtonEvent::kLongPress:
          consolePrintf("[%8lu ms] %-9s LONG_PRESS\r\n", (unsigned long)now_ms, buttonName(id));
          if (id == ButtonId::kModeChar) {
            game.onModeLongPress(now_ms);
            consolePrintf("  -> CharSet=%s\r\n", charSetName(game.charSet()));
          }
          break;

        case ButtonEvent::kRelease:
          consolePrintf("[%8lu ms] %-9s RELEASE (held %lu ms)\r\n", (unsigned long)now_ms,
                        buttonName(id), (unsigned long)btn.heldMs(now_ms));
          if (id == ButtonId::kSpin) {
            game.onSpinRelease(now_ms);
          }
          break;

        case ButtonEvent::kNone:
          break;
      }
    }
  }
}

// Ghi nhận chuyển trạng thái game để kích hoạt âm thanh và in nhật ký Serial
void logStateChanges(uint32_t now_ms) {
  if (game.state() == g_logged_state) {
    return;
  }
  g_logged_state = game.state();
  if (g_logged_state == GameState::kEffect) {
    if (game.outcome() == Outcome::kWin) {
      audio_out.playWin();
    } else {
      audio_out.playLose();
    }
    consolePrintf("[%8lu ms] RESULT: %c %c %c -> %s (spins=%lu, wins=%lu)\r\n",
                  (unsigned long)now_ms, game.reel(0), game.reel(1), game.reel(2),
                  outcomeName(game.outcome()), (unsigned long)game.totalSpins(),
                  (unsigned long)game.totalWins());
  } else {
    consolePrintf("[%8lu ms] STATE: %s\r\n", (unsigned long)now_ms, gameStateName(g_logged_state));
  }
}

// Chỉ cập nhật LED 7 đoạn V1729 khi nội dung hiển thị thay đổi
void sync7Seg(uint32_t now_ms) {
  char text[5];
  uint8_t dp_mask = 0;
  game.format7Seg(now_ms, text, dp_mask);
  if (strcmp(text, g_last_7seg) != 0 || dp_mask != g_last_dp) {
    display.write(text, dp_mask);
    memcpy(g_last_7seg, text, sizeof(g_last_7seg));
    g_last_dp = dp_mask;
  }
}

}  // namespace

// Khởi tạo toàn bộ ngoại vi và trạng thái ban đầu của hệ thống
void setup() {
  consoleBegin(115200);
  seedRngFromHardware();
  leds.begin();
  display.begin();
  buttons.begin(espGpio());
  tft_ui.begin();
  audio_out.begin();
  game.reset(millis());
  g_logged_state = game.state();
  g_last_step_counter = game.stepCounter();
  sync7Seg(millis());
  leds.update(game, millis());
  tft_ui.render(game, millis());
  printBanner();
}

// Vòng lặp chính không chặn theo chu kỳ lấy mẫu 5 ms
void loop() {
  const uint32_t now_ms = millis();
  if (now_ms - g_last_tick_ms < timing::kTickMs) {
    delay(1);
    return;
  }
  g_last_tick_ms = now_ms;

  buttons.update(espGpio(), now_ms);
  handleButtons(now_ms);

  const int key = consoleRead();
  if (key == 'r' || key == 'R') {
    const uint8_t rot = tft_ui.cycleRotation();
    consolePrintf("[TFT] rotation = %u\r\n", unsigned(rot));
  } else if (key == 't' || key == 'T') {
    audio_out.playWin();
    consolePrintln("[AUDIO] test WIN melody");
  } else if (key == '+' || key == '=') {
    consolePrintf("[AUDIO] volume = %u%%\r\n", unsigned(audio_out.adjustVolume(+5)));
  } else if (key == '-' || key == '_') {
    consolePrintf("[AUDIO] volume = %u%%\r\n", unsigned(audio_out.adjustVolume(-5)));
  } else if (key == 'l' || key == 'L') {
    const uint8_t next = game.luckyWinPercent() > 0u ? 0u : gameplay::kLuckyWinPercent;
    game.setLuckyWinPercent(next);
    consolePrintf("[GAME] Lucky boost = %u%%\r\n", unsigned(game.luckyWinPercent()));
  } else {
    diag.handleKey(key, now_ms);
  }
  diag.tick(now_ms);

  game.update(now_ms);
  logStateChanges(now_ms);

  if (game.stepCounter() != g_last_step_counter) {
    g_last_step_counter = game.stepCounter();
    if ((game.state() == GameState::kSpinning || game.state() == GameState::kDecel) &&
        (now_ms - g_last_tick_sound_ms >= 50u)) {
      audio_out.playTick();
      g_last_tick_sound_ms = now_ms;
    }
  }

  if (!diag.ownsDisplay()) {
    sync7Seg(now_ms);
  } else {
    g_last_7seg[0] = '\0';
  }

  leds.update(game, now_ms);
  tft_ui.render(game, now_ms);
}
