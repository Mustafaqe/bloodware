"""Flash only a recognized factory layout. Never use Arduino's merged image."""
import hashlib
import struct
import sys
from pathlib import Path

MIB = 1048576
APP = 0x10000
TABLE = 0x8000
ORIGINAL = [(1, 2, 0x9000, 0x5000), (0, 0, APP, MIB),
            (1, 64, 0x110000, 0xee0000), (1, 3, 0xff0000, 0x10000)]
EXPANDED = [ORIGINAL[0], (0, 0, APP, 3*MIB),
            (1, 64, 0x310000, 0xce0000), ORIGINAL[-1]]


def layout(data):
    rows = []
    for offset in range(0, min(len(data), 0xc00), 32):
        entry = data[offset:offset+32]
        if len(entry) != 32:
            break
        if entry[:16] == b"\xeb\xeb" + b"\xff" * 14:
            if entry[16:] != hashlib.md5(data[:offset]).digest():
                raise ValueError("Partition table checksum mismatch")
            if rows not in (ORIGINAL, EXPANDED):
                raise ValueError("Unsupported layout. Expected the documented factory layout")
            return rows
        magic, kind, subtype, start, size, name, flags = struct.unpack("<HBBII16sI", entry)
        if magic != 0x50aa or flags:
            break
        rows.append((kind, subtype, start, size))
    raise ValueError("Invalid or unverified partition table")


def flash(port, directory, backup=None):
    import esptool
    image = (directory / "firmware.ino.bin").read_bytes()
    table = (directory / "firmware.ino.partitions.bin").read_bytes()
    if not image or image[0] != 0xe9 or len(image) > 3*MIB or layout(table) != EXPANDED:
        raise ValueError("Unexpected image or partition layout")
    esp = esptool.detect_chip(port)
    try:
        if esp.CHIP_NAME != "ESP32-S3":
            raise ValueError("Expected ESP32-S3")
        esp = esp.run_stub()
        esptool.attach_flash(esp)
        if (esp.flash_id() >> 16) & 255 != 0x18:
            raise ValueError("Expected 16 MiB flash")
        current = layout(esp.read_flash(TABLE, 4096))
        writes = [(APP, image)]
        if len(image) > current[1][3]:
            if not backup:
                raise ValueError("App exceeds 1 MiB. See README before changing partitions")
            saved = Path(backup).read_bytes()
            if len(saved) != 16*MIB or hashlib.md5(saved).hexdigest() != esp.flash_md5sum(0, len(saved)):
                raise ValueError("Expansion requires a matching full backup of this board")
            print("Expanding factory slot to 3 MiB. Original model will require restoration.")
            writes.insert(0, (TABLE, table))
        esptool.write_flash(esp, writes)
        esptool.verify_flash(esp, writes)
    finally:
        esp.hard_reset()


if __name__ == "__main__":
    try:
        flash(sys.argv[1], Path(sys.argv[2]), *sys.argv[3:])
    except ValueError as ex:
        sys.exit(str(ex))
