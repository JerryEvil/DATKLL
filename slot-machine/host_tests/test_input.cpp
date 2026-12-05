// test_input.cpp — Kiểm thử logic chống dội và phát sự kiện của nút nhấn.

#include "harness.h"

#include <cstdint>
#include <vector>

#include "fake_gpio.h"
#include "input_buttons.h"

using namespace slot;
using testhost::Results;

namespace {

// Bộ mô phỏng bước thời gian cho một nút nhấn
struct Sim {
  Button btn;
  uint32_t now = 1000;
  bool raw = false;
  uint32_t low_since = 0;
  uint32_t high_since = 0;
  std::vector<ButtonEvent> events;
  std::vector<uint32_t> event_times;

  void setRaw(bool pressed) {
    if (pressed == raw) {
      return;
    }
    raw = pressed;
    if (pressed) {
      low_since = now;
    } else {
      high_since = now;
    }
  }

  void step(uint32_t dt_ms = timing::kTickMs) {
    btn.update(now, raw);
    for (ButtonEvent event = btn.popEvent(); event != ButtonEvent::kNone;
         event = btn.popEvent()) {
      events.push_back(event);
      event_times.push_back(now);
    }
    now += dt_ms;
  }

  void run(uint32_t duration_ms) {
    for (uint32_t elapsed = 0; elapsed < duration_ms; elapsed += timing::kTickMs) {
      step();
    }
  }

  void pressAndHold(uint32_t duration_ms) {
    setRaw(true);
    run(duration_ms);
  }

  void releaseAndRun(uint32_t duration_ms) {
    setRaw(false);
    run(duration_ms);
  }

