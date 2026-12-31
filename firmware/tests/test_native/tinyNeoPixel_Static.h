#pragma once
#include <Arduino.h>
#include <cassert>

constexpr uint8_t NEO_GRB = 82, NEO_KHZ800 = 0;

struct tinyNeoPixel {
  tinyNeoPixel(int count, int pin, int order, uint8_t* buf) {
    // The global strip is constructed before the test runner starts.
    assert(count == 8 && pin == PIN_PA4 && order == NEO_GRB && buf);
  }
  void setBrightness(int value) {
    CHECK(value >= 6 && value <= 100);
    pixelBrightness = value;
  }
  void updateLatch(uint16_t us) { CHECK(us > 280); }
  void setPixelColor(unsigned i, uint32_t c) { CHECK(i < 8); colorBuffer[i] = c; }
  static uint32_t ColorHSV(uint16_t hue) { return 1UL + hue; }
  static uint32_t gamma32(uint32_t color) { return color; }
  void show() {
    CHECK(gateMode == OUTPUT && gateLevel == HIGH && now - enabledAt >= 5);
    CHECK(pixelMode == OUTPUT && pixelLevel == LOW);
    if (frames == 0) firstBrightness = pixelBrightness;
    lowTimeUs = 0;
    ++frames;
  }
};
