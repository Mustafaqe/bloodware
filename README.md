# ![Bloodware](docs/bloodware.png)

Write ESP32-S3 apps in [Blood](https://github.com/anomalyco/blood). Edit [app/main.blood](app/main.blood), save, and run the **Bloodware • Flash current app** task in VS Code or Zed. The default program blinks the onboard RGB LED green once per second.

```blood
pub fn setup() needs { Board } {
    Board.log("Hello, ESP32-S3")
}

pub fn tick(ms: u32) needs { Board } {
    if ms % 1000 < 500 {
        Board.rgb(0, 32, 0)
    } else {
        Board.rgb(0, 0, 0)
    }
}
```

`setup` runs once after reset. `tick` runs repeatedly with the uptime in milliseconds. It yields to FreeRTOS for 5 ms between calls. Use `Board.every(0, 1000)` for periodic work without holding up the rest of the loop.

## Start here

This version targets an **ESP32-S3 N16R8** with 16 MiB quad flash, 8 MiB octal PSRAM, native USB Serial/JTAG and a GPIO48 RGB LED. The build host is Linux x86-64. Other chips, board revisions and partition layouts need porting.

See [toolchain setup](docs/development.md#toolchain) for install commands.

1. Install [Blood 0.0.26](https://github.com/anomalyco/blood/releases/tag/v0.0.26), Clang 16+, LLD with `wasm-ld`, Python 3.10+, Node 18+, curl, tar and [Arduino CLI](https://arduino.github.io/arduino-cli/). Install Espressif's `esp32:esp32` core 3.3.12.
2. Install esptool 5.x for backup and upload. The tool looks for it in Python and ESP-IDF environments. Set `BW_PYTHON` to select a different Python interpreter.
3. Open the **bloodware** directory in your editor. [Editor setup](editors/README.md) covers highlighting, snippets and tasks.
4. Run the following in the project terminal. The first native build downloads the checksum-pinned WABT 1.0.42 toolchain to `.build/`.

```sh
./bw doctor
./bw test
./bw build
./bw backup
./bw flash
./bw monitor
```

**Flashing replaces the current app.** Stop the monitor with Ctrl+C before uploading. The CLI identifies a single Espressif USB-JTAG serial device or uses `BW_PORT=/dev/ttyACM0`. It checks the chip, flash size and partition layout, writes the app at 0x10000, then verifies it. It refuses an unknown partition table. Review [backup, layout and recovery](docs/flash.md) before working with a different board. Never flash the merged Arduino image for this project.

To flash and open USB in one step, run `./bw run`. For the eight on-device checks, run `./bw selftest`, then `./bw flash` to restore your app. Both commands replace the current app.

## Try an example

```sh
./bw examples
./bw build radios
./bw flash radios
./bw flash                 # return to your own app
```

Examples replace the entry file for a single build. Your source stays untouched. To customize one, copy its contents to `app/main.blood` and keep or adapt your tests.

| Example | What to expect |
| --- | --- |
| [button](examples/button.blood) | Press BOOT after reset to change the LED from green to blue |
| [serial](examples/serial.blood) | Send r, g, b or 0 over USB |
| [wifi](examples/wifi.blood) | Count visible Wi-Fi networks with a passive scan |
| [ble](examples/ble.blood) | Set blue brightness by writing a byte to a BLE characteristic |
| [radios](examples/radios.blood) | Scan Wi-Fi, switch it off, advertise BLE and send notifications |
| [diagnostics](examples/diagnostics.blood) | Inspect memory, BOOT, settings storage and temperature |
| [selftest](examples/selftest.blood) | Exercise Wi-Fi and BLE together, then stop both radios |
| [i2c](examples/i2c.blood) | Probe I²C addresses on SDA 8 and SCL 9 with a connected device |
| [peripherals](examples/peripherals.blood) | Compile bus drivers and exercise reserved-pin rejection |

## How it works

[Blood's WebAssembly target](https://github.com/anomalyco/blood/blob/dev/docs/targets.md) produces a module with `bw_*` imports. WABT translates it to C. Arduino-ESP32 compiles the module and matching driver files to a native Xtensa image. No PC or interpreter is needed after upload. The module uses PSRAM. The C++ bridge validates memory ranges, maps the imported functions to hardware, and handles USB and the scheduler.

- [Board API and pin map](docs/board.md) covers all bindings, radio setup and limitations.
- [Build, testing and new drivers](docs/development.md) explains how to add another peripheral.
- [Flash recovery](docs/flash.md) explains what changes on the device.

This is an experimental board-specific framework. The Wi-Fi and BLE APIs are intended for development. The BLE demo accepts unauthenticated nearby writes. Keep credentials and personal data out of examples, logs and Git.

## License

[MIT](LICENSE). The bundled editor sources retain their upstream MIT notices. Blood, WABT, Arduino-ESP32 and their dependencies carry their own licenses.
