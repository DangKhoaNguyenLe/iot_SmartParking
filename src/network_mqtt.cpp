#include "network_mqtt.h"
#include "config.h"
#include "parking_manager.h"
#include "gate_controller.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

static WiFiClient espClient;
static PubSubClient mqttClient(espClient);

static unsigned long last_publish_time = 0;
static unsigned long last_mqtt_reconnect_time = 0;
static unsigned long last_wifi_check_time = 0;
static String client_id;

// Hàm xử lý bản tin Downlink nhận từ MQTT Broker
static void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String cmd = "";
  for (unsigned int i = 0; i < length; i++) {
    cmd += (char)payload[i];
  }
  cmd.trim();
  cmd.toUpperCase();

  Serial.printf("[MQTT Sub] Topic: %s | Lenh: %s\n", topic, cmd.c_str());

  if (String(topic) == T_GATE_CMD) {
    if (cmd == "OPEN") {
      // Kiểm tra 2 lớp (Fail-safe): Nếu bãi đầy thì từ chối mở barie
      if (parkingManager_isFull()) {
        Serial.println("[MQTT Downlink] TU CHOI OPEN: Bai do xe da day! (Fail-safe)");
        mqttClient.publish(T_EVENT, "OPEN_DENIED_FULL", false);
        parkingManager_beepAlert(6);
      } else {
        Serial.println("[MQTT Downlink] CHAP NHAN OPEN: Mo barie tu xa");
        gateController_triggerArrival("MQTT Remote");
        mqttClient.publish(T_GATE_ST, "OPEN", true);
      }
    } else if (cmd == "CLOSE") {
      Serial.println("[MQTT Downlink] CHAP NHAN CLOSE: Dong barie tu xa");
      gateController_closeGateRemote();
      mqttClient.publish(T_GATE_ST, "CLOSED", true);
    }
  }
}

// Kết nối lại MQTT Broker (Hoàn toàn phi chặn)
static void reconnectMqtt() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  unsigned long current_time = millis();
  if (current_time - last_mqtt_reconnect_time < 5000) {
    return; // Chỉ thử lại mỗi 5 giây để không nghẽn CPU
  }
  last_mqtt_reconnect_time = current_time;

  Serial.printf("[MQTT] Dang ket noi Broker %s:%d...\n", MQTT_HOST, MQTT_PORT);

  // Cấu hình Last Will and Testament (LWT):
  // Khi ESP32 mất kết nối bất thường, Broker sẽ tự phát "offline" (retain = true)
  if (mqttClient.connect(client_id.c_str(), T_ONLINE, 0, true, "offline")) {
    Serial.println("[MQTT] -> KET NOI THANH CONG BROKER!");
    // Báo trạng thái online
    mqttClient.publish(T_ONLINE, "online", true);

    // Đăng ký nhận lệnh điều khiển từ xa
    mqttClient.subscribe(T_GATE_CMD);
    Serial.printf("[MQTT] Da subscribe topic dieu khien: %s\n", T_GATE_CMD);

    // Gửi ngay trạng thái hiện tại
    networkMqtt_publishStatus();
  } else {
    Serial.printf("[MQTT] Ket noi that bai, ma loi rc = %d. Se thu lai sau 5s.\n", mqttClient.state());
  }
}

void networkMqtt_init() {
  // Tạo Client ID ngẫu nhiên để không bị xung đột trên broker công cộng
  randomSeed(micros());
  client_id = "esp32-nhom19-parking-" + String(random(0xffff), HEX);

  // 1. Khởi tạo Wi-Fi (Wokwi-GUEST ảo)
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  Serial.printf("[WiFi] Dang ket noi vao mang %s (Channel %d)...\n", WIFI_SSID, WIFI_CHANNEL);

  // 2. Cấu hình MQTT
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
}

void networkMqtt_update() {
  unsigned long current_time = millis();

  // Kiểm tra trạng thái Wi-Fi định kỳ
  if (WiFi.status() == WL_CONNECTED) {
    static bool wifi_connected_announced = false;
    if (!wifi_connected_announced) {
      Serial.printf("[WiFi] Da ket noi thanh cong! IP: %s\n", WiFi.localIP().toString().c_str());
      wifi_connected_announced = true;
    }

    // Duy trì kết nối MQTT
    if (!mqttClient.connected()) {
      reconnectMqtt();
    } else {
      mqttClient.loop();

      // Gửi Telemetry định kỳ mỗi 2 giây
      if (current_time - last_publish_time >= MQTT_PUBLISH_INTERVAL) {
        last_publish_time = current_time;
        networkMqtt_publishStatus();
      }
    }
  } else {
    // Wi-Fi chưa kết nối
    if (current_time - last_wifi_check_time >= 5000) {
      last_wifi_check_time = current_time;
      Serial.println("[WiFi] Dang cho ket noi mang Wokwi-GUEST...");
    }
  }
}

void networkMqtt_publishStatus() {
  if (!mqttClient.connected()) {
    return;
  }

  // Đóng gói bản tin JSON chuẩn theo Hướng dẫn Tuần 4
  JsonDocument doc;
  doc["slot1"] = parkingManager_isSlotOccupied(1) ? 1 : 0;
  doc["slot2"] = parkingManager_isSlotOccupied(2) ? 1 : 0;
  doc["slot3"] = parkingManager_isSlotOccupied(3) ? 1 : 0;
  doc["free"]  = parkingManager_getAvailableSlots();
  doc["gate"]  = gateController_isBarrierOpen() ? "OPEN" : "CLOSED";
  doc["dist"]  = gateController_getDistance();

  char buffer[160];
  size_t len = serializeJson(doc, buffer, sizeof(buffer));

  // 1. Publish Telemetry trạng thái lên topic status
  mqttClient.publish(T_STATUS, (const uint8_t*)buffer, len, false);

  // 2. Publish trạng thái cổng Barie lên gate/status (Retain = true)
  mqttClient.publish(T_GATE_ST, gateController_isBarrierOpen() ? "OPEN" : "CLOSED", true);

  Serial.printf("[MQTT Uplink] %s -> %s\n", T_STATUS, buffer);
}

bool networkMqtt_isConnected() {
  return mqttClient.connected();
}
