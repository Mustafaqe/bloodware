"""Check the live serial transcript of examples/selftest.blood after flashing."""
import sys
import time

CHECKS = {
    "memory", "input and USB guard", "RAM", "NVS", "Wi-Fi station",
    "concurrent BLE advertising and Wi-Fi", "BLE stop", "Wi-Fi off",
}


def verify(lines):
    passed = set()
    for line in lines:
        line = line.strip()
        print(line, flush=True)
        if line.startswith("PASS "):
            passed.add(line[5:])
        if line == "Self-test complete":
            if not CHECKS - passed:
                return
            break
    raise RuntimeError("Incomplete device test. Missing " + ", ".join(sorted(CHECKS - passed)))


def read(port):
    import serial
    with serial.Serial(port, 115200, timeout=0.4) as stream:
        deadline = time.monotonic() + 25
        while time.monotonic() < deadline:
            line = stream.readline()
            if line:
                yield line.decode(errors="replace")


if __name__ == "__main__":
    try:
        verify(read(sys.argv[1]))
    except RuntimeError as exc:
        sys.exit(str(exc))
