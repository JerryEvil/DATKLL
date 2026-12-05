// led_fx.cpp — Hiện thực hiệu ứng 3 LED đơn cho các trạng thái chờ, quay, thắng và thua.

#include "led_fx.h"

#include "config.h"

namespace slot {

uint8_t computeLedMask(const SlotGame& game, uint32_t now_ms) {
  switch (game.state()) {
    case GameState::kIdle:
      return 0b010u;

    case GameState::kSpinning:
    case GameState::kDecel:
      return uint8_t(1u << (game.stepCounter() % pins::kLedCount));

    case GameState::kResult:
    case GameState::kEffect: {
      const uint32_t elapsed = now_ms - game.effectStartMs();
      if (game.outcome() == Outcome::kWin) {
        const uint32_t phase = elapsed / timing::kLedBlinkMs;
        return (phase % 2u == 0u) ? 0b001u : 0b000u;
      }
      return (elapsed < 1000u && ((elapsed / 250u) % 2u == 0u)) ? 0b100u : 0b000u;
    }

    default:
      return 0b000u;
  }
}

LedFx::LedFx(Gpio& gpio) : gpio_(gpio) {}

void LedFx::begin() {
  for (uint8_t i = 0; i < pins::kLedCount; ++i) {
    gpio_.pinMode(pins::kLed[i], PinDir::kOutput);
    gpio_.write(pins::kLed[i], false);
  }
  current_mask_ = 0xFFu;
  setMask(0b000u);
}

void LedFx::setMask(uint8_t mask) {
  const uint8_t clipped = uint8_t(mask & 0b111u);
  if (clipped == current_mask_) {
    return;
  }
  for (uint8_t i = 0; i < pins::kLedCount; ++i) {
    gpio_.write(pins::kLed[i], ((clipped >> i) & 1u) != 0u);
  }
  current_mask_ = clipped;
}

void LedFx::update(const SlotGame& game, uint32_t now_ms) {
  setMask(computeLedMask(game, now_ms));
}

}  // namespace slot
