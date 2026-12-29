#include "bridge.h"
#include <Preferences.h>

namespace {
Preferences prefs;
bool opened;
bool openKey(w2c_env *env, u32 off, u32 len, String &key) {
  if (!len || !text_arg(env, off, len, 15, key)) return false;
  if (!opened) opened = prefs.begin("bloodware", false);
  return opened;
}
}
extern "C" {
u32 w2c_env_bw_save(w2c_env *env, u32 off, u32 len, u32 value) {
  String key;
  return openKey(env, off, len, key) && prefs.putInt(key.c_str(), (int32_t)value) == 4;
}
u32 w2c_env_bw_load(w2c_env *env, u32 off, u32 len, u32 fallback) {
  String key;
  if (!openKey(env, off, len, key) || !prefs.isKey(key.c_str())) return fallback;
  return prefs.getInt(key.c_str(), (int32_t)fallback);
}
u32 w2c_env_bw_remove(w2c_env *env, u32 off, u32 len) {
  String key;
  return openKey(env, off, len, key) && prefs.remove(key.c_str());
}
}
