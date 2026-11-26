#include "network_mqtt.h"
#include "config.h"
#include "secrets.h"
#include <WiFi.h>
#include <MQTT.h>
#include <ArduinoJson.h>
#include <time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#if MQTT_USE_TLS
  #include <WiFiClientSecure.h>
  static WiFiClientSecure netClient;
#else
  static WiFiClient netClient;
#endif

static MQTTClient mqtt(512);
static char clientId[32];
static char bootId[12];
static uint32_t eventSeq = 0;

static ConnectedHandler onConnected = nullptr;
static CommandHandler   onCommand   = nullptr;
static uint32_t lastReconnectTry = 0, lastHeartbeat = 0;
static bool wifiAnnounced = false;

// Mutex bảo vệ thao tác hàng đợi và MQTT client giữa Core 1 (loop) và Core 0 (netTask)
static SemaphoreHandle_t netMutex = nullptr;

// ---- Hàng đợi lệnh Downlink (/gate/cmd) để thực thi trên Core 1 ----
struct PendingCommand {
  bool has;
  char cmd[16];
  char reqId[32];
  char token[40];
};
static PendingCommand pendingCmd = {};
static char lastReqId[32] = "";

// ---- Bộ đệm vòng (Ring Buffer) lưu sự kiện (/event) khi mất kết nối mạng ----
constexpr uint8_t EVENT_QUEUE_CAPACITY = 16;
struct QueuedEvent {
  char     id[24];
  uint32_t seq;
  char     type[20];
  char     source[16];
  uint32_t ts;
};
static QueuedEvent eventQueue[EVENT_QUEUE_CAPACITY];
static uint8_t eqHead = 0, eqTail = 0, eqCount = 0;

// ---- Hàng đợi gói tin State/ACK chờ gửi trên Core 0 ----
constexpr uint8_t OUTBOX_CAPACITY = 16;
struct OutboxMessage {
  char topic[96];
  char payload[256];
  bool retained;
  int  qos;
};
static OutboxMessage outbox[OUTBOX_CAPACITY];
static uint8_t obHead = 0, obTail = 0, obCount = 0;
static volatile bool needFullSync = false;

static uint32_t nowTs() {
  time_t t = time(nullptr);
  return t > 1700000000 ? (uint32_t)t : (uint32_t)(millis() / 1000);
}

static void enqueueOutbox(const char* topic, JsonDocument& doc, bool retained, int qos) {
  char buf[256];
  if (measureJson(doc) >= sizeof(buf)) {
    Serial.printf("[MQTT] Payload qua lon, bo qua: %s\n", topic);
    return;
  }
  serializeJson(doc, buf, sizeof(buf));

  if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
  // Nếu trùng topic state retained trong hàng đợi thì ghi đè bản mới nhất
  if (retained) {
    for (uint8_t i = 0; i < obCount; i++) {
      uint8_t idx = (obHead + i) % OUTBOX_CAPACITY;
      if (strcmp(outbox[idx].topic, topic) == 0) {
        strlcpy(outbox[idx].payload, buf, sizeof(outbox[idx].payload));
        outbox[idx].qos = qos;
        if (netMutex) xSemaphoreGive(netMutex);
        return;
      }
    }
  }
  if (obCount == OUTBOX_CAPACITY) {
    // Nhường chỗ cho bản tin mới nhất
    obHead = (obHead + 1) % OUTBOX_CAPACITY;
    obCount--;
  }
  OutboxMessage& m = outbox[obTail];
  strlcpy(m.topic, topic, sizeof(m.topic));
  strlcpy(m.payload, buf, sizeof(m.payload));
  m.retained = retained;
  m.qos = qos;
  obTail = (obTail + 1) % OUTBOX_CAPACITY;
  obCount++;
  if (netMutex) xSemaphoreGive(netMutex);
}

static void enqueueEvent(const char* type, const char* source) {
  if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
  eventSeq++;
  if (eqCount == EVENT_QUEUE_CAPACITY) {
    // Bộ đệm đầy: bỏ sự kiện cũ nhất để giữ sự kiện mới
    eqHead = (eqHead + 1) % EVENT_QUEUE_CAPACITY;
    eqCount--;
  }
  QueuedEvent& ev = eventQueue[eqTail];
  uint32_t ts = nowTs();
  snprintf(ev.id, sizeof(ev.id), "%s-%lu-%lu", bootId, (unsigned long)ts, (unsigned long)eventSeq);
  ev.seq = eventSeq;
  strlcpy(ev.type, type, sizeof(ev.type));
  strlcpy(ev.source, source, sizeof(ev.source));
  ev.ts = ts;
  eqTail = (eqTail + 1) % EVENT_QUEUE_CAPACITY;
  eqCount++;
  if (netMutex) xSemaphoreGive(netMutex);
}

