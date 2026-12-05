#include "display.h"
#include "config.h"
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
static uint8_t  beepToggles = 0;
static uint16_t beepFreq = 2000;
static uint32_t beepAt = 0;

void display_init() {
  setToneChannel(7); // Tách kênh LEDC (Timer 3) khỏi kênh 0 của ESP32Servo
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);
  lcd.init();
  lcd.backlight();
  if (TOTAL_SLOTS <= 3) {
    lcd.setCursor(0, 1);
    lcd.print("S1:-  S2:-  S3:-");
  }
}

void display_showFree(uint8_t available, uint8_t total) {
  char line[LCD_COLS + 1];
  if (available > 0) snprintf(line, sizeof(line), "Available: %u/%u", available, total);
  else               snprintf(line, sizeof(line), "PARKING FULL!");
  lcd.setCursor(0, 0);
  lcd.printf("%-16s", line);          // đệm khoảng trắng thay cho lcd.clear()
}

void display_showSlot(uint8_t slotId, bool occupied) {
  if (slotId < 1 || slotId > LCD_COLS) return;
  if (TOTAL_SLOTS <= 3 && slotId <= 3) {
    // Bố cục 16 cột cân đối: "S1:-  S2:X  S3:-" (chỉ ghi đè đúng vị trí ký tự của ô thay đổi)
    uint8_t col = (slotId - 1) * 6 + 3;
    lcd.setCursor(col, 1);
    lcd.print(occupied ? 'X' : '-');
  } else {
    lcd.setCursor(slotId - 1, 1);
    lcd.print(occupied ? 'X' : '-');
  }
}

void display_beep(uint8_t times, uint16_t freqHz) {
  if (times == 0) {
    beepToggles = 0;
    noTone(PIN_BUZZER);
    return;
  }
  beepFreq = freqHz;
  beepToggles = times * 2;
  beepAt = millis() - 120;
}

void display_update() {
  if (beepToggles == 0) return;
  uint32_t now = millis();
  if (now - beepAt < 120) return;
  beepAt = now;
  beepToggles--;
  if (beepToggles % 2) {
    tone(PIN_BUZZER, beepFreq);
  } else {
    noTone(PIN_BUZZER);
  }
}
