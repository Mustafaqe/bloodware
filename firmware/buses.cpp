#include "bridge.h"
#include <SPI.h>
#include <Wire.h>
#include <ESP_I2S.h>

namespace {
bool i2cReady, uartReady, audioReady;
int chipSelect = -1;
I2SClass audio;
bool validAddress(u32 addr) { return i2cReady && addr >= 8 && addr <= 119; }
}

extern "C" {
u32 w2c_env_bw_i2c_begin(w2c_env *, u32 sda, u32 scl, u32 hz) {
  if (!distinct_pins({sda, scl}) || hz < 10000 || hz > 1000000) return false;
  if (i2cReady) Wire.end();
  i2cReady = Wire.begin((int)sda, (int)scl, hz);
  return i2cReady;
}
u32 w2c_env_bw_i2c_probe(w2c_env *, u32 addr) {
  if (!validAddress(addr)) return false;
  Wire.beginTransmission((uint8_t)addr);
  return Wire.endTransmission() == 0;
}
u32 w2c_env_bw_i2c_write(w2c_env *e, u32 addr, u32 data, u32 len) {
  if (!validAddress(addr) || !len || len > 128) return error_result;
  Wire.beginTransmission((uint8_t)addr);
  auto count = Wire.write(bytes(e, data, len), len);
  return Wire.endTransmission() == 0 ? count : error_result;
}
u32 w2c_env_bw_i2c_read(w2c_env *e, u32 addr, u32 data, u32 len) {
  if (!validAddress(addr) || !len || len > 128) return error_result;
  auto out = bytes(e, data, len);
  auto n = Wire.requestFrom((uint8_t)addr, (size_t)len);
  return n ? Wire.readBytes(out, n) : error_result;
}
u32 w2c_env_bw_spi_begin(w2c_env *, u32 clk, u32 miso, u32 mosi, u32 cs) {
  if (!distinct_pins({clk, miso, mosi, cs})) return false;
  if (chipSelect >= 0) SPI.end();
  chipSelect = cs;
  pinMode(cs, OUTPUT);
  digitalWrite(cs, HIGH);
  SPI.begin(clk, miso, mosi, cs);
  return true;
}
u32 w2c_env_bw_spi_transfer(w2c_env *e, u32 hz, u32 mode, u32 data, u32 len) {
  if (chipSelect < 0 || !hz || hz > 40000000 || mode > 3 || !len || len > 4096) return false;
  auto buffer = bytes(e, data, len);
  SPI.beginTransaction(SPISettings(hz, MSBFIRST, mode));
  digitalWrite(chipSelect, LOW);
  SPI.transfer(buffer, len);
  digitalWrite(chipSelect, HIGH);
  SPI.endTransaction();
  return true;
}
u32 w2c_env_bw_uart_begin(w2c_env *, u32 rx, u32 tx, u32 baud) {
  if (!distinct_pins({rx, tx}) || baud < 300 || baud > 5000000) return false;
  Serial1.begin(baud, SERIAL_8N1, rx, tx);
  uartReady = (bool)Serial1;
  return uartReady;
}
u32 w2c_env_bw_uart_write(w2c_env *e, u32 data, u32 len) {
  return uartReady && len <= 4096 ? Serial1.write(bytes(e, data, len), len) : error_result;
}
u32 w2c_env_bw_uart_read(w2c_env *) { return uartReady ? Serial1.read() : error_result; }
u32 w2c_env_bw_i2s_begin(w2c_env *, u32 clk, u32 ws, u32 dout, u32 din, u32 rate) {
  if (!distinct_pins({clk, ws, dout, din}) || rate < 8000 || rate > 96000) return false;
  if (audioReady) audio.end();
  audio.setPins(clk, ws, dout, din);
  audioReady = audio.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  return audioReady;
}
u32 w2c_env_bw_i2s_write(w2c_env *e, u32 data, u32 len) {
  return audioReady && len <= 4096 && len % 4 == 0 ? audio.write(bytes(e, data, len), len) : error_result;
}
u32 w2c_env_bw_i2s_read(w2c_env *e, u32 data, u32 len) {
  return audioReady && len <= 4096 && len % 4 == 0 ? audio.readBytes((char *)bytes(e, data, len), len) : error_result;
}
}
