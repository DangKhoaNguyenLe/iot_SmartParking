#include "parking_manager.h"
#include "config.h"
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// Trạng thái các ô đỗ (Mặc định ban đầu đều trống)
static bool slot1_occupied = false;
static bool slot2_occupied = false;
static bool slot3_occupied = false;
static int available_slots = TOTAL_SLOTS;

// Lưu trạng thái trước của công tắc để bắt sự kiện gạt giải phóng ô
static bool last_sw1 = HIGH;
static bool last_sw2 = HIGH;
static bool last_sw3 = HIGH;

// Còi báo nháy bíp phi chặn (Non-blocking Beep)
static int buzzer_beep_count = 0;
static unsigned long buzzer_beep_timer = 0;

// Màn hình LCD 16x2
static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

// Hàm nội bộ: Làm mới màn hình LCD
static void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (available_slots > 0) {
    lcd.print("Con cho: ");
    lcd.print(available_slots);
  } else {
    lcd.print("Bai day!");
  }

  // Dòng 2 hiển thị trực quan (X là có xe, O là trống)
  lcd.setCursor(0, 1);
  lcd.print(slot1_occupied ? "[X]" : "[O]");
  lcd.print(" ");
  lcd.print(slot2_occupied ? "[X]" : "[O]");
  lcd.print(" ");
  lcd.print(slot3_occupied ? "[X]" : "[O]");
}

// Hàm nội bộ: Tính toán lại số chỗ và cập nhật LED, Còi, LCD
static void updateDisplayAndOutputs() {
  int occupied = 0;
  if (slot1_occupied) occupied++;
  if (slot2_occupied) occupied++;
  if (slot3_occupied) occupied++;

  available_slots = TOTAL_SLOTS - occupied;
  updateLCD();

  // Cập nhật 3 đèn LED đỏ chỉ thị ô đỗ: Có xe -> Sáng, Trống -> Tắt
  digitalWrite(PIN_LED1, slot1_occupied ? HIGH : LOW);
  digitalWrite(PIN_LED2, slot2_occupied ? HIGH : LOW);
  digitalWrite(PIN_LED3, slot3_occupied ? HIGH : LOW);

  // Còi hú báo động liên tục khi bãi đầy
  if (available_slots == 0) {
    digitalWrite(PIN_BUZZER, HIGH);
    Serial.println("Canh bao: Bai do xe da day!");
  } else {
    if (buzzer_beep_count == 0) {
      digitalWrite(PIN_BUZZER, LOW);
    }
  }
}

void parkingManager_init() {
  // Cấu hình chân công tắc và còi
  pinMode(PIN_SLOT1, INPUT_PULLUP);
  pinMode(PIN_SLOT2, INPUT_PULLUP);
  pinMode(PIN_SLOT3, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Cấu hình 3 chân LED
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);
  pinMode(PIN_LED3, OUTPUT);
  digitalWrite(PIN_LED1, LOW);
  digitalWrite(PIN_LED2, LOW);
  digitalWrite(PIN_LED3, LOW);

  // Lưu trạng thái công tắc ban đầu
  last_sw1 = digitalRead(PIN_SLOT1);
  last_sw2 = digitalRead(PIN_SLOT2);
  last_sw3 = digitalRead(PIN_SLOT3);

  // Khởi tạo LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Parking");
  delay(1500); // Màn hình chào mừng khi bật nguồn

  updateDisplayAndOutputs();
}

void parkingManager_update() {
  unsigned long current_time = millis();

  // 1. Quản lý còi nháy bíp phi chặn khi từ chối xe
  if (buzzer_beep_count > 0 && available_slots > 0) {
    if (current_time - buzzer_beep_timer >= 100) {
      buzzer_beep_timer = current_time;
      buzzer_beep_count--;
      digitalWrite(PIN_BUZZER, (buzzer_beep_count % 2 == 1) ? HIGH : LOW);
    }
  }

  // 2. Đọc sự kiện gạt công tắc để mô phỏng xe rời bãi
  bool sw1 = digitalRead(PIN_SLOT1);
  bool sw2 = digitalRead(PIN_SLOT2);
  bool sw3 = digitalRead(PIN_SLOT3);

  if (sw1 != last_sw1) {
    last_sw1 = sw1;
    slot1_occupied = !slot1_occupied;
    Serial.println(slot1_occupied ? "[Thu cong] O 1 co xe" : "[Thu cong] Xe o O 1 da roi bai!");
    updateDisplayAndOutputs();
  }

  if (sw2 != last_sw2) {
    last_sw2 = sw2;
    slot2_occupied = !slot2_occupied;
    Serial.println(slot2_occupied ? "[Thu cong] O 2 co xe" : "[Thu cong] Xe o O 2 da roi bai!");
    updateDisplayAndOutputs();
  }

  if (sw3 != last_sw3) {
    last_sw3 = sw3;
    slot3_occupied = !slot3_occupied;
    Serial.println(slot3_occupied ? "[Thu cong] O 3 co xe" : "[Thu cong] Xe o O 3 da roi bai!");
    updateDisplayAndOutputs();
  }
}

bool parkingManager_isFull() {
  return (available_slots <= 0);
}

int parkingManager_getAvailableSlots() {
  return available_slots;
}

bool parkingManager_parkCar() {
  if (available_slots <= 0) {
    return false;
  }

  if (!slot1_occupied) {
    slot1_occupied = true;
    Serial.println("-> Xe da do vao O 1 (LED 1 bat)");
  } else if (!slot2_occupied) {
    slot2_occupied = true;
    Serial.println("-> Xe da do vao O 2 (LED 2 bat)");
  } else if (!slot3_occupied) {
    slot3_occupied = true;
    Serial.println("-> Xe da do vao O 3 (LED 3 bat)");
  }

  updateDisplayAndOutputs();
  return true;
}

bool parkingManager_releaseOneCar() {
  // Giải phóng 1 ô đỗ có xe (ưu tiên từ ô cuối về ô đầu)
  if (slot3_occupied) {
    slot3_occupied = false;
    Serial.println("-> Xe o O 3 da roi bai (LED 3 tat)");
  } else if (slot2_occupied) {
    slot2_occupied = false;
    Serial.println("-> Xe o O 2 da roi bai (LED 2 tat)");
  } else if (slot1_occupied) {
    slot1_occupied = false;
    Serial.println("-> Xe o O 1 da roi bai (LED 1 tat)");
  } else {
    Serial.println("-> Khong co xe nao trong bai de roi bai!");
    return false;
  }

  updateDisplayAndOutputs();
  return true;
}

bool parkingManager_hasParkedCars() {
  return (slot1_occupied || slot2_occupied || slot3_occupied);
}

void parkingManager_beepAlert(int count) {
  buzzer_beep_count = count;
  buzzer_beep_timer = millis();
}

bool parkingManager_isSlotOccupied(int slotIndex) {
  switch (slotIndex) {
    case 1: return slot1_occupied;
    case 2: return slot2_occupied;
    case 3: return slot3_occupied;
    default: return false;
  }
}
