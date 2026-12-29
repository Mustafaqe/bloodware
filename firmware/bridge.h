#pragma once
#include <Arduino.h>
#include "app.h"

struct w2c_env {
  w2c_app *app;
};

// Offsets are untrusted 32-bit Wasm addresses. Never keep a borrowed view
// after the call. A later allocation can relocate linear memory.
inline uint8_t *bytes(w2c_env *env, u32 off, u32 len) {
  auto &memory = env->app->w2c_memory;
  if (off > memory.size || len > memory.size - off) wasm_rt_trap(WASM_RT_TRAP_OOB);
  return memory.data + off;
}

inline bool text_arg(w2c_env *env, u32 off, u32 len, u32 limit, String &out) {
  if (len > limit) return false;
  if (!len) { out = ""; return true; }
  const char *start = (const char *)bytes(env, off, len);
  if (memchr(start, 0, len)) return false;
  out = String(start, len);
  return out.length() == len;
}

// S3 N16R8. Reserve flash, octal PSRAM, USB, strapping pins and onboard RGB.
inline bool io_pin(u32 p) {
  return (p >= 1 && p <= 18 && p != 3) || p == 21 || (p >= 37 && p <= 44) || p == 47;
}
inline bool distinct_pins(std::initializer_list<u32> pins) {
  uint64_t used = 0;
  for (u32 pin : pins) {
    if (!io_pin(pin) || (used & (1ULL << pin))) return false;
    used |= 1ULL << pin;
  }
  return true;
}

inline uint8_t channel(u32 x) { return x > 255 ? 255 : x; }
constexpr u32 error_result = UINT32_MAX;
