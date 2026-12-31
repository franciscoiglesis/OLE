# OLE assembly models

<p align="center">
  <img src="../../docs/photos/ole-angle.png" width="48%" alt="Oblique rear view showing the bent supercapacitor leads, USB-C opening and push button">
</p>

Open [OLE.kicad_pcb](../OLE.kicad_pcb) in KiCad 10 and choose **View → 3D Viewer**.
Enable **Models marked DNP** in the Appearance panel to see C1. It is marked
DNP for assembly and soldered by hand afterward. J2 is a set of programming
contacts, H1 is a mounting hole and the two graphics footprints supply artwork.

The PCB and local footprint libraries use `${KIPRJMOD}` paths. Keep the
`board` directory together. All 15 STEP files for the 45 fitted parts are
included, so the viewer needs no system 3D model library.

## Package drawings

The six models in this folder use nominal dimensions or the midpoint of the
specified range. Dimensions below include the leads and are in millimeters.
The finishes, pin indicators and bend profiles are illustrative. Check the
actual parts and the hand-formed leads before relying on the clearances.

| Ref | STEP model | X × Y × height | Package drawing |
| --- | --- | --- | --- |
| L1 | [Murata LQH32PN4R7NNCL](Murata_LQH32PN4R7NNCL.step) | 3.20 × 2.50 × 1.55 | [JELF243A_0091H-01, §5](https://datasheet.lcsc.com/datasheet/pdf/fabbfae27ab050f6f29f8b72938fb06c.pdf#page=2) |
| S1 | [HRO K2-1107ST-A4DW-06](HRO_K2-1107ST-A4DW-06.step) | 8.00 × 3.70 × 2.50 | [K2-1107ST](https://www.lcsc.com/datasheet/C118141.pdf) |
| U1 | [TI TPS61070DDCR](TI_TPS61070_DDC0006A.step) | 2.80 × 2.90 × 0.90 | [DDC0006A](https://www.ti.com/lit/ds/symlink/tps61070.pdf#page=26) |
| U3 | [Consonance CN3125](Consonance_CN3125_SOIC-8.step) | 6.00 × 4.90 × 1.55 | [SOIC-8 with exposed pad](https://datasheet.lcsc.com/datasheet/pdf/bbc335548944dc2a0f0c95095e91329d.pdf#page=11) |
| U5 | [Microchip ATtiny1616-MNR](Microchip_ATtiny1616_VQFN-20.step) | 3.00 × 3.00 × 0.85 | [20-lead VQFN](https://ww1.microchip.com/downloads/en/DeviceDoc/ATtiny1614-16-17-DataSheet-DS40002204A.pdf#page=577) |
| U8 | [Hynetek HUSB237-AA001-DN06R](Hynetek_HUSB237_DFN-6.step) | 2.00 × 2.00 × 0.75 | [DFN-6L, Figure 6](https://datasheet.lcsc.com/datasheet/pdf/a4fdf13ab715186a88dee33034feb416.pdf#page=11) |

The [C1 model](../Capacitor_OLE.3dshapes/) shows a 12.5 mm diameter,
25 mm long [CDA CXP-3R0206R-TW](https://en.cda-cap.com/wp-content/uploads/2025/08/EN_Bus_Elx_DS_4011_CXP_Series.pdf)
with 5 mm lead spacing. The modeled body sits 0.5 mm above the PCB.

## KiCad models

The eight unmodified files in [KiCad](KiCad/) cover the resistors, ceramic
capacitors, RGB LEDs, D8, U9 and J4. They come from the
[KiCad 3D model library](https://gitlab.com/kicad/libraries/kicad-packages3D)
by the KiCad library contributors and retain the
[KiCad libraries license](KiCad/LICENSE.md) and original model credits.
