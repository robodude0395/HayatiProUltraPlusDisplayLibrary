#include "HayatiProUltraDisplay.h"

HayatiProUltraDisplay::HayatiProUltraDisplay(const uint8_t* pins, uint8_t pinCount)
    : pins_(pins), pinCount_(pinCount), pairCount_(0), currentIndex_(0), activeIndex_(kInvalidIndex), phaseOn_(false), lastStepUs_(0), onTimeUs_(1000), offTimeUs_(500) {
  for (uint8_t i = 0; i < 42; i++) {
    enabled_[i] = false;
  }
  hundredsOneTop_ = kInvalidIndex;
  hundredsOneBottom_ = kInvalidIndex;
  for (uint8_t i = 0; i < kSegmentCount; i++) {
    middleDigitMap_[i] = kInvalidIndex;
    rightDigitMap_[i] = kInvalidIndex;
  }
  for (uint8_t i = 0; i < 4; i++) {
    labelMap_[i] = kInvalidIndex;
  }
}

void HayatiProUltraDisplay::begin() {
  allHiZ();
  clearElements();

  // Hardware-specific mapping for the vape display
  const uint8_t idxHundredsTop = addPair(7, 6);
  const uint8_t idxHundredsBottom = addPair(5, 6);

  const uint8_t idx2a = addPair(4, 3);
  const uint8_t idx2f = addPair(9, 3);
  const uint8_t idx2b = addPair(5, 3);
  const uint8_t idx2g = addPair(3, 4);
  const uint8_t idx2e = addPair(8, 3);
  const uint8_t idx2d = addPair(7, 3);
  const uint8_t idx2c = addPair(6, 3);

  const uint8_t idx3a = addPair(5, 4);
  const uint8_t idx3f = addPair(3, 5);
  const uint8_t idx3b = addPair(6, 4);
  const uint8_t idx3g = addPair(4, 5);
  const uint8_t idx3c = addPair(7, 4);
  const uint8_t idx3d = addPair(8, 4);
  const uint8_t idx3e = addPair(9, 4);

  const uint8_t idxLightning = addPair(6, 5);
  const uint8_t idxLock = addPair(7, 5);
  const uint8_t idxL = addPair(3, 6);
  const uint8_t idxR = addPair(8, 5);

  const uint8_t middleDigitMap[kSegmentCount] = {idx2a, idx2b, idx2c, idx2d, idx2e, idx2f, idx2g};
  const uint8_t rightDigitMap[kSegmentCount] = {idx3a, idx3b, idx3c, idx3d, idx3e, idx3f, idx3g};

  configureDigits(idxHundredsTop, idxHundredsBottom, middleDigitMap, rightDigitMap);
  configureLabels(idxLightning, idxLock, idxL, idxR);
}

int8_t HayatiProUltraDisplay::addPair(uint8_t highPin, uint8_t lowPin) {
  if (pairCount_ >= 42 || highPin == lowPin) {
    return -1;
  }
  if (!isManagedPin(highPin) || !isManagedPin(lowPin)) {
    return -1;
  }
  pairs_[pairCount_] = {highPin, lowPin};
  enabled_[pairCount_] = false;
  pairCount_++;
  return static_cast<int8_t>(pairCount_ - 1);
}

void HayatiProUltraDisplay::setScanTimingUs(uint32_t onTimeUs, uint32_t offTimeUs) {
  onTimeUs_ = onTimeUs;
  offTimeUs_ = offTimeUs;
}

bool HayatiProUltraDisplay::setElement(uint8_t elementIndex, bool on) {
  if (elementIndex >= pairCount_) {
    return false;
  }
  enabled_[elementIndex] = on;
  return true;
}

void HayatiProUltraDisplay::clearElements() {
  for (uint8_t i = 0; i < pairCount_; i++) {
    enabled_[i] = false;
  }
}

bool HayatiProUltraDisplay::setLabel(Label label, bool on) {
  const uint8_t mappedIndex = labelMap_[static_cast<uint8_t>(label)];
  if (mappedIndex == kInvalidIndex) {
    return false;
  }
  return setElement(mappedIndex, on);
}

void HayatiProUltraDisplay::configureLabels(uint8_t lightningIndex, uint8_t lockIndex, uint8_t lIndex, uint8_t rIndex) {
  labelMap_[static_cast<uint8_t>(Label::Lightning)] = lightningIndex;
  labelMap_[static_cast<uint8_t>(Label::Lock)] = lockIndex;
  labelMap_[static_cast<uint8_t>(Label::L)] = lIndex;
  labelMap_[static_cast<uint8_t>(Label::R)] = rIndex;
}

