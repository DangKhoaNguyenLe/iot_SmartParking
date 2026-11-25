#ifndef CONFIG_H
#define CONFIG_H

// ====================================================================
// CẤU HÌNH CHÂN PHẦN CỨNG (GPIO PIN DEFINITIONS)
// ====================================================================

// 1. Cảm biến siêu âm lối vào (HC-SR04)
#define PIN_TRIG        5       // Chân Trigger phát sóng siêu âm
#define PIN_ECHO        18      // Chân Echo nhận sóng siêu âm

// 2. Cảm biến / Công tắc quản lý ô đỗ
#define PIN_SLOT1       12      // Công tắc / Cảm biến ô 1
#define PIN_SLOT2       14      // Công tắc / Cảm biến ô 2
#define PIN_SLOT3       27      // Công tắc / Cảm biến ô 3

// 3. Đèn LED chỉ thị từng ô đỗ
#define PIN_LED1        26      // Đèn LED đỏ báo ô 1 có xe
#define PIN_LED2        32      // Đèn LED đỏ báo ô 2 có xe
#define PIN_LED3        33      // Đèn LED đỏ báo ô 3 có xe

// 4. Cơ cấu chấp hành & Cảnh báo
#define PIN_SERVO       15      // Động cơ Servo điều khiển thanh chắn Barie
#define PIN_BUZZER      25      // Còi báo động khi bãi đầy xe
#define PIN_BTN_CAR     23      // Nút nhấn 1-click kích hoạt xe đến cổng (Vào bãi)
#define PIN_BTN_EXIT    19      // Nút nhấn 1-click kích hoạt xe ra cổng (Rời bãi)

// 5. Màn hình hiển thị LCD 16x2 (Giao tiếp I2C)
#define LCD_I2C_ADDR    0x27    // Địa chỉ I2C của module PCF8574
#define LCD_COLS        16
#define LCD_ROWS        2
#define PIN_SDA         21      // Chân I2C SDA của ESP32
#define PIN_SCL         22      // Chân I2C SCL của ESP32

// ====================================================================
// CẤU HÌNH THỜI GIAN VÀ THÔNG SỐ VẬN HÀNH (SYSTEM TIMING & CONSTANTS)
// ====================================================================
#define TOTAL_SLOTS             3       // Tổng số lượng ô đỗ trong mô hình
#define BARRIER_OPEN_DURATION   3000    // Thời gian giữ Barie mở (3 giây)
#define PING_INTERVAL           100     // Chu kỳ đo cảm biến siêu âm (100ms)
#define THRESHOLD_DIST          100     // Ngưỡng khoảng cách phát hiện xe (cm)
#define AUTO_CAR_INTERVAL       8000    // Chu kỳ tự động sinh xe đến (8 giây)

// ====================================================================
// CẤU HÌNH WI-FI & MQTT BROKER (TẦNG 2 - NETWORK)
// ====================================================================
#define WIFI_SSID               "Wokwi-GUEST"
#define WIFI_PASS               ""
#define WIFI_CHANNEL            6

#define MQTT_HOST               "broker.hivemq.com"
#define MQTT_PORT               1883
#define MQTT_ROOT               "huit/nhom19/parking"

// MQTT Topics chuẩn theo tài liệu hướng dẫn
#define T_STATUS                MQTT_ROOT "/status"
#define T_GATE_ST               MQTT_ROOT "/gate/status"
#define T_GATE_CMD              MQTT_ROOT "/gate/command"
#define T_EVENT                 MQTT_ROOT "/event"
#define T_ONLINE                MQTT_ROOT "/online"

#define MQTT_PUBLISH_INTERVAL   2000    // Chu kỳ gửi telemetry (2 giây)

#endif // CONFIG_H
