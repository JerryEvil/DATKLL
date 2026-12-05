// test_display.cpp — Kiểm thử driver LED 7 đoạn V1729 và giao thức 32-bit.

#include "harness.h"

#include <cstdint>

#include "display_7seg_v1729.h"
#include "fake_gpio.h"

using namespace slot;
using testhost::Results;

namespace {

const DisplayConfig kDefaultCfg = {{0, 1, 2, 3, 4, 5, 6, 7}, {3, 2, 1, 0}, true};

uint8_t segOf(char name) {
  switch (name) {
    case 'a':
      return segMask(SEG_A);
    case 'b':
      return segMask(SEG_B);
    case 'c':
      return segMask(SEG_C);
    case 'd':
      return segMask(SEG_D);
    case 'e':
      return segMask(SEG_E);
    case 'f':
      return segMask(SEG_F);
    case 'g':
      return segMask(SEG_G);
    case 'p':
      return segMask(SEG_DP);
    default:
      return 0;
  }
}

uint8_t maskOf(const char* names) {
  uint8_t result = 0;
  for (const char* p = names; *p != '\0'; ++p) {
    result = uint8_t(result | segOf(*p));
  }
  return result;
}

uint8_t byteOf(char ch) { return segsToByte(kDefaultCfg, glyphToSegs(ch)); }

Display7Seg makeDisplay(FakeGpio& gpio) {
  gpio.pin_dio = pins::kDisplayDio;
  gpio.pin_clock = pins::kDisplaySclk;
  gpio.pin_latch = pins::kDisplayRclk;
  return Display7Seg(kDefaultCfg, gpio, pins::kDisplayDio, pins::kDisplaySclk, pins::kDisplayRclk);
}

// Kiểm tra bảng ánh xạ glyph sang 7 đoạn
void testGlyphTable(Results& r) {
  struct Ref {
    char ch;
    const char* lit;
  };
  const Ref refs[] = {
      {'0', "abcdef"},  {'1', "bc"},     {'2', "abdeg"},  {'3', "abcdg"},
      {'4', "bcfg"},    {'5', "acdfg"},  {'6', "acdefg"}, {'7', "abc"},
      {'8', "abcdefg"}, {'9', "abcdfg"}, {'A', "abcefg"}, {'b', "cdefg"},
      {'C', "adef"},    {'c', "deg"},    {'d', "bcdeg"},  {'E', "adefg"},
      {'F', "aefg"},    {'G', "acdef"},  {'H', "bcefg"},  {'h', "cefg"},
      {'I', "bc"},      {'J', "bcde"},   {'L', "def"},    {'n', "ceg"},
      {'o', "cdeg"},    {'P', "abefg"},  {'q', "abcfg"},  {'r', "eg"},
      {'S', "acdfg"},   {'t', "defg"},   {'U', "bcdef"},  {'u', "cde"},
      {'y', "bcdfg"},   {'-', "g"},      {'_', "d"},      {'=', "dg"},
      {' ', ""},
  };
  for (const Ref& ref : refs) {
    const uint8_t expected = maskOf(ref.lit);
    const uint8_t actual = glyphToSegs(ref.ch);
    ++r.checks;
    if (actual != expected) {
      ++r.failures;
      std::printf("  FAIL glyph '%c': got 0x%02X, expected 0x%02X (%s)\n", ref.ch, actual, expected,
                  ref.lit);
    }
  }

  CHECK(glyphToSegs('?') == 0);
  CHECK(glyphToSegs('z') == 0);
  CHECK(glyphToSegs('\0') == 0);
}

// Kiểm tra bảng mã common-anode cho đủ 16 ký tự hex và ký tự trạng thái
void testByteCodesMatchSpec(Results& r) {
  const uint8_t expected[16] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8,
                                0x80, 0x90, 0x88, 0x83, 0xC6, 0xA1, 0x86, 0x8E};
  const char* chars = "0123456789ABCDEF";
  for (int i = 0; i < 16; ++i) {
    const uint8_t actual = byteOf(chars[i]);
    ++r.checks;
    if (actual != expected[i]) {
      ++r.failures;
      std::printf("  FAIL code '%c': got 0x%02X, expected 0x%02X\n", chars[i], actual, expected[i]);
    }
  }

  CHECK(byteOf('H') == 0x89);
  CHECK(byteOf('L') == 0xC7);
  CHECK(segsToByte(kDefaultCfg, kNoSegments) == 0xFF);
  CHECK(segsToByte(kDefaultCfg, kAllSegments) == 0x00);
}

