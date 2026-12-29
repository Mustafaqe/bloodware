#include "bridge.h"

static w2c_app app;
static w2c_env host{&app};

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  if (!psramFound() || ESP.getFreePsram() < 2 * 1024 * 1024) {
    for (;;) {
      Serial.println("Bloodware requires octal PSRAM on ESP32-S3");
      delay(1000);
    }
  }
  wasm_rt_init();
  wasm2c_app_instantiate(&app, &host);
  w2c_app_0x5F_wasm_call_ctors(&app);
  w2c_app_bw_setup(&app);
}

void loop() {
  w2c_app_bw_tick(&app, millis());
  delay(5);
}
