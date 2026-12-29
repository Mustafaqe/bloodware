# Board reference

The complete typed interface lives in [app/board.blood](../app/board.blood). Functions that call hardware declare `needs { Board }`. USB and radio callbacks stay in the native bridge. Blood handles app behavior in `setup()` and `tick(ms)`.

## Pins on the tested S3 N16R8

| Pins | Use |
| --- | --- |
| GPIO48 | Onboard addressable RGB LED, reserved for `Board.rgb` |
| GPIO0 | BOOT button, input only. Pull up and read 0 when pressed |
| GPIO1–2, 4–18, 21, 37–44, 47 | General I/O allowed by this board profile, subject to your board wiring |
| GPIO19–20 | Native USB, reserved |
| GPIO3, 45, 46 | Strapping pins, reserved |
| GPIO22–36 | Missing or reserved for memory on this profile |

Use one peripheral per pin. The API checks protected pins and duplicate pins within a single bus setup. It cannot detect external wiring, pins shared between different calls, or a different board revision. Check the [S3 GPIO notes](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html) and your board schematic before connecting accessories. GPIO43/44 may be used by a USB-to-UART bridge.

## Common operations

| Calls on `Board` | Behavior |
| --- | --- |
| `rgb(r,g,b)`, `pixel(pin,r,g,b)` | RGB channels clamp to 0–255. Start at 16 or 32. The onboard driver skips repeated colors |
| `input(pin,pull_up)`, `read(pin)`, `write(pin,high)` | Initialize inputs before reading. Writes set output mode. Invalid reads return −1 |
| `adc(pin)`, `adc_mv(pin)`, `touch(pin)` | Raw ADC, calibrated millivolts, raw touch. Use eligible pins 1–18 for ADC and 1–14 for touch. Prefer ADC1 on 1–10 with Wi-Fi |
| `pwm(pin,hz,duty)`, `pwm_stop(pin)` | LEDC output, 8-bit duty 0–255. Stop before changing peripheral |
| `pulse_us(pin,high,timeout_us)` | Blocking pulse measurement, timeout at most one second. Zero means invalid or timed out |
| `log(text)`, `number(label,value)`, `serial_read()` | USB at 115200. Lines up to 240 bytes, labels up to 96. Logs can drop when the receiver is slow. Reads return −1 when empty |
| `millis()`, `micros()`, `every(slot,period_ms)` | Unsigned 32-bit clocks. Sixteen independent periodic slots 0–15, using unsigned elapsed time across wrap |
| `delay_ms(ms)`, `sleep_ms(ms)`, `deep_sleep_ms(ms)`, `restart()` | Delay blocks the app. Sleep uses timer wakeup. Deep sleep and restart run setup again. Stop radio activity first |
| `info()`, `cpu_mhz()`, `temperature_mc()` | Board details, frequency and die temperature in millidegrees Celsius. INT32_MIN means no temperature reading |
| `heap_free()`, `psram_free()`, `flash_size()`, `random()` | Byte counts and a 32-bit hardware RNG sample |
| `set(slot,value)`, `get(slot)` | 32 signed integer RAM slots, initially zero, lost on reset |
| `save(key,value)`, `load(key,fallback)`, `remove(key)` | Signed integer settings in the bloodware NVS namespace. Keys are 1–15 bytes. Avoid flash writes on every tick |

## Wi-Fi

`wifi_scan()` blocks briefly, uses station mode, returns a passive count or −1 and discards the results. `wifi_connect(ssid,password)` initiates a connection. Poll `wifi_connected()` before using `wifi_rssi()`, `wifi_ip(mut bytes)` or UDP. Supply at least four bytes for IPv4 in network order.

For a private project, put the following helper in **app/network.local.blood**, which Git ignores. Call `connect_home()` from setup. Firmware still contains the credentials, so do not share the binary.

```blood
pub fn connect_home() needs { Board } {
    if !Board.wifi_connect("YOUR_SSID", "YOUR_PASSWORD") {
        Board.log("Wi-Fi start failed")
    }
}
```

