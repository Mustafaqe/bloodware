#include "bridge.h"
#include <BLEDevice.h>
#include <BLEServer.h>

namespace {
constexpr auto serviceId = "bd900001-4c42-4544-9000-00beef000001";
constexpr auto textId = "bd900002-4c42-4544-9000-00beef000001";
BLEServer *server;
BLECharacteristic *message;
struct Packet { uint8_t len, data[20]; };
QueueHandle_t inbox;
class Receiver : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic, ble_gap_conn_desc *) override {
    String value = characteristic->getValue();
    if (value.isEmpty() || value.length() > 20) return;
    Packet packet{};
    packet.len = value.length();
    memcpy(packet.data, value.c_str(), packet.len);
    xQueueSend(inbox, &packet, 0);
  }
} receiver;
}

extern "C" {
u32 w2c_env_bw_ble_begin(w2c_env *e, u32 off, u32 len) {
  String name;
  if (server || !len || !text_arg(e, off, len, 20, name)) return false;
  if (!inbox) inbox = xQueueCreate(8, sizeof(Packet));
  if (!inbox || !BLEDevice::init(name)) return false;
  xQueueReset(inbox);
  server = BLEDevice::createServer();
  if (!server) return false;
  auto service = server->createService(serviceId);
  if (!service) return false;
  message = service->createCharacteristic(textId, BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY);
  if (!message) return false;
  message->setCallbacks(&receiver);
  message->setValue("Bloodware");
  if (!service->start()) return false;
  auto adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(serviceId);
  adv->setScanResponse(true);
  adv->setName(name);
  return true;
}
u32 w2c_env_bw_ble_advertise(w2c_env *, u32 enabled) {
  if (!message) return false;
  server->advertiseOnDisconnect(enabled);
  auto adv = BLEDevice::getAdvertising();
  return enabled ? adv->start() : adv->stop();
}
u32 w2c_env_bw_ble_advertising(w2c_env *) {
  return server && BLEDevice::getAdvertising()->isAdvertising();
}
u32 w2c_env_bw_ble_connected(w2c_env *) { return server && server->getConnectedCount(); }
u32 w2c_env_bw_ble_notify(w2c_env *e, u32 off, u32 len) {
  if (!message || !len || len > 20) return false;
  message->setValue(bytes(e, off, len), len);
  if (!server->getConnectedCount()) return false;
  message->notify();
  return true;
}
u32 w2c_env_bw_ble_read(w2c_env *e, u32 off, u32 len) {
  if (!message || len < 20) return error_result;
  Packet packet;
  if (!xQueueReceive(inbox, &packet, 0)) return 0;
  memcpy(bytes(e, off, len), packet.data, packet.len);
  return packet.len;
}
void w2c_env_bw_ble_off(w2c_env *) {
  if (BLEDevice::getInitialized()) BLEDevice::deinit(false);
  server = nullptr;
  message = nullptr;
}
}