// Kiểm tra thứ tự byte khung, cực tính và ánh xạ lại bit
void testFrameOrderAndPolarity(Results& r) {
  const uint8_t segs[4] = {glyphToSegs('1'), glyphToSegs('2'), glyphToSegs('3'), glyphToSegs('4')};
  uint8_t frame[4] = {0, 0, 0, 0};
  const uint8_t blank = segsToByte(kDefaultCfg, kNoSegments);

  buildFrame(kDefaultCfg, segs, frame);
  CHECK(frame[0] == byteOf('4'));
  CHECK(frame[1] == byteOf('3'));
  CHECK(frame[2] == byteOf('2'));
  CHECK(frame[3] == byteOf('1'));

  DisplayConfig reversed = kDefaultCfg;
  reversed.frame_pos_of_digit[0] = 0;
  reversed.frame_pos_of_digit[1] = 1;
  reversed.frame_pos_of_digit[2] = 2;
  reversed.frame_pos_of_digit[3] = 3;
  buildFrame(reversed, segs, frame);
  CHECK(frame[0] == byteOf('1'));
  CHECK(frame[3] == byteOf('4'));

  DisplayConfig active_high = kDefaultCfg;
  active_high.active_low = false;
  CHECK(segsToByte(active_high, glyphToSegs('0')) == 0x3F);
  CHECK(segsToByte(active_high, kNoSegments) == 0x00);
  CHECK(segsToByte(active_high, kAllSegments) == 0xFF);

  DisplayConfig remapped = kDefaultCfg;
  remapped.bit_of_seg[SEG_B] = 7;
  CHECK(segsToByte(remapped, glyphToSegs('1')) == 0x7B);

  DisplayConfig out_of_range = kDefaultCfg;
  out_of_range.bit_of_seg[SEG_A] = 8;
  CHECK(segsToByte(out_of_range, glyphToSegs('7')) == byteOf('1'));

  DisplayConfig broken = kDefaultCfg;
  broken.frame_pos_of_digit[0] = 0;
  broken.frame_pos_of_digit[1] = 0;
  broken.frame_pos_of_digit[2] = 0;
  broken.frame_pos_of_digit[3] = 0;
  buildFrame(broken, segs, frame);
  CHECK(frame[0] == byteOf('4'));
  CHECK(frame[1] == blank);
  CHECK(frame[2] == blank);
  CHECK(frame[3] == blank);
}

// Kiểm tra xung dịch và chốt 32-bit trên giao tiếp 3 dây
void testWireProtocol(Results& r) {
  FakeGpio gpio;
  Display7Seg display = makeDisplay(gpio);

  display.begin();
  CHECK(gpio.latch_edges == 1);
  CHECK(gpio.latched == 0xFFFFFFFFu);
  CHECK(gpio.clock_edges_at_latch == 32);
  CHECK(gpio.mode[pins::kDisplayDio] == PinDir::kOutput);
  CHECK(gpio.mode[pins::kDisplaySclk] == PinDir::kOutput);
  CHECK(gpio.mode[pins::kDisplayRclk] == PinDir::kOutput);
  CHECK(gpio.dio_changes_while_clock_high == 0);
  CHECK(!gpio.level[pins::kDisplaySclk]);
  CHECK(!gpio.level[pins::kDisplayRclk]);

  const uint8_t raw[4] = {0x80, 0x01, 0xAA, 0x55};
  display.writeRawFrame(raw);
  CHECK(gpio.latched == 0x8001AA55u);
  CHECK(gpio.clock_edges_at_latch == 64);

  display.write("1234");
  CHECK(gpio.latch_edges == 3);
  CHECK(gpio.frameByte(3) == byteOf('1'));
  CHECK(gpio.frameByte(2) == byteOf('2'));
  CHECK(gpio.frameByte(1) == byteOf('3'));
  CHECK(gpio.frameByte(0) == byteOf('4'));
  CHECK(gpio.dio_changes_while_clock_high == 0);
}

// Kiểm tra các trường hợp chuỗi đầu vào của hàm write
void testWriteTextVariants(Results& r) {
  FakeGpio gpio;
  Display7Seg display = makeDisplay(gpio);
  display.begin();
  const uint8_t blank = segsToByte(kDefaultCfg, kNoSegments);

  display.write("7");
  CHECK(gpio.frameByte(3) == byteOf('7'));
  CHECK(gpio.frameByte(2) == blank);
  CHECK(gpio.frameByte(1) == blank);
  CHECK(gpio.frameByte(0) == blank);

  display.write(" 12", 0b0010);
  CHECK(gpio.frameByte(3) == blank);
  CHECK(gpio.frameByte(2) ==
        segsToByte(kDefaultCfg, uint8_t(glyphToSegs('1') | segMask(SEG_DP))));
  CHECK(gpio.frameByte(1) == byteOf('2'));
  CHECK(gpio.frameByte(0) == blank);

  display.write("56789");
  CHECK(gpio.frameByte(3) == byteOf('5'));
  CHECK(gpio.frameByte(0) == byteOf('8'));

  display.write("");
  CHECK(gpio.frameByte(3) == blank);
  CHECK(gpio.frameByte(0) == blank);
  display.write(nullptr);
  CHECK(gpio.frameByte(3) == blank);
  CHECK(gpio.frameByte(0) == blank);

  display.clear();
  CHECK(gpio.frameByte(3) == blank);
  CHECK(gpio.frameByte(2) == blank);
  CHECK(gpio.frameByte(1) == blank);
  CHECK(gpio.frameByte(0) == blank);

  CHECK(gpio.latch_edges == 7);
  CHECK(gpio.clock_edges_at_latch == 7 * 32);
}

// Kiểm tra tính hợp lệ của cấu hình hiển thị mặc định
void testShippedConfigIsValid(Results& r) {
  bool bits_seen[8] = {};
  bool positions_seen[4] = {};
  for (uint8_t s = 0; s < SEG_COUNT; ++s) {
    const uint8_t bit = kDisplayConfig.bit_of_seg[s];
    CHECK(bit < 8);
    if (bit < 8) {
      bits_seen[bit] = true;
    }
  }
  for (uint8_t d = 0; d < 4; ++d) {
    const uint8_t pos = kDisplayConfig.frame_pos_of_digit[d];
    CHECK(pos < 4);
    if (pos < 4) {
      positions_seen[pos] = true;
    }
  }
  for (bool seen : bits_seen) {
    CHECK(seen);
  }
  for (bool seen : positions_seen) {
    CHECK(seen);
  }
}

}  // namespace

namespace testhost {

void runDisplayTests(Results& r) {
  testGlyphTable(r);
  testByteCodesMatchSpec(r);
  testFrameOrderAndPolarity(r);
  testWireProtocol(r);
  testWriteTextVariants(r);
  testShippedConfigIsValid(r);
}

}  // namespace testhost
