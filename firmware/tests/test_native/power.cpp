#include <Arduino.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include "Earring.h"

extern Earring earring;
void RTC_PIT_vect();
static bool wakeOnTimer = false;

void sleep_cpu() {
  CHECK(ADC0.CTRLA == 0 && ADC1.CTRLA == 0);
  CHECK(interruptsOn && sleepEnabled && sleepMode == SLEEP_MODE_PWR_DOWN);
  CHECK(PORTC.PIN0CTRL == PORT_ISC_BOTHEDGES_gc && VPORTC.IN == buttonLevel);
  CHECK(pixelLevel == LOW && gateMode == OUTPUT);
  if (RTC.PITINTCTRL & RTC_PI_bm) {
    CHECK(RTC.CLKSEL == RTC_CLKSEL_INT32K_gc);
    CHECK(RTC.PITCTRLA == (RTC_PERIOD_CYC32768_gc | RTC_PITEN_bm));
    CHECK(buttonLevel == HIGH && earring.speed() == 0);
    CHECK(gateLevel == HIGH && !black() && now - enabledAt >= 5);
    if (wakeOnTimer) {
      wakeOnTimer = false;
      RTC_PIT_vect();
    }
  } else {
    CHECK(RTC.PITCTRLA == 0 && black() && gateLevel == LOW);
  }
  ++sleeps;
}

void run(int level, int ticks) {
  VPORTC.IN = buttonLevel = level;
  while (ticks--) {
    loop();
    CHECK(ADC0.CTRLA == 0 && ADC1.CTRLA == 0);
    CHECK(!sleepEnabled && interruptsOn && PORTC.PIN0CTRL == PORT_ISC_INTDISABLE_gc);
    ++now;
  }
}

