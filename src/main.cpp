#include <Arduino.h>
#include "config.h"
#include "parking_manager.h"
#include "gate_controller.h"
#include "network_mqtt.h"

void setup() {
  Serial.begin(115200);
  Serial.println("================================================");
  Serial.println("  HE THONG BAI DO XE MINI THONG MINH IOT (ESP32)");
  Serial.println("       Nhom 19 - De tai 13 - Khoa CNTT/DTVT     ");
  Serial.println("================================================");

  // Khởi tạo các module
  parkingManager_init();
  gateController_init();
  networkMqtt_init();

  Serial.println("-> He thong da khoi tao xong tat ca module!");
}

void loop() {
  // Cập nhật chu trình xử lý của từng module (hoàn toàn Non-blocking)
  gateController_update();
  parkingManager_update();
  networkMqtt_update();
}