#pragma once

#include <stdint.h>

class Earring {
 public:
  static constexpr uint8_t pixelCount = 8;

  // Sample the active-low button on every pass. Only the display is rate limited.
  bool update(uint32_t now, bool pressed) {
    if (pressed != rawPressed) {
      rawPressed = pressed;
      edgeAt = now;
    }
    if (pressed != down && now - edgeAt >= debounceMs) {
      down = pressed;
      if (down) press(edgeAt);
      else release(edgeAt);
    }

    if (waiting() && !pressed && now - actionAt >= confirmationMs) {
      action = Idle;
    }
    // Include the release sample, but exclude time spent debouncing it.
    const uint32_t heldUntil = pressed ? now : edgeAt;
    if (down && action != Locked && heldUntil - pressedAt >= holdLimitMs) {
      // Allow two complete adjustment cycles before treating S1 as stuck.
      dirty |= needsPixelPower();
      mode = Off;
      action = Locked;
    }
    if (down && pressed && (action == Brightness || action == Speed)) {
      constexpr uint8_t interval = 30;
      // Delay the first speed repeat so a short press still advances just once.
      const uint8_t delay = action == Speed && actionAt == pressedAt ? 60 : interval;
      const uint32_t elapsed = now - actionAt;
      if (elapsed >= delay) {
        const uint32_t extra = (elapsed - delay) / interval;
        actionAt += delay + extra * interval;
        adjust(1 + extra);
      }
    }

    const uint32_t frames = (now - frameAt) / frameMs;
    if (!frames) return false;
    frameAt += frames * frameMs;
    if (mode != Off && action != Speed && speed() != 0) {
      // Count half-hue units so the rainbow still moves at speed 1.
      phase += frames * frameMs * speed() * (mode == Rainbow ? 1 : 2);
      dirty = true;
    }
    const bool redraw = dirty;
    dirty = false;
    return redraw;
  }

  bool needsPixelPower() const { return mode != Off || action == Speed; }

  // A locked button wakes on release. Debounce that edge before accepting taps.
  bool canSleep() const {
    if (dirty || rawPressed != down) return false;
    if (action == Locked) return true;
    return action == Idle && !down && (mode == Off || speed() == 0);
  }

  uint8_t brightness() const { return minBrightness + reflect(brightnessStep, brightnessRange); }
  uint8_t speed() const { return reflect(speedStep, maxSpeed); }

  uint8_t litPixels() const {
    if (action != Speed) return mode == Off ? 0 : pixelCount;
    if (speed() == 0) return 0;
    return 1 + (speed() - 1) * (pixelCount - 1) / (maxSpeed - 1);
  }

  uint16_t hue(uint8_t pixel) const {
    if (action == Speed) return 32768UL + 32767UL * speed() / maxSpeed;
    const uint32_t offset = pixel * (65536UL / pixelCount);
    const uint32_t wave = fold(phase >> 1) + offset;
    if (mode == Rainbow) return uint16_t(wave);
    // Reflect at the ends of the selected eighth of the color wheel.
    return (mode - FirstBand) * bandWidth + fold(wave) / bandCount;
  }

 private:
  static constexpr uint8_t debounceMs = 20;
  static constexpr uint16_t confirmationMs = 1500;
  static constexpr uint16_t holdLimitMs = 15000;
  static constexpr uint8_t frameMs = 16;
  // Below 6, gamma correction and 8-bit scaling flatten entire hue bands.
  static constexpr uint8_t minBrightness = 6;
  static constexpr uint8_t brightnessRange = 100 - minBrightness;
  static constexpr uint8_t maxSpeed = 100;
  static constexpr uint8_t bandCount = 8;
  static constexpr uint16_t bandWidth = 65536UL / bandCount;
  enum Mode : uint8_t { Off, Rainbow, FirstBand };
  enum Action : uint8_t { Idle, Measuring, WaitBrightness, WaitSpeed, Brightness, Speed, Locked };

  uint32_t edgeAt = 0;
  uint32_t pressedAt = 0;
  uint32_t actionAt = 0;
  uint32_t frameAt = 0;
  uint32_t phase = 0;
  Action action = Idle;
  uint8_t mode = Off;
  uint8_t brightnessStep = 16 - minBrightness;
  uint8_t speedStep = 24;
  bool rawPressed = false;
  bool down = false;
  bool dirty = false;

  bool waiting() const { return action == WaitBrightness || action == WaitSpeed; }

  void press(uint32_t at) {
    pressedAt = at;
    if (waiting() && at - actionAt < confirmationMs) {
      action = action == WaitBrightness ? Brightness : Speed;
      adjust(1);
    } else {
      action = Measuring;
    }
    actionAt = at;
  }

  void release(uint32_t at) {
    const uint32_t held = at - actionAt;
    if (action == Measuring && held >= 1000) {
      action = held >= 3000 ? WaitSpeed : WaitBrightness;
      actionAt = at;
      return;
    }
    if (action == Measuring && held >= 30) {
      mode = (mode + 1) % (FirstBand + bandCount);
      phase = mode < FirstBand ? 0 : (mode - FirstBand) * 2UL * bandWidth;
      dirty = true;
    }
    if (action == Speed) dirty = true;  // Replace the gauge, even at zero speed.
    action = Idle;
  }

  void adjust(uint32_t steps) {
    if (action == Speed) {
      speedStep = (speedStep + steps) % (2 * maxSpeed);
      dirty = true;
    } else {
      brightnessStep = (brightnessStep + steps) % (2 * brightnessRange);
      if (mode != Off) dirty = true;
    }
  }

  // The second half of each cycle walks back toward the lower limit.
  static uint8_t reflect(uint8_t step, uint8_t peak) {
    return step <= peak ? step : 2 * peak - step;
  }

  static uint16_t fold(uint32_t position) {
    return position & 0x10000UL ? uint16_t(~position) : uint16_t(position);
  }
};