- `wifi_ap(ssid,password)` starts an access point. SSIDs are 1–32 bytes, AP passwords 8–63 bytes.
- `wifi_mode()` returns 0 off, 1 station, 2 AP or 3 AP+station. Scan, connect and AP operations select their own mode.
- `udp_begin(port)` opens one UDP socket. `udp_send(host,port,data)` supports up to 1400 bytes. `udp_read(mut data)` returns bytes copied, 0 when idle, or −1 for an invalid operation. Excess data is discarded. UDP provides no authentication.
- `wifi_off()` shuts down the socket and Wi-Fi. The default app never starts Wi-Fi.

## Bluetooth LE

The [ESP32-S3](https://www.espressif.com/en/products/socs/esp32-s3) supports Bluetooth LE. This project provides a BLE peripheral using NimBLE. Bluetooth Classic serial is unavailable on this chip.

1. Run `./bw flash ble`. On a BLE client connect to **Bloodware**.
2. Open service `bd900001-4c42-4544-9000-00beef000001` and characteristic `bd900002-4c42-4544-9000-00beef000001`.
3. Subscribe to notifications. Write the single hex byte `20` for blue brightness 32, then `00` for off. A successful request triggers an `OK` notification.

`ble_begin(name)` accepts up to 20 bytes. Use `ble_advertise(true)` to start, `ble_advertising()` and `ble_connected()` to observe, and `ble_off()` to shut down. The characteristic supports read, write and notify. `ble_notify(data)` sets a 1–20 byte value and requests a notification when connected. Its return value does not confirm receipt. `ble_read(mut data)` needs a 20-byte buffer. It returns the next message length, 0 if empty or −1 on invalid state. The queue holds eight messages. New messages beyond capacity are dropped. The demo does not require pairing.

## External peripherals

Slice operations borrow data only during the call. For reads, create `let data = Vec.filled<u8>(20, 0)` and pass `mut data`. Check returned lengths before indexing. Pins and speeds are caller-selected.

| Driver | Setup and transfers |
| --- | --- |
| I²C controller | `i2c_begin(sda,scl,hz)` at 10 kHz–1 MHz. `i2c_probe(address)`, `i2c_write(address,data)`, `i2c_read(address,mut data)`. Addresses 8–119, 1–128 bytes. Separate transfers issue STOP |
| SPI controller | `spi_begin(sck,miso,mosi,cs)`, then `spi_transfer(hz,mode,mut data)`. Active-low CS, MSB first, modes 0–3, up to 40 MHz and 4096 bytes. Received bytes replace transmitted bytes |
| UART1 | `uart_begin(rx,tx,baud)` at 300–5000000 baud, 8N1. `uart_write(data)` up to 4096 bytes, `uart_read()` returns byte or −1 |
| I²S | `i2s_begin(bclk,ws,dout,din,rate)`, 8–96 kHz stereo 16-bit PCM. `i2s_write(data)` and `i2s_read(mut data)` use whole 4-byte frames, up to 4096 bytes |
| SDMMC | `sd_begin(clk,cmd,data0)` mounts one-bit SD without formatting. `sd_append(name,data)`, `sd_read(name,offset,mut data)` up to 65536 bytes. Root filenames only. `sd_end()` unmounts |
| TWAI / CAN | External transceiver required. `can_begin(tx,rx,kbps)` at 125, 250, 500 or 1000. `can_send(id,data)` queues a standard 11-bit data frame of up to 8 bytes. `can_receive(mut frame)` needs 10 bytes, returns count including the two big-endian ID bytes, 0 if idle. `can_end()` releases the driver |
| Pulse counter | `counter_begin(pin)`, `counter_read()`, `counter_clear()`, `counter_end()` count rising edges on one PCNT unit |
| RMT | `rmt_send(pin,pulses)` sends 1–48 pairs of high/low durations in microseconds, one byte per duration, range 1–255 |

There is no generic API for every register. Advanced USB host/OTG, camera/LCD, ULP, dedicated motor-control PWM, direct DMA, ESP-NOW and some other modes need [additional native drivers](development.md). External hardware support depends on wiring and the exact board.