  size_t countOf(ButtonEvent event) const {
    size_t count = 0;
    for (ButtonEvent e : events) {
      if (e == event) {
        ++count;
      }
    }
    return count;
  }
};

// Kiểm tra chu trình nhấn giữ và nhả chuẩn
void testCleanPressRelease(Results& r) {
  Sim sim;
  sim.pressAndHold(1000);
  sim.releaseAndRun(100);
  CHECK(sim.events.size() == 2);
  if (sim.events.size() == 2) {
    CHECK(sim.events[0] == ButtonEvent::kPress);
    CHECK(sim.events[1] == ButtonEvent::kRelease);
    CHECK(sim.event_times[0] - sim.low_since == timing::kDebounceMs);
    CHECK(sim.event_times[1] - sim.high_since == timing::kDebounceMs);
  }
  CHECK(sim.btn.heldMs(sim.now) == 1000);
  CHECK(sim.btn.state() == Button::State::kIdle);
}

// Kiểm tra chống dội khi nhấn
void testBouncyPress(Results& r) {
  Sim sim;
  sim.setRaw(true);
  sim.step(2);
  sim.setRaw(false);
  sim.step(2);
  sim.setRaw(true);
  sim.step(2);
  sim.setRaw(false);
  sim.step(2);
  sim.pressAndHold(300);
  sim.releaseAndRun(100);
  CHECK(sim.events.size() == 2);
  if (sim.events.size() == 2) {
    CHECK(sim.events[0] == ButtonEvent::kPress);
    CHECK(sim.events[1] == ButtonEvent::kRelease);
    CHECK(sim.event_times[0] - sim.low_since == timing::kDebounceMs);
  }
  CHECK(sim.btn.heldMs(sim.now) == 300);
}

// Kiểm tra chống dội khi nhả
void testBouncyRelease(Results& r) {
  Sim sim;
  sim.pressAndHold(500);
  sim.setRaw(false);
  sim.step(2);
  sim.setRaw(true);
  sim.step(3);
  sim.setRaw(false);
  sim.run(100);
  CHECK(sim.events.size() == 2);
  if (sim.events.size() == 2) {
    CHECK(sim.events[0] == ButtonEvent::kPress);
    CHECK(sim.events[1] == ButtonEvent::kRelease);
  }
  CHECK(sim.btn.heldMs(sim.now) == 505);
}

// Kiểm tra xung nhiễu ngắn hơn ngưỡng chống dội không tạo sự kiện
void testTooShortTap(Results& r) {
  Sim sim;
  sim.setRaw(true);
  sim.step(5);
  sim.setRaw(false);
  sim.run(200);
  CHECK(sim.events.empty());
  CHECK(sim.btn.state() == Button::State::kIdle);
}

// Kiểm tra giữ nút dài 30 giây chỉ phát đúng một sự kiện PRESS và một LONG_PRESS
void testHoldThirtySeconds(Results& r) {
  Sim sim;
  sim.pressAndHold(30000);
  sim.releaseAndRun(100);
  CHECK(sim.events.size() == 3);
  if (sim.events.size() == 3) {
    CHECK(sim.events[0] == ButtonEvent::kPress);
    CHECK(sim.events[1] == ButtonEvent::kLongPress);
    CHECK(sim.events[2] == ButtonEvent::kRelease);
    CHECK(sim.event_times[1] - sim.low_since >= timing::kLongPressMs);
    CHECK(sim.event_times[1] - sim.low_since < timing::kLongPressMs + timing::kTickMs);
  }
  CHECK(sim.countOf(ButtonEvent::kPress) == 1);
  CHECK(sim.countOf(ButtonEvent::kLongPress) == 1);
  CHECK(sim.btn.heldMs(sim.now) == 30000);
}

// Kiểm tra LONG_PRESS không kích hoạt trước ngưỡng thời gian
void testLongPressNotBeforeThreshold(Results& r) {
  Sim sim;
  sim.pressAndHold(1195);
  CHECK(sim.countOf(ButtonEvent::kLongPress) == 0);
  sim.run(10);
  CHECK(sim.countOf(ButtonEvent::kLongPress) == 1);
  sim.releaseAndRun(100);
  CHECK(sim.countOf(ButtonEvent::kLongPress) == 1);
}

// Kiểm tra hàm đo thời gian giữ trong lúc đang nhấn
void testHeldMsWhileHolding(Results& r) {
  Sim sim;
  sim.setRaw(true);
  sim.run(250);
  CHECK(sim.btn.isHeld());
  CHECK(sim.btn.heldMs(sim.now) == 250);
  sim.run(100);
  CHECK(sim.btn.heldMs(sim.now) == 350);
}

// Kiểm tra đấu nối và đọc mức logic của cụm 3 nút nhấn
void testPanelWiring(Results& r) {
  FakeGpio gpio;
  ButtonPanel panel;
  const bool idle_level = pins::kButtonActiveLow;
  const PinDir expected_dir =
      pins::kButtonUseInternalPullup ? PinDir::kInputPullup : PinDir::kInput;
  for (uint8_t i = 0; i < static_cast<uint8_t>(ButtonId::kButtonCount); ++i) {
    gpio.level[pins::kButton[i]] = idle_level;
  }
  panel.begin(gpio);
  for (uint8_t i = 0; i < static_cast<uint8_t>(ButtonId::kButtonCount); ++i) {
    CHECK(gpio.mode[pins::kButton[i]] == expected_dir);
  }
  gpio.level[pins::kButton[static_cast<uint8_t>(ButtonId::kSpin)]] = !idle_level;
  uint32_t now = 5000;
  for (uint32_t elapsed = 0; elapsed < 30; elapsed += timing::kTickMs) {
    now += timing::kTickMs;
    panel.update(gpio, now);
  }
  CHECK(panel.button(ButtonId::kModeChar).popEvent() == ButtonEvent::kNone);
  CHECK(panel.button(ButtonId::kSpin).popEvent() == ButtonEvent::kPress);
  CHECK(panel.button(ButtonId::kReset).popEvent() == ButtonEvent::kNone);
  CHECK(panel.button(ButtonId::kSpin).isHeld());
}

// Kiểm tra bất biến trạng thái với chuỗi tín hiệu nhiễu ngẫu nhiên
void testFuzzInvariants(Results& r) {
  uint32_t seed = 20261125u;
  auto next = [&seed]() {
    seed = seed * 1664525u + 1013904223u;
    return seed;
  };

  Button btn;
  uint32_t now = 1000;
  bool raw = false;
  bool raw_before = false;
  uint32_t low_since = 0;
  uint32_t high_since = 0;
  uint32_t press_start = 0;
  bool pressed = false;
  bool long_fired = false;
  uint32_t presses = 0;

  for (int segment = 0; segment < 20000; ++segment) {
    raw = !raw;
    uint32_t left = next() % 31u;
    while (left > 0) {
      const uint32_t dt = 1 + next() % 7u;
      now += dt;
      left = left > dt ? left - dt : 0;
      if (raw != raw_before) {
        if (raw) {
          low_since = now;
        } else {
          high_since = now;
        }
        raw_before = raw;
      }
      btn.update(now, raw);
      for (ButtonEvent event = btn.popEvent(); event != ButtonEvent::kNone;
           event = btn.popEvent()) {
        switch (event) {
          case ButtonEvent::kPress:
            CHECK(!pressed);
            CHECK(now - low_since >= timing::kDebounceMs);
            pressed = true;
            press_start = low_since;
            long_fired = false;
            ++presses;
            break;
          case ButtonEvent::kLongPress:
            CHECK(pressed);
            CHECK(!long_fired);
            CHECK(now - press_start >= timing::kLongPressMs);
            long_fired = true;
            break;
          case ButtonEvent::kRelease:
            CHECK(pressed);
            CHECK(now - high_since >= timing::kDebounceMs);
            CHECK(btn.heldMs(now) == high_since - press_start);
            pressed = false;
            break;
          case ButtonEvent::kNone:
            break;
        }
      }
    }
  }
  CHECK(presses > 100);
}

}  // namespace

namespace testhost {

void runInputTests(Results& r) {
  testCleanPressRelease(r);
  testBouncyPress(r);
  testBouncyRelease(r);
  testTooShortTap(r);
  testHoldThirtySeconds(r);
  testLongPressNotBeforeThreshold(r);
  testHeldMsWhileHolding(r);
  testPanelWiring(r);
  testFuzzInvariants(r);
}

}  // namespace testhost
