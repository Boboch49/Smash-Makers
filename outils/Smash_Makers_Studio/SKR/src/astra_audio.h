#pragma once
#include <Arduino.h>
#include "audio_types.h"

// The SKR sends small audio commands. Mixing and output run on the ESP32.
class AstraAudio {
  bool active = false;
public:
  uint16_t toneId = 0, stopId = 0, toneHz = 0, toneMs = 0;
  uint32_t toneAt = 0;
  void begin() {}
  void poll() {}
  bool failed() const { return false; }
  void noteEffect() { active = true; }
  bool play(Sfx, uint8_t = 1) { active = true; return true; }
  void beep(uint32_t hz, uint32_t ms) {
    toneHz = hz > 8000 ? 8000 : hz;
    toneMs = ms > 5000 ? 5000 : ms;
    toneAt = millis();
    ++toneId;
    active = true;
  }
  void stop() {
    if (active) { ++stopId; active = false; }
  }
};
static AstraAudio astraAudio;
