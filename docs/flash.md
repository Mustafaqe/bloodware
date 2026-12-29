# Flash layout and recovery

Run `./bw backup` before changing firmware. The command reads the connected 16 MiB S3 in 64 KiB blocks, compares the device and backup digests, and saves a private binary plus SHA-256 checksum in `~/.local/state/esp32-backups/`. A `.partial` file is incomplete. Images may contain secrets. Keep them out of Git.

## Supported partition tables

| Partition | Original | Expanded |
| --- | --- | --- |
| Bootloader | 0x0000 | unchanged |
| Partition table | 0x8000 | replaced only during expansion |
| NVS | 0x9000, 20 KiB | unchanged |
| Factory app | 0x10000, 1 MiB | 0x10000, 3 MiB |
| Model | 0x110000, 0xEE0000 bytes | remaining area reserved from 0x310000 |
| Core dump | 0xFF0000, 64 KiB | unchanged |

Normal `./bw flash` writes only the app. Apps using settings or radios can update NVS at runtime. Stock OTA layouts, encrypted partitions, and boards without a compatible installed bootloader are outside this workflow.

## Expanding an original board

**This invalidates the original model partition.** Only do this if you need an app larger than 1 MiB and can restore the full original image. The tested board already has the expanded layout. Expansion is never part of an editor task.

```sh
./bw backup
# Supply the actual path printed by the backup command.
./bw flash radios --expand "$HOME/.local/state/esp32-backups/YOUR-BACKUP.bin"
```

The CLI requires a byte-for-byte matching device digest before expansion. If a running app has changed flash, make a fresh backup. Only an oversized image on the original layout triggers expansion. The new table is generated from [partitions.csv](../firmware/partitions.csv).

## Restore the entire board

Use the matching backup from **this exact board**, with the monitor closed. Restoring replaces all firmware, partitions, settings and data written since that backup. Use the esptool 5.x Python environment shown by `./bw doctor`. Set the path variables before running.

```sh
(
  set -eu
  cd "$HOME/.local/state/esp32-backups"
  image=YOUR-BACKUP.bin
  test "$(stat -c %s "$image")" -eq 16777216
  sha256sum -c "$image.sha256"
  "${BW_PYTHON:-python3}" -m esptool --chip esp32s3 --port "${BW_PORT:-/dev/ttyACM0}" write-flash 0 "$image"
)
```

The saved model needs the full original image. Reinstalling only the old application cannot restore its partition or model data.
