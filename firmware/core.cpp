#include "bridge.h"
#include <esp_sleep.h>
#include <esp_random.h>

static int32_t registers[32];
static uint32_t last[16];

extern "C" {
void w2c_env_bw_rgb(w2c_env *, u32 red, u32 green, u32 blue) {
  static uint32_t previous = UINT32_MAX;
  uint32_t color = (channel(red) << 16) | (channel(green) << 8) | channel(blue);
  if (color == previous) return;
  rgbLedWrite(48, channel(red), channel(green), channel(blue));
  previous = color;
}
void w2c_env_bw_log(w2c_env *e, u32 off, u32 len) {
  auto data = bytes(e, off, len);
  if (len <= 240 && Serial.availableForWrite() >= (int)len + 2) {
    Serial.write(data, len);
    Serial.println();
  }
}
void w2c_env_bw_number(w2c_env *e, u32 off, u32 len, u32 value) {
  if (len <= 96 && Serial.availableForWrite() >= (int)len + 16)
    Serial.printf("%.*s = %ld\n", (int)len, (char *)bytes(e, off, len), (long)(int32_t)value);
}
u32 w2c_env_bw_serial_read(w2c_env *) { return Serial.read(); }
void w2c_env_bw_info(w2c_env *) {
  if (Serial.availableForWrite() >= 96)
    Serial.printf("Bloodware %s | %u MHz | flash %u | PSRAM %u | RGB 48\n",
                  ESP.getChipModel(), ESP.getCpuFreqMHz(), ESP.getFlashChipSize(), ESP.getPsramSize());
}
u32 w2c_env_bw_millis(w2c_env *) { return millis(); }
u32 w2c_env_bw_micros(w2c_env *) { return micros(); }
u32 w2c_env_bw_every(w2c_env *, u32 slot, u32 period) {
  if (slot >= 16 || !period) return false;
  uint32_t now = millis();
  if (now - last[slot] < period) return false;
  last[slot] = now;
  return true;
}
void w2c_env_bw_delay_ms(w2c_env *, u32 ms) { delay(ms); }
u32 w2c_env_bw_random(w2c_env *) { return esp_random(); }
u32 w2c_env_bw_temperature_mc(w2c_env *) {
  float value = temperatureRead();
  return isfinite(value) ? (int32_t)(value * 1000) : INT32_MIN;
}
u32 w2c_env_bw_heap_free(w2c_env *) { return ESP.getFreeHeap(); }
u32 w2c_env_bw_psram_free(w2c_env *) { return ESP.getFreePsram(); }
u32 w2c_env_bw_flash_size(w2c_env *) { return ESP.getFlashChipSize(); }
u32 w2c_env_bw_cpu_mhz(w2c_env *) { return ESP.getCpuFreqMHz(); }
void w2c_env_bw_restart(w2c_env *) { ESP.restart(); }
u32 w2c_env_bw_sleep_ms(w2c_env *, u32 ms) {
  return ms && esp_sleep_enable_timer_wakeup(ms * 1000ULL) == ESP_OK && esp_light_sleep_start() == ESP_OK;
}
u32 w2c_env_bw_deep_sleep_ms(w2c_env *, u32 ms) {
  if (!ms || esp_sleep_enable_timer_wakeup(ms * 1000ULL) != ESP_OK) return false;
  esp_deep_sleep_start();
  return false;
}
u32 w2c_env_bw_get(w2c_env *, u32 slot) { return slot < 32 ? registers[slot] : 0; }
u32 w2c_env_bw_set(w2c_env *, u32 slot, u32 value) {
  if (slot >= 32) return false;
  registers[slot] = value;
  return true;
}
}
