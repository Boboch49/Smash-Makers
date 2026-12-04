#pragma once
#include <stdint.h>
#include <math.h>

// Planificateur indépendant du matériel : un appel retourne au plus un micro-pas.
struct MotionRamp {
  float speed = 0, phase = 0;
  uint32_t last = 0;
  bool initialized = false;
  void reset() { speed = 0; phase = 0; initialized = false; }
  int tick(long position, long target, long low, long high, uint32_t now,
           float maximum, float acceleration) {
    if (!initialized) { last = now; initialized = true; return 0; }
    float dt = (uint32_t)(now - last) * 0.000001f;
    last = now;
    if (dt > 0.01f) dt = 0.01f; // aucun rattrapage en rafale après un blocage
    if (target < low) target = low;
    if (target > high) target = high;
    const long delta = target - position;
    if (!delta || maximum <= 0 || acceleration <= 0) { speed = phase = 0; return 0; }
    const int direction = delta > 0 ? 1 : -1;
    const float distance = fabsf((float)delta);
    float desired = direction * maximum;
    if (speed * direction < 0 || speed * speed / (2 * acceleration) >= distance)
      desired = 0;
    const float increment = acceleration * dt;
    if (speed < desired) speed = fminf(desired, speed + increment);
    if (speed > desired) speed = fmaxf(desired, speed - increment);
    phase += fabsf(speed) * dt;
    if (phase < 1 || speed == 0) return 0;
    phase = fminf(phase - 1, 1.0f);
    const int step = speed > 0 ? 1 : -1;
    if ((step > 0 && position >= high) || (step < 0 && position <= low)) {
      speed = phase = 0; return 0;
    }
    return step;
  }
};
