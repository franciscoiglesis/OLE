#include <Arduino.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <tinyNeoPixel_Static.h>
#include "Earring.h"

constexpr uint8_t buttonPin = PIN_PC0;
constexpr uint8_t pixelPin = PIN_PA4;
constexpr uint8_t enablePin = PIN_PA5;  // U9 ON, active high
constexpr uint16_t latchUs = 350;  // Allow for clock tolerance and propagation through all eight LEDs.
uint8_t pixels[Earring::pixelCount * 3];
tinyNeoPixel strip(Earring::pixelCount, pixelPin, NEO_GRB + NEO_KHZ800, pixels);
Earring earring;
volatile bool refreshPending = false;

// PC0 is the only interrupt source on port C. The foreground debounces it.
ISR(PORTC_PORT_vect) {
  PORTC.INTFLAGS = PIN0_bm;
}

ISR(RTC_PIT_vect) {
  RTC.PITINTFLAGS = RTC_PI_bm;
  refreshPending = true;
}

// TCD0 and millis() stop in Power-down. Leave the PIT running between
// static refreshes, but stop it for animations, button gestures and off.
void setStaticRefresh(bool enabled) {
  if (bool(RTC.PITINTCTRL & RTC_PI_bm) == enabled) return;
  RTC.PITINTCTRL = 0;
  while (RTC.PITSTATUS & RTC_CTRLBUSY_bm) {}
  RTC.PITCTRLA = enabled ? RTC_PERIOD_CYC32768_gc | RTC_PITEN_bm : 0;
  RTC.PITINTFLAGS = RTC_PI_bm;
  refreshPending = false;
  if (enabled) RTC.PITINTCTRL = RTC_PI_bm;
}

void sleepUntilChange(bool pressed) {
  cli();
  PORTC.INTFLAGS = PIN0_bm;
  // PC0 supports asynchronous wake on both edges, not on a falling edge alone.
  PORTC.PIN0CTRL = PORT_ISC_BOTHEDGES_gc;
  const bool stillPressed = (VPORTC.IN & PIN0_bm) == 0;
  if (stillPressed == pressed && !refreshPending) {
    // Check the level after arming. AVR executes SLEEP immediately after SEI
    // even when a button edge is already pending.
    sleep_enable();
    sei();
    sleep_cpu();
    cli();
    sleep_disable();
  }
  PORTC.PIN0CTRL = PORT_ISC_INTDISABLE_gc;
  PORTC.INTFLAGS = PIN0_bm;
  sei();
}

void setup() {
  // PA2 senses VCAP through R16. Leave its digital input buffer and pull-up off.
  ADC0.CTRLA = 0;
  ADC1.CTRLA = 0;
  ADC0.MUXPOS = ADC_MUXPOS_AIN2_gc;
  ADC0.CTRLC = ADC_REFSEL_VDDREF_gc | ADC_SAMPCAP_bm | ADC_PRESC_DIV16_gc;
  ADC0.SAMPCTRL = 6;  // Two fixed plus six extra cycles at 625 kHz for the 15 kΩ source.
  ADC0.CTRLB = ADC_SAMPNUM_ACC4_gc;
  for (uint8_t pin = 0; pin < NUM_DIGITAL_PINS; ++pin) {
    if (pin != buttonPin && pin != pixelPin && pin != enablePin && pin != PIN_PA0) {
      pinConfigure(pin, PIN_INPUT_DISABLE);
    }
  }
  pinMode(buttonPin, INPUT);  // R12 pulls PC0 high. PA0 stays available for UPDI.
  digitalWrite(pixelPin, LOW);
  pinMode(pixelPin, OUTPUT);
  digitalWrite(enablePin, LOW);
  pinMode(enablePin, OUTPUT);
  RTC.CLKSEL = RTC_CLKSEL_INT32K_gc;
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);

  strip.updateLatch(latchUs);
}

