#include "bridge.h"
#include <driver/twai.h>

static bool running;
extern "C" {
u32 w2c_env_bw_can_begin(w2c_env *, u32 tx, u32 rx, u32 kbps) {
  if (running || !distinct_pins({tx, rx})) return false;
  twai_general_config_t config = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)tx, (gpio_num_t)rx, TWAI_MODE_NORMAL);
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  switch (kbps) {
    case 125: timing = TWAI_TIMING_CONFIG_125KBITS(); break;
    case 250: timing = TWAI_TIMING_CONFIG_250KBITS(); break;
    case 500: break;
    case 1000: timing = TWAI_TIMING_CONFIG_1MBITS(); break;
    default: return false;
  }
  if (twai_driver_install(&config, &timing, &filter) != ESP_OK) return false;
  running = twai_start() == ESP_OK;
  if (!running) twai_driver_uninstall();
  return running;
}
u32 w2c_env_bw_can_send(w2c_env *e, u32 id, u32 off, u32 len) {
  if (!running || id > 0x7ff || len > 8) return false;
  twai_message_t msg{};
  msg.identifier = id;
  msg.data_length_code = len;
  memcpy(msg.data, bytes(e, off, len), len);
  return twai_transmit(&msg, 0) == ESP_OK;
}
u32 w2c_env_bw_can_receive(w2c_env *e, u32 off, u32 len) {
  if (!running || len < 10) return error_result;
  twai_message_t msg{};
  if (twai_receive(&msg, 0) != ESP_OK || msg.extd || msg.rtr || msg.data_length_code > 8) return 0;
  auto dest = bytes(e, off, len);
  dest[0] = msg.identifier >> 8;
  dest[1] = msg.identifier & 255;
  memcpy(dest + 2, msg.data, msg.data_length_code);
  return 2 + msg.data_length_code;
}
void w2c_env_bw_can_end(w2c_env *) {
  if (!running) return;
  twai_stop();
  twai_driver_uninstall();
  running = false;
}
}
