#include "bridge.h"
#include <SD_MMC.h>

namespace {
bool mounted;
bool filename(w2c_env *e, u32 off, u32 len, String &name) {
  if (!mounted || !len || !text_arg(e, off, len, 64, name)) return false;
  for (char ch : name)
    if (!isalnum((unsigned char)ch) && ch != '-' && ch != '_' && ch != '.') return false;
  if (name.startsWith(".")) return false;
  name = "/" + name;
  return true;
}
}

extern "C" {
u32 w2c_env_bw_sd_begin(w2c_env *, u32 clk, u32 cmd, u32 d0) {
  if (mounted || !distinct_pins({clk, cmd, d0})) return false;
  mounted = SD_MMC.setPins(clk, cmd, d0) && SD_MMC.begin("/sdcard", true, false);
  return mounted;
}
u32 w2c_env_bw_sd_append(w2c_env *e, u32 off, u32 n, u32 data, u32 len) {
  String name;
  if (!filename(e, off, n, name) || len > 65536) return error_result;
  auto file = SD_MMC.open(name, FILE_APPEND);
  return file ? file.write(bytes(e, data, len), len) : error_result;
}
u32 w2c_env_bw_sd_read(w2c_env *e, u32 off, u32 n, u32 offset, u32 data, u32 len) {
  String name;
  if (!filename(e, off, n, name) || len > 65536) return error_result;
  auto file = SD_MMC.open(name, FILE_READ);
  return file && file.seek(offset) ? file.read(bytes(e, data, len), len) : error_result;
}
void w2c_env_bw_sd_end(w2c_env *) {
  if (mounted) SD_MMC.end();
  mounted = false;
}
}
