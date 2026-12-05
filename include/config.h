#pragma once
#include <Arduino.h>

// ===================== Ô ĐỖ (mở rộng: chỉ cần thêm phần tử vào các mảng) =====================
// Cảm biến ô: Siêu âm HC-SR04 (< SLOT_THRESHOLD_DIST = CÓ XE, > ngưỡng + trễ = TRỐNG)
constexpr uint8_t SLOT_TRIG_PINS[] = {13, 14, 27};
constexpr uint8_t SLOT_ECHO_PINS[] = {34, 35, 19};
constexpr uint8_t SLOT_LED_PINS[]  = {26, 32, 33};
constexpr uint8_t TOTAL_SLOTS = sizeof(SLOT_TRIG_PINS) / sizeof(SLOT_TRIG_PINS[0]);
static_assert(sizeof(SLOT_ECHO_PINS) == sizeof(SLOT_TRIG_PINS), "So chan ECHO phai bang so chan TRIG");
static_assert(sizeof(SLOT_LED_PINS)  == sizeof(SLOT_TRIG_PINS), "So LED phai bang so cam bien o");

// ===================== CỔNG =====================
#define PIN_TRIG        5
#define PIN_ECHO        18
#define PIN_SERVO       15
#define PIN_BUZZER      25

// ===================== LCD =====================
#define LCD_I2C_ADDR    0x27
#define LCD_COLS        16
#define LCD_ROWS        2

// ===================== THỜI GIAN =====================
#define SLOT_DEBOUNCE_MS        100     // cảm biến ô ổn định 100ms là ghi nhận ngay
#define SLOT_PING_INTERVAL      60      // ms, luân phiên đo từng cảm biến ô tránh nhiễu chéo
#define SLOT_THRESHOLD_DIST     100     // cm (< 100cm = CÓ XE)
#define SLOT_DIST_HYSTERESIS    10      // cm (> 110cm = TRỐNG, tránh nhấp nháy quanh ngưỡng)
#define BARRIER_OPEN_DURATION   1800    // giữ mở Barie 1.8 giây sau khi xe qua cổng
#define PING_INTERVAL           100
#define THRESHOLD_DIST          100     // cm
#define DIST_HYSTERESIS         10      // cm, tránh nhấp nháy quanh ngưỡng
#define PENDING_ENTRY_TIMEOUT   60000   // xe qua cổng mà 60s không đỗ thì hủy lượt chờ
#define HEARTBEAT_INTERVAL      5000
#define MQTT_RETRY_MS           5000

// ===================== WIFI / MQTT =====================
#define WIFI_SSID       "Wokwi-GUEST"
#define WIFI_PASS       ""
#define WIFI_CHANNEL    6

#define LOT_ID          "lot1"
#define MQTT_BASE       "huit/nhom19/parking/" LOT_ID
#define T_SLOT_FMT      MQTT_BASE "/slot/%u/state"
#define T_SUMMARY       MQTT_BASE "/summary"
#define T_GATE_STATE    MQTT_BASE "/gate/state"
#define T_GATE_CMD      MQTT_BASE "/gate/cmd"
#define T_GATE_ACK      MQTT_BASE "/gate/cmd/ack"
#define T_EVENT         MQTT_BASE "/event"
#define T_HEARTBEAT     MQTT_BASE "/heartbeat"
#define T_ONLINE        MQTT_BASE "/online"
