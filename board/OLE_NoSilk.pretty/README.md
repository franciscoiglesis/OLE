# OLE component footprints

These project-local variants of the [KiCad footprint libraries](https://gitlab.com/kicad/libraries/kicad-footprints) keep the component outlines and markings off the printed artwork. Silkscreen shapes and pin labels were removed and reference fields were hidden. The S1 variant also preserves OLE’s existing chamfered pads next to J2.

Use the OLE_NoSilk library when updating the assigned footprints. The two board-only Graphics footprints supply the printed artwork. The assembly layers retain component details.

The original footprints are by the KiCad library contributors. These modified footprints retain the [KiCad libraries license](LICENSE.md).
