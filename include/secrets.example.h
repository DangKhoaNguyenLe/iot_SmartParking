#pragma once
// Sao chép file này thành secrets.h và điền thông tin thật. KHÔNG commit secrets.h.
// 1. Khi mô phỏng Wokwi với broker công cộng: đặt MQTT_USE_TLS = 0, MQTT_HOST = "broker.hivemq.com", MQTT_PORT = 1883
// 2. Khi triển khai thực tế với broker riêng: đặt MQTT_USE_TLS = 1, MQTT_PORT = 8883 và điền chứng chỉ CA
#define MQTT_USE_TLS    1
#define MQTT_HOST       "xxxxxxxx.s1.eu.hivemq.cloud"
#define MQTT_PORT       8883
#define MQTT_USER       "esp32-lot1"
#define MQTT_PASS       "doi-mat-khau-manh"

// Mã xác thực lệnh điều khiển cổng (Shared Secret chống gửi lệnh trái phép trên broker)
#define CMD_AUTH_TOKEN  "nhom19-lot1-secret-2026"

// CA gốc của broker. HiveMQ Cloud dùng chứng chỉ Let's Encrypt -> ISRG Root X1
// (tải tại https://letsencrypt.org/certs/isrgrootx1.pem và dán vào dưới đây)
static const char MQTT_ROOT_CA[] = R"EOF(
-----BEGIN CERTIFICATE-----
...dán nội dung isrgrootx1.pem...
-----END CERTIFICATE-----
)EOF";
