"""Read a 16 MiB ESP32-S3 into a private directory with esptool 5.x."""
import hashlib
import os
import sys
from datetime import datetime
from pathlib import Path

import esptool


def backup(port):
    os.umask(0o077)
    base = Path.home() / ".local/state/esp32-backups"
    base.mkdir(parents=True, exist_ok=True)
    esp = esptool.detect_chip(port)
    try:
        if esp.CHIP_NAME != "ESP32-S3":
            raise SystemExit("Expected ESP32-S3")
        esp = esp.run_stub()
        esptool.attach_flash(esp)
        if (esp.flash_id() >> 16) & 255 != 0x18:
            raise SystemExit("Expected 16 MiB flash")
        target = base / datetime.now().strftime("bloodware-%Y%m%d-%H%M%S.bin")
        partial = target.with_suffix(".partial")
        size, chunk = 16 * 1024 * 1024, 65536
        blank = b"\xff" * chunk
        with partial.open("xb") as f:
            for addr in range(0, size, chunk):
                if addr % 1048576 == 0:
                    print(f"{addr // 1048576} / 16 MiB", flush=True)
                expected = esp.flash_md5sum(addr, chunk)
                data = blank if expected == hashlib.md5(blank).hexdigest() else esp.read_flash(addr, chunk)
                if len(data) != chunk or hashlib.md5(data).hexdigest() != expected:
                    raise SystemExit(f"Backup mismatch at {addr:#x}")
                f.write(data)
        image = partial.read_bytes()
        if len(image) != size or hashlib.md5(image).hexdigest() != esp.flash_md5sum(0, size):
            raise SystemExit("Full flash verification failed")
        partial.rename(target)
        target.with_suffix(".bin.sha256").write_text(hashlib.sha256(image).hexdigest() + "  " + target.name + "\n")
        print("Verified", target)
    finally:
        esp.hard_reset()


if __name__ == "__main__":
    backup(sys.argv[1])
