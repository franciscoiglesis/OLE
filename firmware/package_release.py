"""Build local ATtiny1616 downloads for a GitHub release."""

import argparse
import json
import re
from hashlib import sha256
from pathlib import Path
from shutil import copyfile
from subprocess import check_output, run
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile


def add_sources(archive, folder, prefix, patterns):
    for pattern in patterns:
        files = sorted(folder.glob(pattern))
        if not files:
            raise FileNotFoundError(folder / pattern)
        for file in files:
            relative = file.relative_to(folder)
            if file.is_file() and not file.is_symlink() and not any(
                part.startswith(".") or part == "__pycache__" for part in relative.parts
            ):
                archive.write(file, prefix / relative)


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("version", help="Release version, e.g. 1.1.0")
version = parser.parse_args().version
if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
    parser.error("Use a version such as 1.1.0 without a leading v.")

firmware = Path(__file__).resolve().parent
output = firmware.parent / "dist" / version
name = f"OLE-ATtiny1616-{version}"
target = ["-d", firmware, "-e", "attiny1616"]
run(["pio", "run", *target], check=True)
metadata = check_output(["pio", "project", "metadata", *target, "--json-output"])
build = json.loads(metadata)["attiny1616"]
includes = [Path(path) for path in build["includes"]["build"]]
core = next((path.parent.parent for path in includes if path.name == "megatinycore"), None)
if core is None:
    parser.error("Could not locate the megaTinyCore sources in the PlatformIO build.")

output.mkdir(parents=True, exist_ok=True)
with TemporaryDirectory(dir=output) as tmp:
    work = Path(tmp)
    hexfile = work / f"{name}.hex"
    binary = work / f"{name}.bin"
    sums = work / "SHA256SUMS"
    bundle = work / f"{name}.zip"
    copyfile(Path(build["prog_path"]).with_suffix(".hex"), hexfile)
    run(["pio", "pkg", "exec", "-p", "platformio/toolchain-atmelavr", "--",
         "avr-objcopy", "-I", "ihex", "-O", "binary", hexfile, binary], check=True)
    sums.write_bytes("".join(
        f"{sha256(path.read_bytes()).hexdigest()}  {path.name}\n" for path in (hexfile, binary)
    ).encode("ascii"))

    # Ship the matching build inputs and notices with the programmer images.
    base = Path(name)
    with ZipFile(bundle, "w", compression=ZIP_DEFLATED) as archive:
        for path in (hexfile, binary, sums):
            archive.write(path, base / path.name)
        archive.writestr(f"{name}/README.md", f"""# OLE {version} for ATtiny1616

Match the PCB revision before flashing. Run `sha256sum -c SHA256SUMS` here.
See the [programming guide](https://github.com/franciscoiglesis/OLE/blob/v{version}/firmware/README.md).

Rebuild with `pio run -d source/firmware -e attiny1616`. To use the bundled
core, set `platform_packages = framework-arduino-megaavr-megatinycore@symlink://../megaTinyCore`
in `source/firmware/platformio.ini`. Keep the sources and licenses with the images.
""")
        add_sources(archive, firmware.parent / "LICENSES", base / "licenses", ["*.txt"])
        add_sources(archive, firmware, base, ["licenses/*.txt"])
        add_sources(archive, firmware, base / "source/firmware",
                    ["platformio.ini", "include/**/*.h", "src/**/*.cpp", "tests/**/*.cpp",
                     "tests/**/*.h", "tests/*.py", "tests/*.sh"])
        add_sources(archive, core, base / "source/megaTinyCore",
                    ["LICENSE.md", "package.json", "cores/megatinycore/**/*", "variants/txy6/*",
                     "libraries/tinyNeoPixel_Static/*"])
    for path in (hexfile, binary, sums, bundle):
        path.replace(output / path.name)
print(f"Firmware files written to {output}")
