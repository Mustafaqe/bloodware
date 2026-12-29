#include "bridge.h"
#include <driver/pulse_cnt.h>

namespace {
pcnt_unit_handle_t unit;
pcnt_channel_handle_t input;
}
extern "C" {
void w2c_env_bw_counter_end(w2c_env *) {
  if (!unit) return;
  pcnt_unit_stop(unit);
  pcnt_unit_disable(unit);
  if (input) pcnt_del_channel(input);
  pcnt_del_unit(unit);
  input = nullptr;
  unit = nullptr;
}
u32 w2c_env_bw_counter_begin(w2c_env *e, u32 pin) {
  if (unit || !io_pin(pin)) return false;
  pcnt_unit_config_t config{};
  config.low_limit = -32767;
  config.high_limit = 32767;
  config.flags.accum_count = 1;
  if (pcnt_new_unit(&config, &unit) != ESP_OK) return false;
  pcnt_chan_config_t chan{};
  chan.edge_gpio_num = pin;
  chan.level_gpio_num = -1;
  if (pcnt_new_channel(unit, &chan, &input) != ESP_OK ||
      pcnt_channel_set_edge_action(input, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD) != ESP_OK ||
      pcnt_unit_add_watch_point(unit, config.high_limit) != ESP_OK ||
      pcnt_unit_enable(unit) != ESP_OK || pcnt_unit_clear_count(unit) != ESP_OK ||
      pcnt_unit_start(unit) != ESP_OK) {
    w2c_env_bw_counter_end(e);
    return false;
  }
  return true;
}
u32 w2c_env_bw_counter_read(w2c_env *) {
  int value;
  return unit && pcnt_unit_get_count(unit, &value) == ESP_OK ? value : error_result;
}
u32 w2c_env_bw_counter_clear(w2c_env *) { return unit && pcnt_unit_clear_count(unit) == ESP_OK; }
u32 w2c_env_bw_rmt_send(w2c_env *e, u32 pin, u32 off, u32 len) {
  if (!io_pin(pin) || !len || len > 96 || len % 2) return false;
  const auto durations = bytes(e, off, len);
  rmt_data_t symbols[48]{};
  for (u32 i = 0; i < len; i += 2) {
    if (!durations[i] || !durations[i+1]) return false;
    symbols[i/2].level0 = 1;
    symbols[i/2].duration0 = durations[i];
    symbols[i/2].duration1 = durations[i+1];
  }
  if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) return false;
  bool ok = rmtWrite(pin, symbols, len / 2, RMT_WAIT_FOR_EVER);
  rmtDeinit(pin);
  return ok;
}
}
