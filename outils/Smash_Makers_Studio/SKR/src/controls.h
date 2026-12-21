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
  #ifndef ENCODER_REVERSE_J1
  #define ENCODER_REVERSE_J1 0
#endif
#ifndef ENCODER_REVERSE_J2
  #define ENCODER_REVERSE_J2 0
#endif
  bool reverse[2] = {ENCODER_REVERSE_J1 != 0, ENCODER_REVERSE_J2 != 0};
  uint8_t matrixBrightness = 10, stripBrightness = 100;
  #ifndef GAME_SPEED
  #define GAME_SPEED 22000
#endif
#ifndef GAME_ACCEL
  #define GAME_ACCEL Mechanical::ACCELERATION
#endif
  uint16_t speed = GAME_SPEED, acceleration = GAME_ACCEL;
  uint32_t jerk = 400000;
  uint16_t ledBudgetMa = 10000, otherLoadsMa = 2000;
  uint8_t volume[3] = {65, 65, 65};   // SMASH, HOCKEY, STRANGE (0..100), charges depuis service_store
};