#if defined(__AVR_ATtiny1616__) && F_CPU == 10000000UL
// AVRxt at 10 MHz. Each path leaves six clocks for padding or the next
// byte. A zero takes 3 high + 9 low clocks, a one takes 7 high + 7 low.
// Both paths stay inside the WS2812B-B-V6 pulse limits at 9.5 to 10.5 MHz.
__attribute__((noinline)) void sendPixels() {
  const uint8_t saved = SREG;
  cli();
  const uint8_t low = VPORTA.OUT & ~PIN4_bm;
  const uint8_t high = low | PIN4_bm;  // Preserve the PA5 power enable.
  const uint8_t* ptr = pixels;
  uint8_t remaining = sizeof pixels;
  uint8_t value;
  asm volatile(
    "1: ld %[v], %a[src]+    \n\t"
    ".irp bit,7,6,5,4,3,2,1,0\n\t"
    "out %[port], %[hi]      \n\t"
    "sbrc %[v], \\bit        \n\t"
    "rjmp 2f                 \n\t"
    "out %[port], %[lo]      \n\t"  // Clock 3 for a zero
    "rjmp 3f                 \n\t"
    "2: rjmp .+0             \n\t"
    "nop                     \n\t"
    "out %[port], %[lo]      \n\t"  // Clock 7 for a one
    "3:                      \n\t"
    ".if \\bit               \n\t"
    "rjmp .+0                \n\t"
    "rjmp .+0                \n\t"
    "rjmp .+0                \n\t"
    ".endif                  \n\t"
    ".endr                   \n\t"
    "dec %[left]             \n\t"  // Replace padding with DEC, BREQ, RJMP and LD.
    "breq 4f                 \n\t"
    "rjmp 1b                 \n\t"
    "4:                      \n\t"
    : [src] "+&e" (ptr), [left] "+&r" (remaining), [v] "=&r" (value)
    : [port] "I" (_SFR_IO_ADDR(VPORTA.OUT)), [lo] "r" (low), [hi] "r" (high)
    : "cc", "memory");
  SREG = saved;
}
#else
void sendPixels() {
  strip.show();
}
#endif

uint16_t readCapMillivolts() {
  ADC0.CTRLA = ADC_ENABLE_bm;
  ADC0.INTFLAGS = ADC_RESRDY_bm;
  ADC0.COMMAND = ADC_STCONV_bm;
  while (!(ADC0.INTFLAGS & ADC_RESRDY_bm)) {}
  const uint16_t sum = ADC0.RES;
  ADC0.CTRLA = 0;
  // Four accumulated 10-bit samples, referenced to the nominal boost output.
  return (sum * 3900UL + 2048) / 4096;
}

uint8_t brightnessLimit(uint16_t mv) {
  // Linear segments every 200 mV from 1.2 V to 2.4 V, rounded down.
  static constexpr uint8_t limits[] = {6, 8, 12, 20, 35, 60, 100};
  if (mv <= 1200) return limits[0];
  if (mv >= 2400) return limits[6];
  const uint8_t i = (mv - 1200) / 200;
  return limits[i] + (limits[i + 1] - limits[i]) * (mv % 200) / 200;
}

void drawFrame(uint8_t limit) {
  const uint8_t requested = earring.brightness();
  strip.setBrightness(requested < limit ? requested : limit);
  const uint8_t lit = earring.litPixels();
  for (uint8_t i = 0; i < Earring::pixelCount; ++i) {
    const uint32_t color = i < lit ? strip.gamma32(strip.ColorHSV(earring.hue(i))) : 0;
    strip.setPixelColor(i, color);
  }
  sendPixels();
}

// False keeps the CPU awake until the first frame has been transmitted.
bool updatePixels(uint32_t now, bool redraw, bool refresh) {
  enum Supply : uint8_t { Off, Starting, Ready };
  static Supply supply = Off;
  static uint32_t startedAt, sampledAt;
  static uint16_t acceptedMv;
  static uint8_t limit;

  if (supply == Off) {
    if (!redraw || !earring.needsPixelPower()) return true;
    digitalWrite(pixelPin, LOW);
    digitalWrite(enablePin, HIGH);
    startedAt = now;
    supply = Starting;
  }
  // Keep sampling S1 during the TPS22919 ramp and the WS2812B reset interval.
  const bool first = supply == Starting;
  if (first && now - startedAt < 5) return false;

  if (earring.needsPixelPower() && (first || refresh || now - sampledAt >= 1000)) {
    sampledAt = now;
    const uint16_t mv = readCapMillivolts();
    // Respond immediately to drops. Require a 20 mV rise to restore brightness.
    if (first || mv < acceptedMv || mv >= acceptedMv + 20) {
      acceptedMv = mv;
      limit = brightnessLimit(mv);
    }
    // Frozen frames can also be awake during a button gesture.
    if (earring.speed() == 0) redraw = true;
  }
  if (!first && !redraw && !refresh) return true;
  supply = Ready;

  drawFrame(limit);
  if (!earring.needsPixelPower()) {
    // Keep U9 on while the black frame latches. Leave DIN low after power-off.
    digitalWrite(pixelPin, LOW);
    delayMicroseconds(latchUs);
    digitalWrite(enablePin, LOW);
    supply = Off;
  }
  return true;
}

void loop() {
  const bool pressed = digitalRead(buttonPin) == LOW;
  const uint32_t now = millis();
  const bool redraw = earring.update(now, pressed);
  bool refresh = false;
  if (refreshPending) {
    refreshPending = false;
    refresh = !pressed && earring.needsPixelPower();
  }
  const bool settled = updatePixels(now, redraw, refresh);
  const bool idle = settled && earring.canSleep();
  setStaticRefresh(idle && earring.needsPixelPower());
  if (idle) sleepUntilChange(pressed);
}
