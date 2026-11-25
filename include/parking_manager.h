#ifndef PARKING_MANAGER_H
#define PARKING_MANAGER_H

#include <Arduino.h>

// Khởi tạo các chân GPIO, LCD, LED và trạng thái ô đỗ
void parkingManager_init();

// Cập nhật vòng lặp: đọc công tắc giải phóng ô, xử lý còi nháy bíp phi chặn
void parkingManager_update();

// Kiểm tra xem bãi đỗ đã đầy chưa (true nếu hết chỗ)
bool parkingManager_isFull();

// Lấy số lượng chỗ trống hiện tại (0 - 3)
int parkingManager_getAvailableSlots();

// Tự động đỗ một xe vào ô trống đầu tiên (trả về true nếu đỗ thành công, false nếu hết chỗ)
bool parkingManager_parkCar();

// Giải phóng 1 ô đỗ có xe (khi xe rời bãi qua cổng)
bool parkingManager_releaseOneCar();

// Kiểm tra xem trong bãi có xe đang đỗ không (true nếu có ít nhất 1 xe)
bool parkingManager_hasParkedCars();

// Kích hoạt còi nháy bíp phi chặn (ví dụ count = 6 cho 3 nhịp bíp)
void parkingManager_beepAlert(int count);

// Lấy trạng thái cụ thể của từng ô (true = có xe, false = trống)
bool parkingManager_isSlotOccupied(int slotIndex);

#endif // PARKING_MANAGER_H