// Callback MQTT (chạy ở ngữ cảnh mqtt.loop): chỉ xếp lệnh vào hàng đợi
static void onMessage(String& topic, String& payload) {
  if (topic != T_GATE_CMD) return;
  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("[MQTT] Lenh khong phai JSON");
    return;
  }
  if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
  strlcpy(pendingCmd.cmd,   doc["cmd"]   | "", sizeof(pendingCmd.cmd));
  strlcpy(pendingCmd.reqId, doc["reqId"] | "", sizeof(pendingCmd.reqId));
  strlcpy(pendingCmd.token, doc["token"] | "", sizeof(pendingCmd.token));
  pendingCmd.has = true;
  if (netMutex) xSemaphoreGive(netMutex);
}

// Xử lý lệnh trên Core 1 (trong net_update) để an toàn luồng với gate_controller
static void processCommandOnMainLoop() {
  PendingCommand localCmd = {};
  if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
  if (pendingCmd.has) {
    localCmd = pendingCmd;
    pendingCmd.has = false;
  }
  if (netMutex) xSemaphoreGive(netMutex);

  if (!localCmd.has) return;

  // Khử trùng lặp QoS 1 theo reqId
  if (localCmd.reqId[0] && strcmp(localCmd.reqId, lastReqId) == 0) return;
  strlcpy(lastReqId, localCmd.reqId, sizeof(lastReqId));

  const char* result = "INVALID";
  // Kiểm tra khóa xác thực CMD_AUTH_TOKEN (nếu được cấu hình)
  if (strlen(CMD_AUTH_TOKEN) > 0 && strcmp(localCmd.token, CMD_AUTH_TOKEN) != 0) {
    result = "UNAUTHORIZED";
    Serial.printf("[MQTT Security] Tu choi lenh %s (%s): Sai token xac thuc!\n",
                  localCmd.cmd, localCmd.reqId);
  } else {
    result = onCommand ? onCommand(localCmd.cmd) : "INVALID";
    Serial.printf("[MQTT] Lenh %s (%s) -> %s\n", localCmd.cmd, localCmd.reqId, result);
  }

  JsonDocument doc;
  doc["reqId"]  = localCmd.reqId;
  doc["cmd"]    = localCmd.cmd;
  doc["result"] = result;
  doc["ts"]     = nowTs();
  enqueueOutbox(T_GATE_ACK, doc, false, 1);
}

// Xả hàng đợi Outbox và Event Ring Buffer khi đang có kết nối MQTT
static void flushQueues() {
  while (mqtt.connected()) {
    OutboxMessage msg;
    bool hasOutbox = false;

    if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
    if (obCount > 0) {
      msg = outbox[obHead];
      obHead = (obHead + 1) % OUTBOX_CAPACITY;
      obCount--;
      hasOutbox = true;
    }
    if (netMutex) xSemaphoreGive(netMutex);

    if (!hasOutbox) break;

    // Gửi trực tiếp qua kết nối TCP đang mở (qos 0) để không bị chặn 300ms chờ PUBACK mỗi gói khi bật nhiều ô cùng lúc
    if (mqtt.publish(msg.topic, msg.payload, strlen(msg.payload), msg.retained, 0)) {
      Serial.printf("[MQTT Uplink] %s -> %s\n", msg.topic, msg.payload);
    } else {
      // Nếu gửi thất bại do vừa rớt mạng, dừng xả
      break;
    }
  }

  while (mqtt.connected()) {
    QueuedEvent ev;
    bool hasEv = false;

    if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
    if (eqCount > 0) {
      ev = eventQueue[eqHead];
      hasEv = true;
    }
    if (netMutex) xSemaphoreGive(netMutex);

    if (!hasEv) break;

    JsonDocument d;
    d["id"]     = ev.id;
    d["seq"]    = ev.seq;
    d["type"]   = ev.type;
    d["source"] = ev.source;
    d["ts"]     = ev.ts;
    char buf[192];
    size_t n = serializeJson(d, buf, sizeof(buf));

    if (mqtt.publish(T_EVENT, buf, n, false, 0)) {
      Serial.printf("[MQTT Event] %s -> %s\n", T_EVENT, buf);
      if (netMutex) xSemaphoreTake(netMutex, portMAX_DELAY);
      if (eqCount > 0) {
        eqHead = (eqHead + 1) % EVENT_QUEUE_CAPACITY;
        eqCount--;
      }
      if (netMutex) xSemaphoreGive(netMutex);
    } else {
      // Mất kết nối giữa chừng: giữ nguyên sự kiện trong Ring Buffer để gửi lại lần sau
      break;
    }
  }
}

