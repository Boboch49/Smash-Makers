#pragma once
#include <stdint.h>
#include "mechanical_profile.h"

struct DebouncedButton {
  bool raw = false, stable = false;
  uint32_t changed = 0;
  bool update(bool pressed, uint32_t now) {
    if (pressed != raw) { raw = pressed; changed = now; }
    if (raw != stable && (uint32_t)(now - changed) >= 30) {
      stable = raw;
      return stable; // une seule action par appui
    }
    return false;
  }
};

struct RuntimeSettings {
  int sensitivity[2] = {6, 6};
  bool reverse[2] = {false, false};
  uint8_t matrixBrightness = 10, stripBrightness = 100;
  uint16_t speed = 22000, acceleration = Mechanical::ACCELERATION;
  uint32_t jerk = 400000;
  uint16_t ledBudgetMa = 10000, otherLoadsMa = 2000;
};
