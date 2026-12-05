// diag_v1729.cpp — Hiện thực các bài test kiểm tra phần cứng V1729 qua Serial.

#include "diag_v1729.h"

#include "console.h"

namespace slot {
namespace {

constexpr uint32_t kWalkBitPeriodMs = 1500;
constexpr uint32_t kCountPeriodMs = 600;

uint8_t singleBitByte(const DisplayConfig& cfg, uint8_t bit_index) {
  const uint8_t one = uint8_t(1u << bit_index);
  return cfg.active_low ? uint8_t(~one) : one;
}

void fillFrame(uint8_t frame[4], uint8_t value) {
  for (uint8_t i = 0; i < 4; ++i) {
    frame[i] = value;
  }
}

}  // namespace

void V1729Diag::printHelp() {
  consolePrintln("");
  consolePrintln("===== V1729 DIAGNOSTIC MENU =====");
  consolePrintln("  0 : all segments OFF");
  consolePrintln("  1 : all segments ON (a b c d e f g dp)");
  consolePrintln("  2 : walk bit Q0..Q7 (1.5 s each)");
  consolePrintln("  3 : count 0..9 on every digit (0.6 s each)");
  consolePrintln("  4 : digit order check (frame byte p shows p+1)");
  consolePrintln("  5 : exit diagnostic mode");
  consolePrintln("  h : show this menu");
  consolePrintln("=================================");
}

void V1729Diag::showBit(uint8_t bit_index) {
  uint8_t frame[4];
  fillFrame(frame, singleBitByte(display_.config(), bit_index));
  display_.writeRawFrame(frame);
  consolePrintf("[TEST 2] bit Q%u active\r\n", unsigned(bit_index));
}

void V1729Diag::showDigitEverywhere(char ch) {
  const uint8_t segs[4] = {glyphToSegs(ch), glyphToSegs(ch), glyphToSegs(ch), glyphToSegs(ch)};
  uint8_t frame[4];
  buildFrame(display_.config(), segs, frame);
  display_.writeRawFrame(frame);
  consolePrintf("[TEST 3] digit '%c'\r\n", ch);
}

void V1729Diag::handleKey(int key, uint32_t now_ms) {
  if (key == '\r' || key == '\n') {
    return;
  }
  const DisplayConfig& cfg = display_.config();
  uint8_t frame[4];
  switch (key) {
    case '0':
      stopAutoStep();
      owns_display_ = true;
      fillFrame(frame, segsToByte(cfg, kNoSegments));
      display_.writeRawFrame(frame);
      consolePrintln("[TEST 0] all segments OFF");
      break;

    case '1':
      stopAutoStep();
      owns_display_ = true;
      fillFrame(frame, segsToByte(cfg, kAllSegments));
      display_.writeRawFrame(frame);
      consolePrintln("[TEST 1] all segments ON");
      break;

    case '2':
      step_ = Step::kWalkBits;
      index_ = 0;
      t_step_ = now_ms;
      owns_display_ = true;
      showBit(index_);
      break;

    case '3':
      step_ = Step::kCountDigits;
      index_ = 0;
      t_step_ = now_ms;
      owns_display_ = true;
      showDigitEverywhere('0');
      break;

    case '4': {
      stopAutoStep();
      owns_display_ = true;
      for (uint8_t pos = 0; pos < 4; ++pos) {
        frame[pos] = segsToByte(cfg, glyphToSegs(static_cast<char>('1' + pos)));
      }
      display_.writeRawFrame(frame);
      consolePrintln("[TEST 4] frame byte p shows digit p+1");
      break;
    }

    case '5':
      stopAutoStep();
      owns_display_ = false;
      display_.write("1234");
      consolePrintln("[DIAG] exited diagnostic mode");
      break;

    case 'h':
    case 'H':
    case '?':
      printHelp();
      break;

    default:
      break;
  }
}

void V1729Diag::tick(uint32_t now_ms) {
  if (step_ == Step::kNone) {
    return;
  }
  const bool walking = step_ == Step::kWalkBits;
  const uint32_t period = walking ? kWalkBitPeriodMs : kCountPeriodMs;
  if (now_ms - t_step_ < period) {
    return;
  }
  t_step_ = now_ms;
  const uint8_t count = walking ? 8 : 10;
  index_ = uint8_t((index_ + 1u) % count);
  if (walking) {
    showBit(index_);
  } else {
    showDigitEverywhere(static_cast<char>('0' + index_));
  }
}

}  // namespace slot
