/**
 * @file stm32_board_test.ino
 * @brief STM32F373Rx Hardware Bring-Up Test (Status LEDs + 16x2 HD44780 LCD)
 * @author Kadir Mercan
 *
 * Schematic Pin Mapping:
 * - TEST1 LED : PB14 (Pin 34) -> Active HIGH
 * - TEST2 LED : PC15 (Pin 4)  -> Active HIGH
 * - HD44780 LCD (4-Bit Mode):
 *   - RS : PC13 (Pin 2)
 *   - E  : PC14 (Pin 3)
 *   - D4 : PC3  (Pin 11)
 *   - D5 : PC2  (Pin 10)
 *   - D6 : PC1  (Pin 9)
 *   - D7 : PC0  (Pin 8)
 */

#include <Arduino.h>
#include <LiquidCrystal.h>

static constexpr uint8_t PIN_TEST1_LED = PB14;
static constexpr uint8_t PIN_TEST2_LED = PC15;

// LiquidCrystal(rs, enable, d4, d5, d6, d7)
LiquidCrystal lcd(PC13, PC14, PC3, PC2, PC1, PC0);

void setup() {
    pinMode(PIN_TEST1_LED, OUTPUT);
    pinMode(PIN_TEST2_LED, OUTPUT);

    Serial.begin(115200);
    delay(200);
    Serial.println("\n[STM32F373] Hardware bring-up initialized.");

    delay(100);
    lcd.begin(16, 2);
    lcd.clear();
    delay(10);

    lcd.setCursor(0, 0);
    lcd.print("KADIR MERCAN");
    lcd.setCursor(0, 1);
    lcd.print("STM32F373 READY");
}

void loop() {
    digitalWrite(PIN_TEST1_LED, HIGH);
    digitalWrite(PIN_TEST2_LED, LOW);
    delay(300);

    digitalWrite(PIN_TEST1_LED, LOW);
    digitalWrite(PIN_TEST2_LED, HIGH);
    delay(300);
}
