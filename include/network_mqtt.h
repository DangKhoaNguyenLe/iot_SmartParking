#ifndef NETWORK_MQTT_H
#define NETWORK_MQTT_H

#include <Arduino.h>

// Khởi tạo Wi-Fi và cấu hình MQTT Client
void networkMqtt_init();

// Cập nhật vòng lặp: duy trì kết nối Wi-Fi/MQTT và gửi telemetry định kỳ (2 giây)
void networkMqtt_update();

// Gửi ngay lập tức trạng thái bãi đỗ khi có sự kiện xe vào/ra
void networkMqtt_publishStatus();

// Kiểm tra trạng thái kết nối MQTT
bool networkMqtt_isConnected();

#endif // NETWORK_MQTT_H
