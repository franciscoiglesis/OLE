"""Check the compiled AVRxt pixel loop, including byte boundaries and clock error."""

from pathlib import Path
import re
import subprocess


def instructions():
    elf = Path(__file__).resolve().parents[1] / ".pio/build/attiny1616/firmware.elf"
    if not elf.is_file():
        raise SystemExit("Build the attiny1616 environment first.")
    dump = subprocess.check_output(
        ["pio", "pkg", "exec", "-p", "platformio/toolchain-atmelavr", "--",
         "avr-objdump", "-d", "-C", str(elf)], text=True
    )
    # Every instruction in this function occupies one 16-bit word. Reject
    # unexpected code instead of assuming a cycle count for it.
    function = dump.split("<sendPixels()>:\n", 1)[1].split("\n\n", 1)[0]
    for line in function.splitlines():
        match = re.fullmatch(r"\s*[\da-f]+:\s+[\da-f]{2} [\da-f]{2}\s+(\w+)\s*(.*)", line)
        if not match:
            raise ValueError(line)
        op, operands = match.groups()
        yield op, operands.split(";")[0].strip().split(", ")


def waveform(code, data):
    # Simulate the instructions from the interrupt mask to its restoration.
    # Give every other output bit a known value, including PA5 (LED_EN).
    port = 0b10101101
    regs = {"0x01": port, "0x3f": 0x80}
    pc = cycles = index = 0
    edges = []
    while cycles < 4000:
        op, args = code[pc]
        a, b = args[0], args[-1]
        pc += 1
        if op in ("in", "mov"):
            regs[a] = regs[b]
        elif op == "ldi":
            regs[a] = int(b, 0)
        elif op == "andi":
            regs[a] &= int(b, 0)
        elif op == "ori":
            regs[a] |= int(b, 0)
        elif op == "ld":
            assert b.endswith("+")
            regs[a] = data[index]
            index += 1
            cycles += 1
        elif op == "out":
            if a == "0x3f":
                assert regs[b] == 0x80 and index == len(data)
                return edges
            assert a == "0x01" and regs[b] & ~0x10 == port
            assert bool(regs[b] & 0x10) == (len(edges) % 2 == 0)
            edges.append(cycles)
        elif op == "dec":
            regs[a] -= 1
            zero = regs[a] == 0
        elif op == "sbrc":
            if not regs[a] & (1 << int(b)):
                pc += 1
                cycles += 1
        elif op in ("rjmp", "breq"):
            if op == "rjmp" or zero:
                pc += int(a[1:]) // 2
                cycles += 1
        elif op not in ("cli", "nop"):
            raise ValueError(op)
        cycles += 1
    raise AssertionError("Pixel loop did not finish")


def check():
    if not __debug__:
        raise SystemExit("Run with Python assertions enabled.")
    code = list(instructions())
    for first in range(256):
        data = bytes((first + 37 * i) % 256 for i in range(24))
        edges = waveform(code, data)
        assert len(edges) == 2 * 192
        for i in range(192):
            bit = (data[i // 8] >> (7 - i % 8)) & 1
            high = edges[2 * i + 1] - edges[2 * i]
            # V6 high and low limits in ns at both ends of the ±5% range.
            for mhz in (9.5, 10.5):
                ns = high * 1000 / mhz
                assert (580 <= ns <= 1000 if bit else 220 <= ns <= 380), (i, bit, mhz, ns)
                if i < 191:  # The final low is the inter-frame reset.
                    low = (edges[2 * i + 2] - edges[2 * i + 1]) * 1000 / mhz
                    assert 580 <= low <= 1000, (i, bit, mhz, low)
    print("Passed 256 frames of 192 bits at 9.5 and 10.5 MHz")


if __name__ == "__main__":
    check()
