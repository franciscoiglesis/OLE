# Open LED Earring firmware 1.0.0

Open `firmware/` as a PlatformIO project in VS Code, or use PlatformIO Core
from the command line. The Arduino entry points and hardware drivers are in
`src/main.cpp`. The button and animation logic lives in `include/Earring.h`.
See the [project overview](../README.md) for assembly and connector orientation.

## Build

Run these commands from the repository root. Inside `firmware/`, omit
`-d firmware`. The first build downloads the AVR toolchain and megaTinyCore.

```sh
pio run -d firmware -e attiny1616
```

The `attiny1616` environment in `platformio.ini` uses the Arduino
framework, Atmel megaAVR 1.10.0 and megaTinyCore 2.6.11. It builds for
10 MHz with TCD0 as the `millis()` timer. The output is
`firmware/.pio/build/attiny1616/firmware.hex`.

Without `-e`, PlatformIO builds both the AVR firmware and the native test
executable. Select `attiny1616` for firmware-only builds and uploads.

## Prebuilt firmware

Use the [Intel HEX](releases/1.0.0/OLE-ATtiny1616-1.0.0.hex) with AVRDUDE
or the [raw BIN](releases/1.0.0/OLE-ATtiny1616-1.0.0.bin) with a programmer
that accepts binary input at flash address `0x0000`. Both contain the same
4,250 bytes of application flash. They contain no bootloader, EEPROM or fuse
settings. Verify the [checksums](releases/1.0.0/SHA256SUMS) from the repository
root before programming.

```sh
(cd firmware/releases/1.0.0 && sha256sum -c SHA256SUMS)
```

