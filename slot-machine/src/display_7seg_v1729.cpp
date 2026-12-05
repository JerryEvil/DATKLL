// display_7seg_v1729.cpp — Hiện thực driver module LED 7 đoạn 4 số V1729.

#include "display_7seg_v1729.h"

namespace slot {
namespace {

constexpr uint8_t kA = segMask(SEG_A);
constexpr uint8_t kB = segMask(SEG_B);
constexpr uint8_t kC = segMask(SEG_C);
constexpr uint8_t kD = segMask(SEG_D);
constexpr uint8_t kE = segMask(SEG_E);
constexpr uint8_t kF = segMask(SEG_F);
constexpr uint8_t kG = segMask(SEG_G);

struct Glyph {
  char ch;
  uint8_t segs;
};

constexpr Glyph kGlyphs[] = {
    {'0', kA | kB | kC | kD | kE | kF},      {'1', kB | kC},
    {'2', kA | kB | kD | kE | kG},           {'3', kA | kB | kC | kD | kG},
    {'4', kB | kC | kF | kG},                {'5', kA | kC | kD | kF | kG},
    {'6', kA | kC | kD | kE | kF | kG},      {'7', kA | kB | kC},
    {'8', kA | kB | kC | kD | kE | kF | kG}, {'9', kA | kB | kC | kD | kF | kG},
    {'A', kA | kB | kC | kE | kF | kG},      {'B', kC | kD | kE | kF | kG},
    {'b', kC | kD | kE | kF | kG},           {'C', kA | kD | kE | kF},
    {'c', kD | kE | kG},                     {'D', kB | kC | kD | kE | kG},
    {'d', kB | kC | kD | kE | kG},           {'E', kA | kD | kE | kF | kG},
    {'F', kA | kE | kF | kG},                {'G', kA | kC | kD | kE | kF},
    {'H', kB | kC | kE | kF | kG},           {'h', kC | kE | kF | kG},
    {'I', kB | kC},                          {'J', kB | kC | kD | kE},
    {'L', kD | kE | kF},                     {'n', kC | kE | kG},
    {'o', kC | kD | kE | kG},                {'P', kA | kB | kE | kF | kG},
    {'q', kA | kB | kC | kF | kG},           {'r', kE | kG},
    {'S', kA | kC | kD | kF | kG},           {'t', kD | kE | kF | kG},
    {'U', kB | kC | kD | kE | kF},           {'u', kC | kD | kE},
    {'y', kB | kC | kD | kF | kG},           {'-', kG},
    {'_', kD},                               {'=', kD | kG},
    {' ', 0},
};

}  // namespace

uint8_t glyphToSegs(char ch) {
  for (const Glyph& glyph : kGlyphs) {
    if (glyph.ch == ch) {
      return glyph.segs;
    }
  }
  return kNoSegments;
}

uint8_t segsToByte(const DisplayConfig& cfg, uint8_t segs) {
  uint8_t value = 0;
  for (uint8_t s = 0; s < SEG_COUNT; ++s) {
    if (((segs >> s) & 1u) != 0 && cfg.bit_of_seg[s] < 8) {
      value = uint8_t(value | (1u << cfg.bit_of_seg[s]));
    }
  }
  return cfg.active_low ? uint8_t(~value) : value;
}

void buildFrame(const DisplayConfig& cfg, const uint8_t segs[4], uint8_t out_frame[4]) {
  for (uint8_t pos = 0; pos < 4; ++pos) {
    out_frame[pos] = segsToByte(cfg, kNoSegments);
  }
  for (uint8_t digit = 0; digit < 4; ++digit) {
    const uint8_t pos = cfg.frame_pos_of_digit[digit];
    if (pos < 4) {
      out_frame[pos] = segsToByte(cfg, segs[digit]);
    }
  }
}

Display7Seg::Display7Seg(const DisplayConfig& cfg, Gpio& gpio, uint8_t pin_dio, uint8_t pin_sclk,
                         uint8_t pin_rclk)
    : cfg_(cfg),
      gpio_(gpio),
      pin_dio_(pin_dio),
      pin_sclk_(pin_sclk),
      pin_rclk_(pin_rclk) {}

void Display7Seg::begin() {
  gpio_.pinMode(pin_dio_, PinDir::kOutput);
  gpio_.pinMode(pin_sclk_, PinDir::kOutput);
  gpio_.pinMode(pin_rclk_, PinDir::kOutput);
  gpio_.write(pin_sclk_, false);
  gpio_.write(pin_rclk_, false);
  gpio_.write(pin_dio_, false);
  clear();
}

void Display7Seg::send(const uint8_t frame[4]) {
  gpio_.write(pin_rclk_, false);
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t value = frame[i];
    for (int8_t bit = 7; bit >= 0; --bit) {
      gpio_.write(pin_dio_, ((value >> bit) & 1u) != 0);
      gpio_.write(pin_sclk_, true);
      gpio_.write(pin_sclk_, false);
    }
  }
  gpio_.write(pin_rclk_, true);
  gpio_.write(pin_rclk_, false);
}

void Display7Seg::clear() { write("    "); }

void Display7Seg::write(const char* text) { write(text, 0); }

void Display7Seg::write(const char* text, uint8_t dp_mask) {
  if (text == nullptr) {
    clear();
    return;
  }
  uint8_t segs[4];
  const char* cursor = text;
  for (uint8_t digit = 0; digit < 4; ++digit) {
    const char ch = (cursor != nullptr && *cursor != '\0') ? *cursor++ : ' ';
    const uint8_t dp = ((dp_mask >> digit) & 1u) != 0 ? segMask(SEG_DP) : 0;
    segs[digit] = uint8_t(glyphToSegs(ch) | dp);
  }
  uint8_t frame[4];
  buildFrame(cfg_, segs, frame);
  send(frame);
}

void Display7Seg::writeRawFrame(const uint8_t frame[4]) { send(frame); }

}  // namespace slot