void HayatiProUltraDisplay::configureDigits(uint8_t hundredsOneTop, uint8_t hundredsOneBottom,
                       const uint8_t middleDigitMap[kSegmentCount],
                       const uint8_t rightDigitMap[kSegmentCount]) {
  hundredsOneTop_ = hundredsOneTop;
  hundredsOneBottom_ = hundredsOneBottom;
  for (uint8_t i = 0; i < kSegmentCount; i++) {
    middleDigitMap_[i] = middleDigitMap[i];
    rightDigitMap_[i] = rightDigitMap[i];
  }
}

bool HayatiProUltraDisplay::setNumber(uint16_t value) {
  if (value > 199) {
    return false;
  }
  if (hundredsOneTop_ != kInvalidIndex) {
    setElement(hundredsOneTop_, value >= 100);
  }
  if (hundredsOneBottom_ != kInvalidIndex) {
    setElement(hundredsOneBottom_, value >= 100);
  }
  const uint8_t twoDigitValue = static_cast<uint8_t>(value % 100);
  const uint8_t middle = twoDigitValue / 10;
  const uint8_t right = twoDigitValue % 10;
  if (value < 10) {
    for (uint8_t segment = 0; segment < kSegmentCount; segment++) {
      const uint8_t elementIndex = middleDigitMap_[segment];
      if (elementIndex != kInvalidIndex) {
        setElement(elementIndex, false);
      }
    }
  } else {
    applyDigitToMap(middleDigitMap_, middle);
  }
  applyDigitToMap(rightDigitMap_, right);
  return true;
}

void HayatiProUltraDisplay::show() {
  if (pairCount_ == 0 || !findNextEnabledIndex(currentIndex_, activeIndex_)) {
    allHiZ();
    return;
  }
  const uint32_t now = micros();
  if (phaseOn_) {
    if (now - lastStepUs_ >= onTimeUs_) {
      allHiZ();
      phaseOn_ = false;
      lastStepUs_ = now;
      currentIndex_ = (activeIndex_ + 1) % pairCount_;
    }
    return;
  } else {
    if (now - lastStepUs_ >= offTimeUs_) {
      drivePair(activeIndex_);
      phaseOn_ = true;
      lastStepUs_ = now;
    }
    return;
  }
}

bool HayatiProUltraDisplay::isManagedPin(uint8_t pin) const {
  for (uint8_t i = 0; i < pinCount_; i++) {
    if (pins_[i] == pin) {
      return true;
    }
  }
  return false;
}

void HayatiProUltraDisplay::allHiZ() {
  for (uint8_t i = 0; i < pinCount_; i++) {
    pinMode(pins_[i], INPUT);
  }
}

void HayatiProUltraDisplay::drivePair(uint8_t pairIndex) {
  allHiZ();
  pinMode(pairs_[pairIndex].highPin, OUTPUT);
  digitalWrite(pairs_[pairIndex].highPin, HIGH);
  pinMode(pairs_[pairIndex].lowPin, OUTPUT);
  digitalWrite(pairs_[pairIndex].lowPin, LOW);
}

bool HayatiProUltraDisplay::findNextEnabledIndex(uint8_t startIndex, uint8_t& outIndex) const {
  for (uint8_t checked = 0; checked < pairCount_; checked++) {
    const uint8_t idx = (startIndex + checked) % pairCount_;
    if (enabled_[idx]) {
      outIndex = idx;
      return true;
    }
  }
  return false;
}

void HayatiProUltraDisplay::applyDigitToMap(const uint8_t digitMap[kSegmentCount], uint8_t digit) {
  if (digit > 9) {
    return;
  }
  const uint8_t mask = digitToSegmentMask(digit);
  for (uint8_t segment = 0; segment < kSegmentCount; segment++) {
    const uint8_t elementIndex = digitMap[segment];
    if (elementIndex == kInvalidIndex) {
      continue;
    }
    const bool segmentOn = ((mask >> segment) & 0x01) != 0;
    setElement(elementIndex, segmentOn);
  }
}

uint8_t HayatiProUltraDisplay::digitToSegmentMask(uint8_t digit) const {
  switch (digit) {
    case 0: return 0b00111111;  // a,b,c,d,e,f
    case 1: return 0b00000110;  // b,c
    case 2: return 0b01011011;  // a,b,d,e,g
    case 3: return 0b01001111;  // a,b,c,d,g
    case 4: return 0b01100110;  // b,c,f,g
    case 5: return 0b01101101;  // a,c,d,f,g
    case 6: return 0b01111101;  // a,c,d,e,f,g
    case 7: return 0b00000111;  // a,b,c
    case 8: return 0b01111111;  // a,b,c,d,e,f,g
    case 9: return 0b01101111;  // a,b,c,d,f,g
    default: return 0;
  }
}
