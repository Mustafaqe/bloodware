#include "bridge.h"
static uint32_t pwm_hz[49];

extern "C" {
u32 w2c_env_bw_input(w2c_env *, u32 pin, u32 pull_up) {
  if (pin != 0 && !io_pin(pin)) return false;
  pinMode(pin, pull_up ? INPUT_PULLUP : INPUT);
  pwm_hz[pin] = 0;
  return true;
}
u32 w2c_env_bw_read(w2c_env *, u32 pin) {
  return pin == 0 || io_pin(pin) ? digitalRead(pin) : error_result;
}
u32 w2c_env_bw_write(w2c_env *, u32 pin, u32 high) {
  if (!io_pin(pin)) return false;
  pinMode(pin, OUTPUT);
  pwm_hz[pin] = 0;
  digitalWrite(pin, high ? HIGH : LOW);
  return true;
}
u32 w2c_env_bw_adc(w2c_env *, u32 pin) {
  return io_pin(pin) && pin <= 18 ? analogRead(pin) : error_result;
}
u32 w2c_env_bw_adc_mv(w2c_env *, u32 pin) {
  return io_pin(pin) && pin <= 18 ? analogReadMilliVolts(pin) : error_result;
}
u32 w2c_env_bw_touch(w2c_env *, u32 pin) {
  return io_pin(pin) && pin <= 14 ? touchRead(pin) : error_result;
}
u32 w2c_env_bw_pwm(w2c_env *, u32 pin, u32 hz, u32 duty) {
  if (!io_pin(pin) || !hz || duty > 255) return false;
  if (pwm_hz[pin] != hz || !ledcReadFreq(pin)) {
    if (pwm_hz[pin]) ledcDetach(pin);
    pwm_hz[pin] = 0;
    if (!ledcAttach(pin, hz, 8)) return false;
    pwm_hz[pin] = hz;
  }
  return ledcWrite(pin, duty);
}
u32 w2c_env_bw_pwm_stop(w2c_env *, u32 pin) {
  if (!io_pin(pin) || !pwm_hz[pin]) return false;
  pwm_hz[pin] = 0;
  return ledcDetach(pin);
}
u32 w2c_env_bw_pixel(w2c_env *, u32 pin, u32 r, u32 g, u32 b) {
  if (!io_pin(pin)) return false;
  rgbLedWrite(pin, channel(r), channel(g), channel(b));
  return true;
}
u32 w2c_env_bw_pulse_us(w2c_env *, u32 pin, u32 high, u32 timeout) {
  if (!io_pin(pin) || timeout > 1000000) return 0;
  return pulseIn(pin, high ? HIGH : LOW, timeout);
}
}
