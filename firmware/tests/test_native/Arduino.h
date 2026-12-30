#pragma once
// Simulated Arduino state shared by the firmware and the host tests.
#include "Test.h"
#include <algorithm>
#include <cstdint>

constexpr uint8_t LOW = 0, HIGH = 1, INPUT = 0, OUTPUT = 1;
constexpr uint8_t PIN_PA4 = 0, PIN_PA5 = 1, PIN_PC0 = 10, PIN_PA0 = 17;
constexpr uint8_t NUM_DIGITAL_PINS = 18, PIN_INPUT_DISABLE = 192;
constexpr uint8_t PORT_ISC_BOTHEDGES_gc = 1, PORT_ISC_INTDISABLE_gc = 0, PIN0_bm = 1;
constexpr uint8_t RTC_CLKSEL_INT32K_gc = 0, RTC_PERIOD_CYC32768_gc = 0x70;
constexpr uint8_t RTC_CTRLBUSY_bm = 1, RTC_PI_bm = 1, RTC_PITEN_bm = 1;
struct Rtc {
  uint8_t CLKSEL = 0, PITCTRLA = 0, PITSTATUS = 0, PITINTCTRL = 0, PITINTFLAGS = 0;
};
inline Rtc RTC;
struct Adc { uint8_t CTRLA = 1; };
inline Adc ADC0, ADC1;
struct Port { uint8_t PIN0CTRL = 0, INTFLAGS = 0; };
inline Port PORTC;
struct VirtualPort { uint8_t IN = 1; };
inline VirtualPort VPORTC;
inline uint32_t now = 0, enabledAt = 0;
inline unsigned lowTimeUs = 0;
inline uint32_t colorBuffer[8] = {};
inline int frames = 0, sleeps = 0, starts = 0, buttonLevel = HIGH;
inline int pixelLevel = -1, pixelMode = -1, gateLevel = -1, gateMode = -1;
inline bool disabled[NUM_DIGITAL_PINS] = {};

inline bool black() {
  return std::all_of(colorBuffer, colorBuffer + 8, [](uint32_t c) { return c == 0; });
}

inline void digitalWrite(int pin, int level) {
  if (pin == PIN_PA4) {
    CHECK(level == LOW);
    pixelLevel = level;
    return;
  }
  CHECK(pin == PIN_PA5 && pixelLevel == LOW && pixelMode == OUTPUT);
  if (level == HIGH && gateLevel != HIGH) {
    CHECK(gateMode == OUTPUT);
    enabledAt = now;
    ++starts;
  }
  if (level == LOW) {
    CHECK(black());
    if (gateLevel == HIGH) CHECK(lowTimeUs > 280 * 1.05);
  }
  gateLevel = level;
}

inline void pinMode(int pin, int mode) {
  if (pin == PIN_PA4) {
    CHECK(pixelLevel == LOW);
    pixelMode = mode;
  } else if (pin == PIN_PA5) {
    CHECK(gateLevel == LOW);
    gateMode = mode;
  } else {
    CHECK(pin == PIN_PC0 && mode == INPUT);
  }
}

inline void pinConfigure(int pin, int opt) {
  CHECK(opt == PIN_INPUT_DISABLE);
  disabled[pin] = true;
}
inline int digitalRead(int pin) { CHECK(pin == PIN_PC0); return buttonLevel; }
inline uint32_t millis() { return now; }
inline void delayMicroseconds(unsigned us) {
  CHECK(pixelLevel == LOW && gateLevel == HIGH && black());
  lowTimeUs += us;
}

void setup();
void loop();