static void connectMqtt() {
  uint32_t now = millis();
  if (now - lastReconnectTry < MQTT_RETRY_MS) return;
  lastReconnectTry = now;

  Serial.printf("[MQTT] Ket noi %s:%d ...\n", MQTT_HOST, MQTT_PORT);
  bool ok = strlen(MQTT_USER) ? mqtt.connect(clientId, MQTT_USER, MQTT_PASS)
                              : mqtt.connect(clientId);
  if (!ok) {
    Serial.printf("[MQTT] That bai, lastError=%d returnCode=%d\n",
                  (int)mqtt.lastError(), (int)mqtt.returnCode());
    return;
  }
  Serial.println("[MQTT] Da ket noi");
  // Sinh lại bootId khi kết nối mạng thành công (lúc này thời gian trễ mạng & NTP là ngẫu nhiên thật)
  uint16_t macTail = (uint16_t)(ESP.getEfuseMac() & 0xFFFF);
  uint16_t rnd = (uint16_t)((esp_random() ^ micros() ^ (uint32_t)time(nullptr)) & 0xFFFF);
  snprintf(bootId, sizeof(bootId), "%04x%04x", (unsigned)macTail, (unsigned)rnd);
  mqtt.publish(T_ONLINE, "online", true, 1);
  mqtt.subscribe(T_GATE_CMD, 1);
  needFullSync = true;   // Báo cho Core 1 đồng bộ lại state
}

// Tác vụ mạng chạy riêng trên Core 0 để mqtt.connect() / TLS không bao giờ chặn cảm biến & Barie ở Core 1
static void netWorkerTask(void* param) {
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      wifiAnnounced = false;
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    if (!wifiAnnounced) {
      wifiAnnounced = true;
      Serial.printf("[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());
    }
    if (!mqtt.connected()) {
      connectMqtt();
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    mqtt.loop();
    flushQueues();

    uint32_t now = millis();
    if (now - lastHeartbeat >= HEARTBEAT_INTERVAL) {
      lastHeartbeat = now;
      JsonDocument d;
      d["uptime"] = now / 1000;
      d["rssi"]   = WiFi.RSSI();
      d["heap"]   = ESP.getFreeHeap();
      d["ts"]     = nowTs();
      enqueueOutbox(T_HEARTBEAT, d, false, 0);
    }

    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

void net_init(ConnectedHandler connected, CommandHandler command) {
  onConnected = connected;
  onCommand   = command;
  netMutex    = xSemaphoreCreateMutex();

  uint16_t macTail = (uint16_t)(ESP.getEfuseMac() & 0xFFFF);
  snprintf(clientId, sizeof(clientId), "esp32-%s-%04x", LOT_ID, (unsigned)macTail);
  randomSeed(micros());
  snprintf(bootId, sizeof(bootId), "%04x%04x", (unsigned)macTail, (unsigned)random(0xFFFF));

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");   // GMT+7

#if MQTT_USE_TLS
  netClient.setCACert(MQTT_ROOT_CA);
#endif
  mqtt.begin(MQTT_HOST, MQTT_PORT, netClient);
  mqtt.setOptions(15 /*keepalive s*/, true /*cleanSession*/, 2000 /*timeout ms*/);
  mqtt.setWill(T_ONLINE, "offline", true, 1);
  mqtt.onMessage(onMessage);

  // Ghim tác vụ mạng sang Core 0 (PRO_CPU), để Core 1 (APP_CPU) chuyên xử lý cảm biến & Barie
  xTaskCreatePinnedToCore(netWorkerTask, "mqtt_net_task", 8192, nullptr, 1, nullptr, 0);
}

void net_update() {
  if (needFullSync) {
    needFullSync = false;
    if (onConnected) onConnected();
  }
  processCommandOnMainLoop();
}

bool net_isConnected() { return mqtt.connected(); }

void net_publishSlot(uint8_t id, bool occupied) {
  char topic[96];
  snprintf(topic, sizeof(topic), T_SLOT_FMT, id);
  JsonDocument d;
  d["id"]       = id;
  d["occupied"] = occupied;
  d["ts"]       = nowTs();
  enqueueOutbox(topic, d, true, 1);
}

void net_publishSummary(uint8_t total, uint8_t occupied, uint8_t pending, uint8_t available) {
  JsonDocument d;
  d["total"]     = total;
  d["occupied"]  = occupied;
  d["pending"]   = pending;
  d["available"] = available;
  d["ts"]        = nowTs();
  enqueueOutbox(T_SUMMARY, d, true, 1);
}

void net_publishGateState(bool open) {
  JsonDocument d;
  d["state"] = open ? "OPEN" : "CLOSED";
  d["ts"]    = nowTs();
  enqueueOutbox(T_GATE_STATE, d, true, 1);
}

void net_publishEvent(const char* type, const char* source) {
  enqueueEvent(type, source);
}
