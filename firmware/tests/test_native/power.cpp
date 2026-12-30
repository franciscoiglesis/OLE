#include <Arduino.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include "Earring.h"

extern Earring earring;
void RTC_PIT_vect();
static bool wakeOnTimer = false;

void sleep_cpu() {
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
  run(LOW, 70);
  run(HIGH, 80);
  CHECK(!black() && sleeps == idleSleeps && gateLevel == HIGH && starts == 1);
  for (int i = 0; i < 8; ++i) { run(LOW, 50); run(HIGH, 50); }
  CHECK(!black() && sleeps == idleSleeps && starts == 1);
  run(LOW, 70);
  run(HIGH, 50);
  CHECK(black() && sleeps > idleSleeps && gateLevel == LOW);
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
  for (int tick = 0; tick < 3; ++tick) {
    before = frames;
    wakeOnTimer = true;
    loop();
    CHECK(!wakeOnTimer);
    std::fill_n(colorBuffer, 8, 0);
    loop();
    CHECK(frames == before + 1 && starts == powerCycles);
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
