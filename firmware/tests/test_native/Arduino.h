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
constexpr uint8_t ADC_ENABLE_bm = 1, ADC_STCONV_bm = 1, ADC_RESRDY_bm = 1;
constexpr uint8_t ADC_SAMPNUM_ACC4_gc = 2, ADC_SAMPCAP_bm = 64, ADC_PRESC_DIV16_gc = 3;
constexpr uint8_t ADC_REFSEL_VDDREF_gc = 16, ADC_MUXPOS_AIN2_gc = 2;
struct Adc {
  uint8_t CTRLA = 1, CTRLB = 0, CTRLC = 0, MUXPOS = 0, SAMPCTRL = 0, INTFLAGS = 0;
  uint16_t RES = 0;
  struct Command { void operator=(uint8_t value); } COMMAND;
};
inline Adc ADC0, ADC1;
struct Port { uint8_t PIN0CTRL = 0, INTFLAGS = 0; };
inline Port PORTC;
struct VirtualPort { uint8_t IN = 1; };
inline VirtualPort VPORTC;
inline uint32_t now = 0, enabledAt = 0;
inline unsigned lowTimeUs = 0;
inline uint32_t colorBuffer[8] = {};
inline int measurements = 0, pixelBrightness = 0, firstBrightness = 0;
inline int frames = 0, sleeps = 0, starts = 0, buttonLevel = HIGH;
inline int pixelLevel = -1, pixelMode = -1, gateLevel = -1, gateMode = -1;
inline bool disabled[NUM_DIGITAL_PINS] = {};

inline void Adc::Command::operator=(uint8_t value) {
  CHECK(this == &ADC0.COMMAND && value == ADC_STCONV_bm && gateLevel == HIGH);
  CHECK(ADC0.CTRLA == ADC_ENABLE_bm && ADC1.CTRLA == 0);
  CHECK(ADC0.CTRLB == ADC_SAMPNUM_ACC4_gc && ADC0.MUXPOS == ADC_MUXPOS_AIN2_gc);
  CHECK(ADC0.CTRLC == (ADC_REFSEL_VDDREF_gc | ADC_SAMPCAP_bm | ADC_PRESC_DIV16_gc));
  CHECK(ADC0.SAMPCTRL == 6);
  ADC0.INTFLAGS = ADC_RESRDY_bm;
  ++measurements;
}

inline void setVoltage(unsigned mv) {
  // Sum of four 10-bit conversions against the nominal 3.9 V rail.
  ADC0.RES = (mv * 4096UL + 1950) / 3900;
}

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
