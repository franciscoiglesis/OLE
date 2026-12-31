#include "Earring.h"
#include "Test.h"
#include <stdint.h>

struct Device {
  Earring earring;
  uint32_t now = 0;
  unsigned frames = 0;

  void run(bool pressed, uint32_t duration) {
    while (duration--) {
      frames += earring.update(now++, pressed);
    }
  }

  void press(uint32_t length, uint32_t gap = 80) {
    run(true, length);
    run(false, gap);
  }

  void tap() { press(70); }
};

void testPowerAndColorCycle() {
  Device d;
  d.run(false, 3000);
  CHECK(d.frames == 0 && d.earring.litPixels() == 0);
  CHECK(d.earring.brightness() == 16 && d.earring.speed() == 24);
  d.press(29);
  CHECK(d.frames == 0);
  d.press(30);
  CHECK(d.earring.litPixels() == 8);
  for (uint8_t i = 1; i < 8; ++i) {
    CHECK(uint16_t(d.earring.hue(i) - d.earring.hue(i - 1)) == 8192);
  }
  for (uint8_t band = 0; band < 8; ++band) {
    d.tap();
    CHECK(d.earring.litPixels() == 8);
    for (int frame = 0; frame < 360; ++frame) {
      for (uint8_t i = 0; i < 8; ++i) {
        CHECK(d.earring.hue(i) / 8192 == band);
      }
      d.run(false, 16);
    }
  }
  d.tap();
  CHECK(!d.earring.litPixels());
  const unsigned off = d.frames;
  d.run(false, 2000);
  CHECK(d.frames == off);
}

void testDebounceAndTimeout() {
  Device d;
  d.run(true, 9);
  d.run(false, 8);
  d.run(true, 45);
  d.run(false, 8);
  d.run(true, 7);
  d.run(false, 50);
  CHECK(d.earring.litPixels() == 8);
  CHECK(uint16_t(d.earring.hue(1) - d.earring.hue(0)) == 8192);
  d.run(true, 3000);
  unsigned before = d.frames;
  d.run(false, 1500);
  CHECK(d.frames > before + 50);
  d.tap();
  CHECK(d.earring.speed() == 24 && d.earring.hue(1) < 8192);
  d.press(1000, 1500);
  d.tap();
  CHECK(d.earring.brightness() == 16 && d.earring.hue(1) / 8192 == 1);
}

void testAdjustments() {
  Device d;
  d.press(999);
  unsigned before = d.frames;
  d.press(1000, 1499);
  CHECK(d.frames > before + 100);
  d.run(true, 50);
  CHECK(d.earring.brightness() > 16 && d.earring.brightness() < 20);
  int low = 255, high = 0;
  for (int i = 0; i < 7000; ++i) {
    d.run(true, 1);
    int value = d.earring.brightness();
    if (value < low) low = value;
    if (value > high) high = value;
  }
  CHECK(low == 6 && high == 100);
  d.run(false, 70);
  CHECK(d.earring.speed() == 24);
  d.press(2999);
  auto brightness = d.earring.brightness();
  d.press(45);
  CHECK(d.earring.brightness() != brightness && d.earring.speed() == 24);
  d.press(3000);
  int peak = 0;
  for (int i = 0; i < 7000; ++i) {
    d.run(true, 1);
    if (i < 30) continue;
    const int n = d.earring.litPixels();
    CHECK(n <= 8);
    if (n > peak) peak = n;
    if (d.earring.speed() == 0) break;
  }
  CHECK(peak == 8 && d.earring.speed() == 0 && d.earring.litPixels() == 0);
  d.run(false, 80);
  CHECK(d.earring.litPixels() == 8);
  const uint16_t still = d.earring.hue(0);
  before = d.frames;
  d.run(false, 1000);
  CHECK(d.earring.hue(0) == still && d.frames == before);
  CHECK(d.earring.canSleep());
  d.press(3050);
  d.press(40);
  CHECK(d.earring.speed() == 1);
  const uint16_t slow = d.earring.hue(0);
  d.run(false, 500);
  CHECK(d.earring.hue(0) != slow);
}

void testTiming() {
  Device a, b;
  a.now = UINT32_MAX - 35;
  a.tap();
  CHECK(a.earring.litPixels() == 8);
  a.now = UINT32_MAX - 1200;
  a.press(1000, 450);
  a.press(50);
  CHECK(a.earring.brightness() > 16);

  Device fast;
  fast.tap();
  b.tap();
  for (uint32_t i = 0; i < 500; ++i) {
    fast.run(false, 32);
    b.earring.update(b.now + 31, false);
    b.now += 32;
    CHECK(fast.earring.hue(0) == b.earring.hue(0));
  }
  CHECK(fast.frames <= fast.now / 16 + 1);
}

void testStuckButton() {
  Device justShort;
  justShort.press(14999);
  justShort.press(40);
  CHECK(justShort.earring.speed() == 25);

  Device boundary;
  boundary.tap();
  boundary.press(15000);
  CHECK(boundary.earring.canSleep() && !boundary.earring.needsPixelPower());
  boundary.tap();
  CHECK(boundary.earring.speed() == 24 && boundary.earring.litPixels() == 8);

  for (int gesture = 0; gesture < 3; ++gesture) {
    Device d;
    d.now = UINT32_MAX - 9000;
    d.tap();
    if (gesture) d.press(gesture == 1 ? 1000 : 3000);
    d.run(true, 15000);
    CHECK(d.earring.needsPixelPower() && !d.earring.canSleep());
    d.run(true, 17);
    CHECK(!d.earring.needsPixelPower() && d.earring.canSleep());
    const auto frames = d.frames;
    d.run(true, 30000);
    CHECK(d.frames == frames);
    d.run(false, 10);
    CHECK(!d.earring.canSleep());
    d.run(true, 10);
    d.run(false, 30);
    CHECK(d.earring.canSleep() && !d.earring.needsPixelPower());
    d.tap();
    CHECK(d.earring.litPixels() == 8);
  }
}

void testSpeedSweep() {
  Device d;
  d.now = UINT32_MAX - 3130;
  d.press(3000);
  d.run(true, 60);
  CHECK(d.earring.speed() == 25);
  // Two complete cycles, including the first repeat at 60 ms.
  for (int step = 2; step <= 400; ++step) {
    d.run(true, 1);
    const int phase = (24 + step) % 200;
    const int speed = phase <= 100 ? phase : 200 - phase;
    CHECK(d.earring.speed() == speed);
    CHECK(d.earring.litPixels() == (speed ? 1 + (speed - 1) * 7 / 99 : 0));
    CHECK(d.earring.hue(0) == 32768 + 32767 * speed / 100);
    d.run(true, 29);
    CHECK(d.earring.speed() == speed);
  }
  d.run(false, 80);
  CHECK(d.earring.speed() == 24 && d.earring.canSleep());
}

void testAnimationRate() {
  const int speeds[] = {1, 24, 50, 100};
  for (int speed : speeds) {
    Device d;
    if (speed != 24) {
      d.press(3000);
      const int steps = speed == 1 ? 175 : speed - 24;
      d.press(30 * steps + 1);
    }
    d.tap();
    CHECK(d.earring.speed() == speed);
    const uint16_t start = d.earring.hue(0);
    d.run(false, 160);
    CHECK(d.earring.hue(0) - start == 80 * speed);
  }
}
