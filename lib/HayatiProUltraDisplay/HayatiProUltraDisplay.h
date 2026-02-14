#pragma once
#include <Arduino.h>

constexpr uint8_t kSegmentCount = 7;
constexpr uint8_t kInvalidIndex = 0xFF;

class HayatiProUltraDisplay {
 public:
  enum class Label : uint8_t {
    Lightning = 0,
    Lock = 1,
    L = 2,
    R = 3,
  };

  struct PinPair {
    uint8_t highPin;
    uint8_t lowPin;
  };

  HayatiProUltraDisplay(const uint8_t* pins, uint8_t pinCount);
  void begin();
  int8_t addPair(uint8_t highPin, uint8_t lowPin);
  void setScanTimingUs(uint32_t onTimeUs, uint32_t offTimeUs);
  bool setElement(uint8_t elementIndex, bool on);
  void clearElements();
  bool setLabel(Label label, bool on);
  void configureLabels(uint8_t lightningIndex, uint8_t lockIndex, uint8_t lIndex, uint8_t rIndex);
  void configureDigits(uint8_t hundredsOneTop, uint8_t hundredsOneBottom,
                       const uint8_t middleDigitMap[kSegmentCount],
                       const uint8_t rightDigitMap[kSegmentCount]);
  bool setNumber(uint16_t value);
  void show();

 private:
  bool isManagedPin(uint8_t pin) const;
  void allHiZ();
  void drivePair(uint8_t pairIndex);
  bool findNextEnabledIndex(uint8_t startIndex, uint8_t& outIndex) const;
  void applyDigitToMap(const uint8_t digitMap[kSegmentCount], uint8_t digit);
  uint8_t digitToSegmentMask(uint8_t digit) const;

  const uint8_t* pins_;
  uint8_t pinCount_;
  PinPair pairs_[42];
  bool enabled_[42];
  uint8_t pairCount_;
  uint8_t hundredsOneTop_;
  uint8_t hundredsOneBottom_;
  uint8_t middleDigitMap_[kSegmentCount];
  uint8_t rightDigitMap_[kSegmentCount];
  uint8_t labelMap_[4];
  uint8_t currentIndex_;
  uint8_t activeIndex_;
  bool phaseOn_;
  uint32_t lastStepUs_;
  uint32_t onTimeUs_;
  uint32_t offTimeUs_;
};
