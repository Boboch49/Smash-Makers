#pragma once
#include <stdint.h>
#include <math.h>

namespace Motion {
inline float clamp(float x, float low, float high) { return fminf(high, fmaxf(low, x)); }
inline float approach(float current, float target, float increment) {
  return current < target ? fminf(target, current + increment) : fmaxf(target, current - increment);
}

// Commande de vitesse continue, séparée de la génération des impulsions.
struct Tracker {
  float velocity = 0, acceleration = 0, previousFeedforward=0;
  bool feedforwardInitialized=false;
  void reset() { velocity = acceleration = previousFeedforward = 0;feedforwardInitialized=false; }
  // Identical critically damped position/velocity tracking on both ball axes.
  float updateCoordinated(float position,float target,float feedforward,float dt,float maximum,float maxAcceleration,float maxJerk,float low,float high){
    if(dt<=0||maximum<=0||maxAcceleration<=0||maxJerk<=0||high<=low){reset();return 0;}
    dt=fminf(dt,.004f);target=clamp(target,low,high);feedforward=clamp(feedforward,-maximum,maximum);
    float error=target-position;
    float prior=feedforwardInitialized?previousFeedforward:0;feedforwardInitialized=true;previousFeedforward=feedforward;
    float plannedAcceleration=clamp((feedforward-prior)/dt,-maxAcceleration,maxAcceleration);
    float request=clamp(plannedAcceleration+64.f*error+16.f*(feedforward-velocity),-maxAcceleration,maxAcceleration);
    acceleration=approach(acceleration,request,maxJerk*dt);
    velocity=clamp(velocity+acceleration*dt,-maximum,maximum);
    // V27 test: no predictive slowing near limits; counter bounds remain active.
    if((position<=low&&velocity<0)||(position>=high&&velocity>0)){reset();return 0;}
    return velocity;
  }
  float update(float position, float target, float feedforward, float dt,
               float maximum, float maxAcceleration, float maxJerk, float low, float high) {
    if (dt <= 0 || maximum <= 0 || maxAcceleration <= 0 || maxJerk <= 0 || high <= low) {
      reset(); return 0;
    }
    dt = fminf(dt, 0.004f);
    target = clamp(target, low, high);
    const float error = target - position;
    if (fabsf(error) < 0.45f && fabsf(feedforward) < 0.5f && fabsf(velocity) < 2) {
      reset(); return 0;
    }
    // Correction de position sans pousser systématiquement à la vitesse maximale.
    float desired = clamp(feedforward + 12.0f * error, -maximum, maximum);
    // V27 test: no predictive slowing near limits.
    const float requestedAcceleration = clamp(60.0f * (desired - velocity), -maxAcceleration, maxAcceleration);
    acceleration = approach(acceleration, requestedAcceleration, maxJerk * dt);
    velocity = clamp(velocity + acceleration * dt, -maximum, maximum);
    if ((position <= low && velocity < 0) || (position >= high && velocity > 0)) {
      reset(); return 0;
    }
    return velocity;
  }
};

// Accumulateur de phase : pas régulièrement répartis sur une horloge fixe.
struct PulseAxis {
  uint32_t phase = 0;
  volatile int8_t direction = 0;
  volatile int32_t position = 0;
  int tick(uint32_t increment, int8_t requestedDirection, int32_t low, int32_t high) {
    if (!increment || !requestedDirection) { phase = 0; direction = requestedDirection; return 0; }
    if (direction != requestedDirection) {
      direction = requestedDirection; phase = 0;
      return 0; // une période complète pour établir DIR avant STEP
    }
    if ((direction > 0 && position >= high) || (direction < 0 && position <= low)) {
      phase = 0; return 0;
    }
    const uint32_t previous = phase;
    phase += increment;
    if (phase >= previous) return 0;
    position += direction;
    return direction;
  }
};

// Retour au centre : les deux cibles partagent le même avancement quintique.
struct CoordinatedReturn {
  float from[2] = {}, to[2] = {}, duration = 0.2f, elapsed = 0;
  bool initialized = false;
  void begin(float x, float y, float targetX, float targetY, float maximum, float accel, float jerk) {
    from[0] = x; from[1] = y; to[0] = targetX; to[1] = targetY;
    const float length = fmaxf(fabsf(targetX - x), fabsf(targetY - y));
    duration = fmaxf(0.2f, fmaxf(1.875f * length / maximum,
      fmaxf(sqrtf(5.78f * length / accel), cbrtf(60 * length / jerk))));
    elapsed = 0; initialized = true;
  }
  void advance(float dt, float target[2], float speed[2]) {
    elapsed = fminf(duration, elapsed + dt);
    const float t = clamp(elapsed / duration, 0, 1);
    const float t2 = t*t, t3 = t2*t;
    const float p = t3 * (10 + t * (-15 + 6*t));
    const float v = 30 * t2 * (1-t) * (1-t) / duration;
    for (int axis = 0; axis < 2; ++axis) {
      target[axis] = from[axis] + (to[axis] - from[axis]) * p;
      speed[axis] = (to[axis] - from[axis]) * v;
    }
  }
  bool finished() const { return elapsed >= duration; }
};
}