The build uses [megaTinyCore 2.6.11](https://github.com/SpenceKonde/megaTinyCore/tree/2.6.11)
(LGPL 2.1) and its tinyNeoPixel_Static library (LGPL 3). Keep the
[third-party notices](licenses/) with the firmware when redistributing it.

## Program over UPDI

Verify that the oscillator fuse selects 20 MHz and PA0 is configured for
UPDI. The core divides the oscillator by two. Building and uploading this
target leave the fuses unchanged.

The default programmer is `jtag2updi`. For a SerialUPDI adapter, set
`upload_protocol = serialupdi` in `platformio.ini`. On J2, pin 1 is UPDI,
pin 2 is VCC and pin 6 is GND. Replace the example port with the one
reported for your programmer. Use a programmer compatible with the board's
3.9 V supply. Leave the programmer's 5 V output disconnected.

To flash the prebuilt image with AVRDUDE and a jtag2updi adapter, run this
command from the repository root.

```sh
avrdude -p t1616 -c jtag2updi -P /dev/ttyUSB0 -U flash:w:firmware/releases/1.0.0/OLE-ATtiny1616-1.0.0.hex:i
```

To build and upload from source with PlatformIO, use these commands.

```sh
pio device list
pio run -d firmware -e attiny1616 -t upload --upload-port /dev/ttyUSB0
```

## Tests without hardware

Run the Unity suite with a host C++17 compiler. The suite is restricted to
the native environment. The second command builds and runs the standalone
runner through PlatformIO. The third runs the same tests with UBSan and
warnings as errors using only the host compiler and a POSIX shell.

```sh
pio test -d firmware
pio run -d firmware -e native -t exec
sh firmware/tests/run.sh
```

The tests exercise the controller and the firmware's `setup()` and `loop()`
with simulated GPIO, timers, sleep and pixel output. They cover rollover,
debounce, long holds, the LED supply ramp and recovery after pixel data loss.

After building `attiny1616`, run the timing check with Python 3 and PlatformIO
on the same PATH. It uses the toolchain's `avr-objdump` to trace the compiled
transmitter over 256 different 192-bit frames.

```sh
python3 firmware/tests/check_timing.py
```

## Pixel timing

The core includes `tinyNeoPixel_Static` for GRB packing, brightness, HSV
and gamma correction. The eight pixels use a fixed 24-byte buffer.

At 10 MHz on the ATtiny1616, `sendPixels()` writes to PA4 through VPORTA.
It sends each byte most significant bit first and preserves the other PORTA
outputs. The last bit of each byte uses its low interval to load the next
byte. The final bit leaves PA4 low.

| Pulse | AVRxt clocks | Nominal | Calculated at 9.5–10.5 MHz | V6 limit |
| --- | ---: | ---: | ---: | ---: |
| Zero high | 3 | 300 ns | 286–316 ns | 220–380 ns |
| Zero low | 9 | 900 ns | 857–947 ns | 580–1000 ns |
| One high | 7 | 700 ns | 667–737 ns | 580–1000 ns |
| One low | 7 | 700 ns | 667–737 ns | 580–1000 ns |

These calculations use the full-range ±5% oscillator tolerance in
[Microchip table 36-12](https://www.microchip.com/content/dam/mchp/documents/MCU08/ProductDocuments/DataSheets/ATtiny1614-16-17-DataSheet-DS40002204A.pdf#page=511)
and the [WS2812B-B-V6 timing limits](https://datasheet.lcsc.com/datasheet/pdf/f62a9043183a936d8e1a262068b5c29e.pdf#page=4).
The V6 data sheet specifies switching characteristics at 5 V and 25 °C.
Confirm signal integrity at the board's 3.9 V operating point when hardware
is available. The timing test covers the 10 MHz target only.

## S1 controls

See [Using the button](../README.md#using-the-button) for gestures and ranges.
The debounce interval is 20 ms. A missed second press leaves the setting
unchanged. Brightness steps every 30 ms during adjustment and is visible
in an active color mode. The minimum of 6 preserves at least two distinct
RGB outputs per band after gamma correction and 8-bit scaling. Speed steps
every 60 ms. Its preview uses all eight pixels at maximum speed.

## Power and wiring

S1 pulls PC0 low. R12 holds it high when released. PA0 remains available
for UPDI. The ADCs and unused digital input buffers are disabled. The
controller arms both edges on PC0 and checks the level again before
entering Power-down. The default `millis()` clock stops in this mode.

- When off, only S1 is needed to wake the controller. After a 15 s hold
  the controller waits in Power-down for a debounced release. R12 still
  draws about 260 µA at 3.9 V while the button is physically closed.
- At speed zero the controller sleeps after the static frame reaches the
  LEDs. The [RTC periodic interrupt timer](https://ww1.microchip.com/downloads/en/DeviceDoc/ATtiny1614-16-17-DataSheet-DS40002204A.pdf#page=297)
  wakes it to resend that frame without advancing the animation. The internal
  32.768 kHz clock and 32,768-cycle period give a nominal first interrupt
  after half a second and subsequent interrupts once per second.
- During animations the frame interval is 16 ms. The controller stays awake
  during button debounce, adjustments, confirmation windows and LED startup.

U9 switches the 3.9 V supply to LED1 through LED8 and their bypass capacitors.
PA5 controls LED_EN. R14 holds it low during reset. PA4 is the data output.
The firmware holds PA4 low during power transitions and waits 5 ms after
enabling U9 before sending data. On entry to off it sends black once and
holds PA4 low for 350 µs before turning U9 off. This exceeds the V6 reset
interval of 280 µs even at the fast clock limit. R15 connects QOD to LED_VCC
for controlled discharge.
On an older PCB the LEDs remain powered in off. If only the MCU resets while
the LEDs are powered, their previous frame may persist until the next update.

C16 and C17 bypass U9 IN and OUT respectively. C4 through C11 are on
LED_VCC. U5, S1 and J2 remain on VCC. The boost converter stays enabled
while VCAP powers it.

## Bench checks

1. With S1 released at reset, verify PA5 and PA4 are low and LED_VCC decays
   to ground. Check for unwanted flashes or repeated DIN activity.
2. Tap S1 and scope PA5, LED_VCC and PA4. Verify LED_VCC settles before the
   first data edge. Check the last LED supply and data at the lowest intended
   EDLC charge and maximum intended brightness.
3. Freeze the animation and check that successive frames are identical,
   roughly one second apart. Confirm a tap still advances the mode.
4. Cycle back to off. Check the low interval from the last data bit to the
   falling edge on PA5. Test the two adjustment gestures and their timeout.
   Hold S1 for 15 seconds. Release it and confirm the next tap wakes the board.
5. Disconnect USB and the programmer before checking standby. Compare off and
   active current at the same supply voltage and measurement point. Measure
   the regulated rail separately from the EDLC path. Converter losses,
   feedback current, charger and EDLC leakage contribute to the latter.
