# Development guide

## Toolchain

Tested on Linux x86-64 with Blood 0.0.26, Clang and LLD 23, Arduino-ESP32 3.3.12 and esptool 5.6. Use the [Blood installation guide](https://github.com/anomalyco/blood#get-started) and [Arduino CLI](https://arduino.github.io/arduino-cli/). Install the ESP32 core and esptool if missing.

```sh
index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$index"
arduino-cli core install esp32:esp32@3.3.12 --additional-urls "$index"
python3 -m venv .venv
.venv/bin/python -m pip install 'esptool>=5,<6'
export BW_PYTHON="$PWD/.venv/bin/python"
./bw doctor
```

The CLI also detects esptool in an existing ESP-IDF environment. `BW_PORT` overrides USB discovery. `BW_JOBS=2` limits parallel compiler jobs on smaller machines. The first build downloads WABT into the ignored build directory. Subsequent builds can run offline with the tools and core installed.

| Command | What happens |
| --- | --- |
| `./bw check` | Check, lint and compile your Blood app to WebAssembly |
| `./bw test` | Run Blood tests, binding and partition tests, simulate examples, then check the current app |
| `./bw build [example]` | Generate a native ESP32-S3 image under `.build/arduino/` |
| `./bw flash [example]` | Rebuild, validate the connected board, write the app and verify it |
| `./bw run [example]` | Flash and open the USB monitor |
| `./bw monitor` | Monitor an existing program, Ctrl+C to exit |
| `./bw backup` | Save and verify the entire board image in a private folder |
| `./bw selftest` | Flash the hardware test, read USB, and require eight checks and the completion marker |
| `./bw flash` | Return to your app after testing |

The hardware test overwrites the current app, briefly advertises the BLE service, runs a passive Wi-Fi scan, and writes and removes the NVS key `bloodware/bw_test`. Reserve that key. The simulator uses synthetic inputs and runs the compiled module in Node. Neither mock results nor pin rejection demonstrate physical sensor transfers.

## File map

- **app/main.blood** contains the editable app. Add other `.blood` files next to it. Keep unit tests beside the logic they cover. Blood reports an empty test selection as an error.
- **app/board.blood** declares the externally implemented Board service. **app/entry.blood** exports the two calls the native runtime invokes.
- **examples/** contains standalone replacements for main.blood. For examples, the build copies just the manifest, Board, entry point and selected source into a temporary package.
- **bw** stages the package privately in `.build/src`, adds the Wasm linker flag, and compiles to `.build/app.wasm`. It uses wasm2c and selects native driver files by imported symbol. C++ and Wasm exchange i32 values and borrowed slices. Avoid putting credentials in tracked files. Keep the whole build directory private.
- **firmware/** contains the C++ drivers, Wasm host and partition layout. Generated C is never committed. Native code and external drivers run with hardware privileges.
- **tests/** runs example modules, checks interface names and argument counts, verifies editor task parity, and tests partition rejection. **tools/** handles backup, upload, self-test output and editor installation.

## Add a hardware function

For example, expose the ESP32 core count with a new declaration inside `Board` in `app/board.blood`.

```blood
fn cores() -> u32 = "bw_cores"
```

Add `firmware/chip.cpp` with the corresponding symbol. Keep the function name and opening parenthesis together for automatic driver discovery.

```cpp
#include "bridge.h"

extern "C" u32 w2c_env_bw_cores(w2c_env *) {
  return ESP.getChipCores();
}
```

Call it from a function with `needs { Board }`. For example, add this inside setup.

```blood
if Board.cores() == 2 { Board.log("Dual core") }
```

Run `./bw test` and `./bw build` before flashing. For a slice such as `data: [u8]`, use two u32 parameters for offset and length, and obtain a checked pointer with `bytes(env, offset, length)`. Check the transfer size and pins first. Copy any data needed by background callbacks before returning. Never store a pointer to Blood linear memory or invoke the module from an interrupt.

## Verification on the reference board

The N16R8 board booted the default app, the radios demo, diagnostics and the combined self-test. The combined test checked memory, GPIO0 and rejection of GPIO19 writes, RAM slots, NVS, station mode, simultaneous Wi-Fi and BLE advertising, stopping advertising and shutting down Wi-Fi. The default app was restored afterward.

An external BLE client, Wi-Fi association, UDP exchange, sleep/wakeup and physical external peripherals were not exercised. The peripheral demo was cross-compiled and simulated. Check your wiring and test each peripheral with a known device before relying on it.
