#include <Arduino.h>
#include <HayatiProUltraDisplay.h>

constexpr uint8_t kCharliePins[] = {3, 4, 5, 6, 7, 8, 9};
constexpr uint8_t kCharliePinCount = sizeof(kCharliePins) / sizeof(kCharliePins[0]);
constexpr uint32_t kCountStepMs = 1000;

HayatiProUltraDisplay display(kCharliePins, kCharliePinCount);
uint16_t demoCount = 0;
uint32_t lastCountStepMs = 0;

void setup() {
  display.begin();
  display.setLabel(HayatiProUltraDisplay::Label::Lightning, true); // Turns on the lightning symbol
  display.setLabel(HayatiProUltraDisplay::Label::Lock, true);     // Turns off the lock symbol
  display.setLabel(HayatiProUltraDisplay::Label::L, true);     // Turns off the lock symbol
  display.setLabel(HayatiProUltraDisplay::Label::R, true);     // Turns off the lock symbol
  display.setScanTimingUs(250, 20);
  display.setNumber(demoCount);
}

void loop() {
  display.show();

  const uint32_t nowMs = millis();
  if (nowMs - lastCountStepMs >= kCountStepMs) {
    lastCountStepMs = nowMs;
    demoCount = (demoCount >= 199) ? 0 : static_cast<uint16_t>(demoCount + 1);
    display.setNumber(demoCount);
  }
}
