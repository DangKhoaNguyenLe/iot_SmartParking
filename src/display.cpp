#include "display.h"
#include "config.h"
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
static uint8_t  beepToggles = 0;
static uint32_t beepAt = 0;

void display_init() {
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  lcd.init();
  lcd.backlight();
}

void display_showFree(uint8_t available, uint8_t total) {
  char line[LCD_COLS + 1];
  if (available > 0) snprintf(line, sizeof(line), "Con cho: %u/%u", available, total);
  else               snprintf(line, sizeof(line), "BAI DA DAY!");
  lcd.setCursor(0, 0);
  lcd.printf("%-16s", line);          // đệm khoảng trắng thay cho lcd.clear()
}

void display_showSlot(uint8_t slotId, bool occupied) {
  if (slotId < 1 || slotId > LCD_COLS) return;
  lcd.setCursor(slotId - 1, 1);
  lcd.print(occupied ? 'X' : '-');
}

void display_beep(uint8_t times) {
  beepToggles = times * 2;
  beepAt = millis() - 100;
}

void display_update() {
  if (beepToggles == 0) return;
  uint32_t now = millis();
  if (now - beepAt < 100) return;
  beepAt = now;
  beepToggles--;
  digitalWrite(PIN_BUZZER, (beepToggles % 2) ? HIGH : LOW);
}