void testSleepAndPixelSupply() {
  setup();
  run(HIGH, 1);
  CHECK(sleeps == 1 && frames == 0 && starts == 0);
  run(LOW, 15000);
  CHECK(sleeps == 1);
  run(LOW, 50);
  CHECK(sleeps > 1 && frames == 0 && starts == 0);
  run(HIGH, 50);
  CHECK(earring.canSleep() && !earring.needsPixelPower());
  int idleSleeps = sleeps;
  CHECK(ADC0.CTRLA == 0 && ADC1.CTRLA == 0);
  for (int i = 0; i < NUM_DIGITAL_PINS; ++i) {
    CHECK(disabled[i] == (i != PIN_PC0 && i != PIN_PA4 && i != PIN_PA5 && i != PIN_PA0));
  }
  VPORTC.IN = LOW;  // Edge between reading the button and arming sleep.
  loop();
  CHECK(sleeps == idleSleeps);
  CHECK(measurements == 0);
  setVoltage(1400);
  run(LOW, 70);
  run(HIGH, 80);
  CHECK(!black() && sleeps == idleSleeps && gateLevel == HIGH && starts == 1);
  CHECK(firstBrightness == 8 && pixelBrightness == 8 && earring.brightness() == 16);
  CHECK(measurements == 1);
  for (int i = 0; i < 8; ++i) { run(LOW, 50); run(HIGH, 50); }
  CHECK(!black() && sleeps == idleSleeps && starts == 1);
  run(LOW, 70);
  run(HIGH, 50);
  CHECK(black() && sleeps > idleSleeps && gateLevel == LOW);
  CHECK(measurements == 1);
  int before = frames;
  run(HIGH, 300);
  CHECK(frames == before);
  int baseline = sleeps;
  run(LOW, 1100);
  run(HIGH, 500);
  CHECK(sleeps == baseline && starts == 1);
  run(HIGH, 1100);
  CHECK(sleeps > baseline && black() && starts == 1);
  run(LOW, 3000);
  run(HIGH, 100);
  run(LOW, 200);
  CHECK(!black() && starts == 2 && gateLevel == HIGH);
  CHECK(pixelBrightness == 8 && measurements == 2);
  run(HIGH, 100);
  CHECK(black() && gateLevel == LOW && sleeps > baseline);
  // Do not sleep until the first static frame has crossed the supply ramp,
  // even if the ramp spans the millis() rollover.
  run(LOW, 3000);
  run(HIGH, 100);
  run(LOW, 21);
  for (int i = 0; i < 6200 && earring.speed(); ++i) run(LOW, 1);
  CHECK(earring.speed() == 0);
  run(HIGH, 100);
  CHECK(black() && gateLevel == LOW);
  before = frames;
  baseline = sleeps;
  now = UINT32_MAX - 92;
  run(LOW, 70);
  run(HIGH, 80);
  CHECK(!black() && gateLevel == HIGH && frames == before + 1);
  CHECK(sleeps > baseline && RTC.PITINTCTRL == RTC_PI_bm);
  run(HIGH, 200);
  CHECK(frames == before + 1);

  // Simulate a pixel-only reset. The PIT must restore the exact frame even
  // when millis() has not advanced and S1 has not been touched.
  uint32_t expected[8];
  std::copy_n(colorBuffer, 8, expected);
  const int powerCycles = starts;
  const int initialMeasurements = measurements;
  for (int tick = 0; tick < 3; ++tick) {
    setVoltage(tick == 1 ? 1100 : 2600);
    before = frames;
    wakeOnTimer = true;
    loop();
    CHECK(!wakeOnTimer);
    std::fill_n(colorBuffer, 8, 0);
    loop();
    CHECK(frames == before + 1 && starts == powerCycles);
    CHECK(measurements == initialMeasurements + tick + 1);
    CHECK(pixelBrightness == (tick == 1 ? 6 : 16));
    CHECK(std::equal(expected, expected + 8, colorBuffer));
    loop();
    CHECK(frames == before + 1);
  }

  // A button edge coinciding with the timer must still start a speed gesture.
  RTC_PIT_vect();
  run(LOW, 3000);
  CHECK(RTC.PITINTCTRL == 0 && RTC.PITCTRLA == 0);
  run(HIGH, 100);
  run(LOW, 40);
  run(HIGH, 100);
  CHECK(earring.speed() == 1 && !earring.canSleep() && RTC.PITCTRLA == 0);
  run(LOW, 15050);
  CHECK(gateLevel == LOW && black() && earring.canSleep());
  run(HIGH, 50);
  CHECK(earring.canSleep() && !earring.needsPixelPower());
}

void testVoltageLimit() {
  earring = Earring{};
  setup();
  // Set maximum brightness while off, then start near the clock rollover.
  const int before = measurements;
  run(LOW, 1000);
  run(HIGH, 100);
  run(LOW, 2491);
  run(HIGH, 100);
  CHECK(earring.brightness() == 100 && measurements == before);
  now = UINT32_MAX - 500;
  setVoltage(2856);
  run(LOW, 70);
  run(HIGH, 80);
  CHECK(pixelBrightness == 100 && measurements == before + 1);

  const struct { unsigned mv; int limit; } samples[] = {
    {2400, 100}, {2300, 80}, {2200, 60}, {2100, 47}, {2000, 35},
    {2019, 35}, {2020, 37}, {2000, 35}, {1900, 27}, {1800, 20},
    {1700, 16}, {1600, 12}, {1500, 10}, {1400, 8}, {1300, 7},
    {1200, 6}, {900, 6}, {2400, 100}
  };
  for (auto sample : samples) {
    setVoltage(sample.mv);
    int count = measurements;
    run(HIGH, 1000);
    CHECK(measurements == count + 1);
    CHECK(pixelBrightness == sample.limit && earring.brightness() == 100);
  }

  setVoltage(1200);
  run(LOW, 1100);
  run(HIGH, 100);
  run(LOW, 45);
  run(HIGH, 100);
  CHECK(pixelBrightness == 6 && earring.brightness() == 98);
  setVoltage(2600);
  run(HIGH, 1000);
  CHECK(pixelBrightness == 98);
}
