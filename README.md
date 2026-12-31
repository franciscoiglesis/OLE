# OLE · Open LED Earring

OLE is a rechargeable earring with eight individually addressable RGB LEDs.
Use one button to select a rainbow or one of eight color bands, adjust
brightness and speed, or freeze the animation. A 20 F supercapacitor stores
energy and charges via USB-C.

<p align="center">
  <img src="docs/photos/ole-front.png" width="36%" alt="Front of OLE with eight RGB LEDs around the controller and six programming pads at the bottom">
  <img src="docs/photos/ole-back.png" width="36%" alt="Back of OLE with the horizontal supercapacitor in the center, USB-C on the left and the button at the bottom">
</p>

*KiCad renders of the assembled board, with the mounting hole at the top.
See the [angled view and STEP models](board/OLE.3dshapes/README.md).*

**Source revision 1.1.0** · [Download firmware and JLCPCB files from GitHub Releases](https://github.com/franciscoiglesis/OLE/releases)

Choose the release that matches your PCB. Firmware 1.1.0 requires R16 to
measure the supercapacitor voltage and dim the LEDs as the charge falls.
If the matching release is unavailable, build from the corresponding source.

**Prototype status.** The design passed the project's KiCad checks, host
simulations and timing tests on the compiled AVR code. Charging time, runtime,
sleep current, LED waveforms and mechanical fit still need bench validation.
The electrical values below are design targets or calculations.

## Start here

| Task | Files |
| --- | --- |
| Charge OLE and use the button | [Quick guide with animations (HTML)](docs/quickguide/index.html) · [Print guide (US Letter PDF)](docs/quickguide/OLE-Quick-Guide.pdf) |
| Open the hardware in KiCad 10 | [Project](board/OLE.kicad_pro) · [Schematic](board/OLE.kicad_sch) · [PCB](board/OLE.kicad_pcb) |
| Order the board and assembly | [JLCPCB order files and placement instructions](#jlcpcb-assembly) |
| Flash the prebuilt firmware | [Download and verify the firmware](firmware/README.md#prebuilt-firmware) |
| Build or program the ATtiny1616 | [PlatformIO project](firmware/platformio.ini) · [Firmware guide](firmware/README.md) |
| Change the button gestures or animations | [Controller](firmware/include/Earring.h) |
| Inspect the LED driver, power switch and sleep logic | [Hardware interface](firmware/src/main.cpp) |

### Build and test from source

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html),
Python 3 and a C++17 compiler for your computer. Run these commands from the
repository root.

```sh
pio run -d firmware -e attiny1616
pio test -d firmware
python3 firmware/tests/check_timing.py
```

The first command produces `firmware/.pio/build/attiny1616/firmware.hex`.
The other two run the host tests and check the AVR instructions that drive
the LEDs. All three work without a connected earring.

## Using the button

The earring starts off. Tap **S1** to wake it. Each tap advances one step
through **rainbow → eight color bands → off**.

| Action | First press | Next step |
| --- | --- | --- |
| Advance one mode | 30 ms to under 1 s | Release |
| Adjust brightness | 1 s to under 3 s | Release, then press and hold again within 1.5 s |
| Adjust speed | 3 s to under 15 s | Release, then press and hold again within 1.5 s |

During the second press, the value moves back and forth between its limits.
Release to keep the setting until reset. If you miss the 1.5 s window, the
setting stays unchanged.

- **Brightness** starts at 16 and ranges from 6 to 100. Select a color mode
  first to see the changes. At low charge the LEDs may stay dim even as you
  increase the setting. They recover your selected brightness as you recharge.
- **Speed** starts at 24 and ranges from 0 to 100. The LED gauge takes
  three seconds to sweep from zero to full speed. Release at zero to freeze
  the animation.
- **Long hold** turns the LEDs off after 15 s. Release the button to unlock it.

## Power and charging

| Stage | Parts | Nominal behavior |
| --- | --- | --- |
| USB-C input | J4, U8 HUSB237 | 5 V input with VSET tied to ground |
| Supercapacitor charger | U3 CN3125, C1 | 79.2 mA constant current, then 2.856 V constant voltage |
| Voltage sensing | R16, U5 PA2 | 15 kΩ in series from VCAP to ADC0 input AIN2 |
| Boost converter | U1 TPS61070 | 3.90 V for the ATtiny1616 and the LED switch |
| LED switch | U9 TPS22919 | PA5 connects the LED rail only when needed |
| Display | LED1–LED8, WS2812B-B-V6 | PA4 drives the eight pixels in GRB order |

The [CN3125](https://datasheet.lcsc.com/datasheet/pdf/bbc335548944dc2a0f0c95095e91329d.pdf#page=7)
uses R11 = 15 kΩ for charge current and R9/R10 = 137 kΩ/100 kΩ for the
voltage limit.

With the LEDs off, the ideal constant-current estimate from 0 V is
`C × ΔV / I = 20 F × 2.856 V / 0.0792 A ≈ 12 minutes`. A 25 F part would
take about 15 minutes under the same assumptions. Current taper, temperature,
capacitance tolerance and the running electronics affect actual charge time.
The nominal stored energy at 20 F is about 82 J. Usable energy depends on
load and the [boost converter](https://www.ti.com/lit/ds/symlink/tps61070.pdf).
The converter remains connected when the display is off.

### Adaptive brightness

The firmware applies the lower of your brightness setting and the limit below.
At the default setting of 16, dimming starts just below 1.70 V. Higher settings
start dimming earlier. The limit also applies to the speed gauge and frozen
animations. You can still change the selected brightness while the limit is
active.

| Supercapacitor voltage | ≤ 1.20 V | 1.40 V | 1.60 V | 1.80 V | 2.00 V | 2.20 V | ≥ 2.40 V |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Maximum brightness | 6 | 8 | 12 | 20 | 35 | 60 | 100 |

The [voltage monitor](firmware/README.md#voltage-monitor) interpolates
between these provisional limits. The minimum stays at 6 while the display
is on. Actual runtime gains and the lowest usable voltage still need bench
measurements.

## Building the board

1. Open the project with the standard KiCad symbol and footprint libraries
   installed. Keep the local libraries next to the project. The schematic
   contains manufacturer part numbers and LCSC codes where applicable.
2. Review the two-layer, 1.6 mm PCB and the assembly layers before ordering.
   The decorative silkscreen omits component outlines and references. Keep
   **Subtract soldermask from silkscreen** enabled when plotting Gerbers.
3. Before connecting power or fitting C1, check for shorts between VCC and
   GND. S1 sits behind the six J2 programming contacts. Check that
   the [switch's metal tabs](https://jlcpcb.com/partdetail/119400-K2_1107ST_A4DW06/C118141)
   do not bridge contacts when the button is pressed or released.
4. Fit **C1 after reflow**. The footprint is for a horizontal CDA
   CXP-3R0206R-TW, 20 F, 3 V, with a 12.5 mm diameter, 25 mm body and
   5 mm lead spacing. Form the radial leads onto the two rear surface pads.
   Pad 1 is positive (`VCAP`) and pad 2 is ground. Check polarity and
   secure the body independently of the solder joints.
   KiCad excludes seven courtyard overlaps around C1. The nominal STEP
   model puts its closest neighbor, J4, about 1.34 mm away. Check the
   fit with the actual capacitor and formed leads before soldering.
5. Use the 2.1 mm hole H1 for the mounting hardware. Check clearances,
   insulation, strain relief and temperature on the bench before wearing it.

### JLCPCB assembly

Download all three files from the **Assets** section of the same
[GitHub release](https://github.com/franciscoiglesis/OLE/releases).
Upload `OLE.zip` for the bare PCB. For assembly on both sides, also supply
`OLE_bom.csv` and `OLE_positions.csv`. Revision 1.1.0 uses 21 part numbers
for 44 placements. Fit C1 separately after assembly.

To regenerate these files after editing the board, update the PCB from the
schematic, save it and run [Fabrication Toolkit 5.3.1](https://github.com/bennymeg/Fabrication-Toolkit/releases/tag/5.3.1)
in KiCad 10. Set the archive name to `OLE`, refill the zones, exclude DNP
parts from the BOM and disable automatic translations. Review the three
order files in `board/production/` and copy them to `dist/1.1.0/`.
Keep the [firmware package](firmware/README.md#package-a-release) for the
same revision there. Attach those files to the corresponding GitHub release
after verification. Git ignores these local exports.

LED1–LED8 use [Worldsemi WS2812B-B-V6, C52941391](https://jlcpcb.com/partdetail/Worldsemi-LED/C52941391).
The PCB retains 1.50 × 0.90 mm pads. The [V6 drawing](https://datasheet.lcsc.com/datasheet/pdf/f62a9043183a936d8e1a262068b5c29e.pdf#page=2)
recommends 1.50 × 1.00 mm pads at the same centers.

The schematic specifies manual rotation offsets for U1 (+180°), U3 (−90°),
U5 (−90°) and U9 (+180°).
Check rotations in the JLCPCB placement preview before ordering. On D8, the
single lead must line up with pad 3 (GND) on the back of the board.

If the preview shows a mismatch, adjust `FT Rotation Offset` on that schematic
symbol only. Add the correction to any existing offset, update the PCB from
the schematic and regenerate the placement file. If you enable AutoTranslate,
the toolkit adds the manual offset to its automatic correction.

## Programming connector

Flash through **UPDI on J2**. USB-C is the charging input. The following
layout matches the front view above, with H1 at the top and J2 at the bottom.

| J2 row | Left | Center | Right |
| --- | --- | --- | --- |
| Toward the LEDs | 5 · MCU TX | 3 · NC | 1 · UPDI |
| Toward the tip | 6 · GND | 4 · MCU RX | 2 · VCC |

J2 has 2.54 mm pitch and 0.73 mm plated holes. Use spring contacts on
the front. Leave the holes clear for S1 on the back. Pin 2 is the regulated
3.9 V rail. Keep the programmer's 5 V supply disconnected from this pin.
Use a programmer compatible with the target voltage. Verify the 20 MHz
oscillator fuse and UPDI configuration before flashing. See the
[upload instructions](firmware/README.md#program-over-updi) and
[bench checklist](firmware/README.md#bench-checks).

## License

Unless otherwise stated, this project is licensed under
[Apache-2.0](LICENSES/Apache-2.0.txt) for software and firmware, and
[CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt)
for hardware designs and associated manufacturing files,
where applicable.

Third-party materials retain their respective licenses. See the notices for
[firmware dependencies](firmware/licenses/), [KiCad footprints](board/OLE_NoSilk.pretty/LICENSE.md)
and [KiCad 3D models](board/OLE.3dshapes/KiCad/LICENSE.md).

## Disclaimer

This project and its accompanying materials are provided “as is”, without warranties of any kind, express or implied, including warranties of accuracy, reliability, safety, or fitness for a particular purpose.

You are responsible for assessing whether the project is suitable for your intended use, testing it under the expected conditions, and putting appropriate safeguards in place. Consider the consequences of failure or misuse, especially where people, property, or data could be at risk.

To the fullest extent permitted by applicable law, the authors and contributors disclaim liability for any loss, injury, or damage arising from the use, misuse, modification, distribution, or inability to use this project or anything derived from it. This includes personal injury, property damage, data loss, and financial loss.

This notice does not modify the applicable license terms, override separate written agreements, or limit any rights or obligations that cannot be waived by law.
