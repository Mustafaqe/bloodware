// Execute real Blood WebAssembly with deterministic board inputs.
import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const [file, demo] = process.argv.slice(2);
const module = new WebAssembly.Module(readFileSync(file));
const messages = [], pixels = [], calls = [];
const slots = new Map(), settings = new Map(), times = new Map();
let now = 0;
const buffer = (off, len) => new Uint8Array(app.memory.buffer, off, len);
const text = (off, len) => new TextDecoder().decode(buffer(off, len));
const mock = {
  bw_log: (p, n) => messages.push(text(p, n)),
  bw_number: (p, n, v) => messages.push(text(p, n) + "=" + v),
  bw_rgb: (...pixel) => pixels.push(pixel),
  bw_every: (slot, period) => {
    if (now - (times.get(slot) ?? 0) < period) return 0;
    times.set(slot, now);
    return 1;
  },
  bw_set: (k,v) => { slots.set(k,v); return 1; },
  bw_get: k => slots.get(k) ?? 0,
  bw_save: (p,n,v) => { settings.set(text(p,n),v); return 1; },
  bw_load: (p,n,v) => settings.get(text(p,n)) ?? v,
  bw_remove: (p,n) => settings.delete(text(p,n)),
  bw_flash_size: () => 16777216, bw_psram_free: () => 6000000,
  bw_temperature_mc: () => 40000, bw_input: () => 1,
  bw_read: () => now < 500 ? 1 : 0,
  bw_serial_read: () => now < 500 ? 114 : 98,
  bw_wifi_scan: () => 3, bw_wifi_off: () => 1,
  bw_wifi_mode: () => calls.includes("bw_wifi_off") ? 0 : 1,
  bw_ble_begin: (p,n) => text(p,n) === "Bloodware",
  bw_ble_advertise: () => 1, bw_ble_advertising: () => 1, bw_ble_connected: () => 1,
  bw_ble_notify: () => 1,
  bw_ble_read: (p,n) => { buffer(p,n)[0] = 42; return 1; },
  bw_i2c_begin: (sda,scl) => sda === 8 && scl === 9,
  bw_i2c_probe: addr => addr === 60,
};
const env = {};
for (const item of WebAssembly.Module.imports(module)) {
  assert.match(item.name, /^bw_/);
  env[item.name] = (...args) => {
    calls.push(item.name);
    return mock[item.name]?.(...args) ?? 0;
  };
}
const { exports: app } = new WebAssembly.Instance(module, { env });
app.__wasm_call_ctors();
app.bw_setup();
for (now of [0, 499, 500, 999, 1000, 2000, 10000]) app.bw_tick(now);
assert.equal(messages.some(s => s.startsWith("unexpected")), false);
switch (demo) {
  case "radios":
    assert.ok(messages.includes("BLE advertising") && messages.includes("BLE sent"));
    assert.deepEqual(pixels.map(p => p[1]), [32,32,0,0,32,32,32]);
    assert.ok(calls.indexOf("bw_wifi_off") < calls.indexOf("bw_ble_begin"));
    break;
  case "wifi": assert.equal(messages.filter(m => m === "Wi-Fi networks=3").length, 2); break;
  case "ble": assert.deepEqual(pixels[0], [0,0,42]); break;
  case "button": assert.deepEqual(pixels[2], [0,0,48]); break;
  case "serial": assert.deepEqual(pixels[0], [32,0,0]); assert.deepEqual(pixels[2], [0,0,32]); break;
  case "i2c": assert.ok(messages.includes("I2C device (decimal)=60")); break;
  case "diagnostics":
    for (const s of ["NVS OK", "Flash and PSRAM OK", "RAM slots OK", "USB protected"]) assert.ok(messages.includes(s));
    assert.equal(settings.size, 0);
    break;
  case "selftest": assert.equal(messages.filter(m => m.startsWith("PASS")).length, 8); break;
  case "peripherals": assert.ok(messages.includes("Pin validation complete")); break;
}
console.log("simulated", demo);
