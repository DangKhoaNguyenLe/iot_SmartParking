#include <Arduino.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// --- Pin Definitions ---
#define PIN_TRIG 5    // Chân Trigger cảm biến siêu âm lối vào
#define PIN_ECHO 18   // Chân Echo cảm biến siêu âm lối vào
#define PIN_SLOT1 12  // Cảm biến ô 1 (mô phỏng bằng công tắc trượt)
#define PIN_SLOT2 14  // Cảm biến ô 2
#define PIN_SLOT3 27  // Cảm biến ô 3
#define PIN_SERVO 15  // Động cơ Servo điều khiển barie
#define PIN_BUZZER 25 // Còi báo động khi bãi đầy

// --- Constants & Variables ---
const int TOTAL_SLOTS = 3;
int available_slots = TOTAL_SLOTS;

// Trạng thái các cảm biến
bool slot1_occupied = false;
bool slot2_occupied = false;
bool slot3_occupied = false;

// Trạng thái cảm biến siêu âm (lối vào)
bool last_car_state = false;
unsigned long last_ping_time = 0;
const int PING_INTERVAL = 100;  // Đo khoảng cách mỗi 100ms
const int THRESHOLD_DIST = 100; // Ngưỡng phát hiện xe (cm)

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo barrier;

// --- Function Prototypes ---
void updateLCD();
void openBarrier();
void closeBarrier();

void setup() {
  Serial.begin(115200);

  // Cấu hình chân I/O
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_SLOT1, INPUT_PULLUP);
  pinMode(PIN_SLOT2, INPUT_PULLUP);
  pinMode(PIN_SLOT3, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Khởi tạo Servo
  barrier.attach(PIN_SERVO);
  closeBarrier(); // Mặc định đóng barie

  // Khởi tạo LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Parking");
  delay(2000);

  updateLCD();
}

void loop() {
  // 1. Đọc trạng thái các cảm biến ô đỗ (LOW = có xe, do dùng INPUT_PULLUP)
  bool current_slot1 = (digitalRead(PIN_SLOT1) == LOW);
  bool current_slot2 = (digitalRead(PIN_SLOT2) == LOW);
  bool current_slot3 = (digitalRead(PIN_SLOT3) == LOW);

  bool state_changed = false;

  if (current_slot1 != slot1_occupied) {
    slot1_occupied = current_slot1;
    state_changed = true;
  }
  if (current_slot2 != slot2_occupied) {
    slot2_occupied = current_slot2;
    state_changed = true;
  }
  if (current_slot3 != slot3_occupied) {
    slot3_occupied = current_slot3;
    state_changed = true;
  }

  // Nếu có sự thay đổi trạng thái ở các ô đỗ, cập nhật lại số chỗ trống
  if (state_changed) {
    int occupied = 0;
    if (slot1_occupied)
      occupied++;
    if (slot2_occupied)
      occupied++;
    if (slot3_occupied)
      occupied++;

    available_slots = TOTAL_SLOTS - occupied;
    updateLCD();

    if (available_slots == 0) {
      // Bãi đầy -> phát cảnh báo
      digitalWrite(PIN_BUZZER, HIGH);
      Serial.println("Canh bao: Bai do xe da day!");
    } else {
      digitalWrite(PIN_BUZZER, LOW);
    }
  }

  // 2. Xử lý cảm biến lối vào bằng HC-SR04 (Đo khoảng cách mỗi 100ms)
  if (millis() - last_ping_time > PING_INTERVAL) {
    last_ping_time = millis();

    // Phát xung Trigger
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    // Đo thời gian xung Echo
    long duration = pulseIn(PIN_ECHO, HIGH, 30000); // Timeout 30ms (~5m)

    int distance = 999; // Giả sử rất xa
    if (duration > 0) {
      distance = duration * 0.034 / 2; // Tính khoảng cách cm
    }

    bool current_car_state =
        (distance < THRESHOLD_DIST); // Phát hiện xe nếu < 100cm

    // Chỉ xử lý khi bắt đầu phát hiện xe mới (cạnh lên)
    if (current_car_state && !last_car_state) {
      if (available_slots > 0) {
        Serial.println("Co xe den. Con cho -> Mo Barie");
        openBarrier();
        delay(3000); // Giữ barie mở trong 3 giây cho xe đi qua
        closeBarrier();
      } else {
        Serial.println("Co xe den. Het cho -> Giu dong Barie");
        // Nháy còi cảnh báo
        for (int i = 0; i < 3; i++) {
          digitalWrite(PIN_BUZZER, HIGH);
          delay(100);
          digitalWrite(PIN_BUZZER, LOW);
          delay(100);
        }
      }
    }
    last_car_state = current_car_state;
  }
}

// --- Helper Functions ---
void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (available_slots > 0) {
    lcd.print("Con cho: ");
    lcd.print(available_slots);
  } else {
    lcd.print("Bai day!");
  }

  // Dòng 2 hiển thị trạng thái chi tiết (X là có xe, O là trống)
  lcd.setCursor(0, 1);
  lcd.print(slot1_occupied ? "[X]" : "[O]");
  lcd.print(" ");
  lcd.print(slot2_occupied ? "[X]" : "[O]");
  lcd.print(" ");
  lcd.print(slot3_occupied ? "[X]" : "[O]");
}

void openBarrier() {
  barrier.write(90); // Mở lên 90 độ
}

void closeBarrier() {
  barrier.write(0); // Đóng lại 0 độ
}