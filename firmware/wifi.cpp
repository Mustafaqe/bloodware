#include "bridge.h"
#include <WiFi.h>
#include <WiFiUdp.h>
static WiFiUDP udp;
static bool listening;

static bool credentials(w2c_env *e, u32 ssid, u32 n, u32 password, u32 m, String &name, String &key) {
  WiFi.persistent(false);
  return n && text_arg(e, ssid, n, 32, name) && text_arg(e, password, m, 63, key);
}

extern "C" {
u32 w2c_env_bw_wifi_mode(w2c_env *) { return WiFi.getMode(); }
u32 w2c_env_bw_wifi_scan(w2c_env *) {
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) return error_result;
  int count = WiFi.scanNetworks(false, false, true, 160);
  WiFi.scanDelete();
  return count < 0 ? error_result : (u32)count;
}
u32 w2c_env_bw_wifi_connect(w2c_env *e, u32 ssid, u32 n, u32 password, u32 m) {
  String name, key;
  if (!credentials(e, ssid, n, password, m, name, key) || !WiFi.mode(WIFI_STA)) return false;
  return WiFi.begin(name.c_str(), key.c_str()) != WL_CONNECT_FAILED;
}
u32 w2c_env_bw_wifi_connected(w2c_env *) { return WiFi.isConnected(); }
u32 w2c_env_bw_wifi_rssi(w2c_env *) { return WiFi.isConnected() ? WiFi.RSSI() : 0; }
u32 w2c_env_bw_wifi_ip(w2c_env *e, u32 off, u32 len) {
  if (len < 4 || !WiFi.isConnected()) return false;
  IPAddress addr = WiFi.localIP();
  uint8_t *dest = bytes(e, off, len);
  for (int i = 0; i < 4; ++i) dest[i] = addr[i];
  return true;
}
u32 w2c_env_bw_wifi_ap(w2c_env *e, u32 ssid, u32 n, u32 password, u32 m) {
  String name, key;
  return m >= 8 && credentials(e, ssid, n, password, m, name, key) &&
         WiFi.mode(WIFI_AP) && WiFi.softAP(name.c_str(), key.c_str());
}
u32 w2c_env_bw_wifi_off(w2c_env *) {
  if (listening) udp.stop();
  listening = false;
  return WiFi.mode(WIFI_OFF);
}
u32 w2c_env_bw_udp_begin(w2c_env *, u32 port) {
  if (!port || port > 65535) return false;
  if (listening) udp.stop();
  listening = udp.begin(port);
  return listening;
}
u32 w2c_env_bw_udp_send(w2c_env *e, u32 off, u32 n, u32 port, u32 data, u32 len) {
  String host;
  if (!listening || !port || port > 65535 || !n || !len || len > 1400 ||
      !text_arg(e, off, n, 253, host) || !udp.beginPacket(host.c_str(), port)) return false;
  return udp.write(bytes(e, data, len), len) == len && udp.endPacket();
}
u32 w2c_env_bw_udp_read(w2c_env *e, u32 data, u32 len) {
  if (!listening || !len) return error_result;
  if (!udp.parsePacket()) return 0;
  int count = udp.read(bytes(e, data, len), len);
  udp.clear();
  return count;
}
}
