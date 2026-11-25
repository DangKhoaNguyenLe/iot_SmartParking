#include "gate_controller.h"
#include "config.h"
#include "parking_manager.h"
#include "network_mqtt.h"
#include <ESP32Servo.h>

// Máy trạng thái Barie (Non-blocking FSM)
enum BarrierState { BARRIER_CLOSED, BARRIER_OPEN };
static BarrierState barrier_state = BARRIER_CLOSED;
static unsigned long barrier_timer = 0;

// Nút nhấn 1-click & chống dội phi chặn
static bool last_btn_car = HIGH;
static unsigned long last_btn_debounce_time = 0;
static bool last_btn_exit = HIGH;
static unsigned long last_btn_exit_debounce_time = 0;

// Tự động sinh xe đến theo thời gian
static unsigned long last_auto_car_time = 0;
static bool enable_auto_traffic = true;

// Cảm biến siêu âm HC-SR04
static bool last_car_state = false;
static unsigned long last_ping_time = 0;
static int last_distance = 999;

// Đối tượng điều khiển động cơ Servo
static Servo barrier;

static void openBarrier() {
  barrier.write(90); // Mở góc 90 độ
}

static void closeBarrier() {
  barrier.write(0); // Đóng về 0 độ
}

void gateController_init() {
  // Cấu hình chân cảm biến siêu âm và nút bấm
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BTN_CAR, INPUT_PULLUP);
  pinMode(PIN_BTN_EXIT, INPUT_PULLUP);

  last_btn_car = digitalRead(PIN_BTN_CAR);
  last_btn_exit = digitalRead(PIN_BTN_EXIT);

  // Khởi tạo Servo
  barrier.attach(PIN_SERVO);
  closeBarrier();

  last_auto_car_time = millis();
}

void gateController_update() {
  unsigned long current_time = millis();

  // 1. Máy trạng thái Barie: Tự động đóng sau khi mở đủ thời gian (3s)
  if (barrier_state == BARRIER_OPEN) {
    if (current_time - barrier_timer >= BARRIER_OPEN_DURATION) {
      closeBarrier();
      barrier_state = BARRIER_CLOSED;
      Serial.println("-> [Barie] Xe da qua cong. Barie tu dong dong lai.");
      networkMqtt_publishStatus();
    }
  }

  // 2. Nút bấm 1-click Xe Đến (Màu xanh): Kích hoạt xe vào cổng
  bool current_btn = digitalRead(PIN_BTN_CAR);
  if (current_btn != last_btn_car) {
    if (current_time - last_btn_debounce_time > 50) {
      last_btn_debounce_time = current_time;
      if (current_btn == LOW) {
        gateController_triggerArrival("Nut Xe Den");
      }
      last_btn_car = current_btn;
    }
  }

  // 3. Nút bấm 1-click Xe Ra (Màu vàng): Kích hoạt xe rời bãi
  bool current_btn_exit = digitalRead(PIN_BTN_EXIT);
  if (current_btn_exit != last_btn_exit) {
    if (current_time - last_btn_exit_debounce_time > 50) {
      last_btn_exit_debounce_time = current_time;
      if (current_btn_exit == LOW) {
        gateController_triggerExit("Nut Xe Ra");
      }
      last_btn_exit = current_btn_exit;
    }
  }

  // 4. Tự động sinh xe theo thời gian (mỗi 8 giây nếu bãi còn chỗ)
  if (enable_auto_traffic && !parkingManager_isFull() && barrier_state == BARRIER_CLOSED) {
    if (current_time - last_auto_car_time >= AUTO_CAR_INTERVAL) {
      last_auto_car_time = current_time;
      gateController_triggerArrival("Auto Timer (8s)");
    }
  }

  // 5. Đo cảm biến siêu âm HC-SR04 phi chặn mỗi 100ms
  if (current_time - last_ping_time >= PING_INTERVAL) {
    last_ping_time = current_time;

    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    long duration = pulseIn(PIN_ECHO, HIGH, 30000);
    int distance = 999;
    if (duration > 0) {
      distance = duration * 0.034 / 2;
    }
    last_distance = distance;

    bool current_car_state = (distance < THRESHOLD_DIST);

    if (current_car_state && !last_car_state) {
      gateController_triggerArrival("Sieu Am HC-SR04");
    }
    last_car_state = current_car_state;
  }
}

void gateController_triggerArrival(const char *source) {
  // Nếu Barie đang mở cho xe trước thì không nhận lệnh đè
  if (barrier_state == BARRIER_OPEN) {
    return;
  }

  last_auto_car_time = millis(); // Reset timer tự động

  // Kiểm tra sức chứa thông qua module Parking Manager
  if (!parkingManager_isFull()) {
    Serial.print("[");
    Serial.print(source);
    Serial.println("] Co xe den. Con cho -> Mo Barie cho xe vao");

    openBarrier();
    barrier_state = BARRIER_OPEN;
    barrier_timer = millis();

    // Yêu cầu Parking Manager phân bổ 1 ô đỗ cho xe
    parkingManager_parkCar();

    // Publish ngay lập tức lên MQTT
    networkMqtt_publishStatus();
  } else {
    Serial.print("[");
    Serial.print(source);
    Serial.println("] Co xe den nhung bai da DAY -> Tu choi mo Barie");

    // Yêu cầu còi nháy bíp cảnh báo từ chối
    parkingManager_beepAlert(6);
  }
}

void gateController_triggerExit(const char *source) {
  // Nếu Barie đang mở cho xe trước thì không nhận lệnh đè
  if (barrier_state == BARRIER_OPEN) {
    return;
  }

  // Kiểm tra xem trong bãi có xe đang đỗ không
  if (parkingManager_hasParkedCars()) {
    Serial.print("[");
    Serial.print(source);
    Serial.println("] Co xe roi bai -> Mo Barie cho xe ra");

    openBarrier();
    barrier_state = BARRIER_OPEN;
    barrier_timer = millis();

    // Giải phóng 1 ô đỗ
    parkingManager_releaseOneCar();

    // Reset timer auto-traffic
    last_auto_car_time = millis();

    // Publish ngay lập tức lên MQTT để Node-RED cập nhật sự kiện RA
    networkMqtt_publishStatus();
  } else {
    Serial.print("[");
    Serial.print(source);
    Serial.println("] Tu choi mo: Bai xe dang TRONG, khong co xe de ra!");
    parkingManager_beepAlert(2);
  }
}

bool gateController_isBarrierOpen() {
  return (barrier_state == BARRIER_OPEN);
}

void gateController_setAutoTraffic(bool enable) {
  enable_auto_traffic = enable;
}

int gateController_getDistance() {
  return last_distance;
}

void gateController_openGateRemote() {
  openBarrier();
  barrier_state = BARRIER_OPEN;
  barrier_timer = millis();
  Serial.println("[MQTT Downlink] Da mo Barie tu xa!");
}

void gateController_closeGateRemote() {
  closeBarrier();
  barrier_state = BARRIER_CLOSED;
  Serial.println("[MQTT Downlink] Da dong Barie tu xa!");
}
