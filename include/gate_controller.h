#ifndef GATE_CONTROLLER_H
#define GATE_CONTROLLER_H

#include <Arduino.h>

// Khởi tạo cảm biến siêu âm, nút nhấn và động cơ Servo
void gateController_init();

// Cập nhật vòng lặp: quản lý timer barie, đọc cảm biến siêu âm, nút nhấn và auto traffic
void gateController_update();

// Kích hoạt chu trình xe đến cổng từ nguồn bất kỳ (Cảm biến, Nút bấm, hoặc Auto)
void gateController_triggerArrival(const char *source);

// Kích hoạt chu trình xe rời bãi qua cổng (Mở Barie + Giải phóng 1 ô đỗ)
void gateController_triggerExit(const char *source);

// Kiểm tra xem Barie hiện đang mở hay đóng
bool gateController_isBarrierOpen();

// Bật/tắt chế độ tự động sinh xe đến theo chu kỳ
void gateController_setAutoTraffic(bool enable);

// Lấy khoảng cách đo được gần nhất từ cảm biến siêu âm (cm)
int gateController_getDistance();

// Mở barie thủ công từ xa (qua MQTT)
void gateController_openGateRemote();

// Đóng barie thủ công từ xa (qua MQTT)
void gateController_closeGateRemote();

#endif // GATE_CONTROLLER_H
