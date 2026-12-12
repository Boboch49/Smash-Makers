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
  // gain/innerGain/brake : 4 / 16 / 100 % par defaut (suivi en jeu) ; retour de balle rapide : 25 / 100 / 50 %.
  float updateCoordinated(float position,float target,float feedforward,float dt,float maximum,float maxAcceleration,float maxJerk,float low,float high,float gain=4.f,float innerGain=16.f,float brake=1.f){
    if(dt<=0||maximum<=0||maxAcceleration<=0||maxJerk<=0||high<=low){reset();return 0;}
    dt=fminf(dt,.004f);target=clamp(target,low,high);feedforward=clamp(feedforward,-maximum,maximum);
    float error=target-position;
    float prior=feedforwardInitialized?previousFeedforward:0;feedforwardInitialized=true;previousFeedforward=feedforward;
    float plannedAcceleration=clamp((feedforward-prior)/dt,-maxAcceleration,maxAcceleration);
    // 64*e+16*(ff-v) = 16*(ff+4e-v). Loin de la cible, l'ecart de vitesse visee est en plus limite a ce
    // qu'on peut encore freiner (sqrt(2*0.5*a*|e|)) : avant, a 50 cm/s avec 0,3 m/s2 la balle depassait sa
    // cible de 10 a 20 cm et oscillait (TRACE 10/12/2026). Pres de la cible, comportement inchange.
    const float reach=fminf(gain*fabsf(error),sqrtf(brake*maxAcceleration*fabsf(error)));
    const float wanted=feedforward+(error<0?-reach:reach);
    float request=clamp(plannedAcceleration+innerGain*(wanted-velocity),-maxAcceleration,maxAcceleration);
    acceleration=approach(acceleration,request,maxJerk*dt);
    velocity=clamp(velocity+acceleration*dt,-maximum,maximum);
    // V27 test: no predictive slowing near limits; counter bounds remain active.
    if((position<=low&&velocity<0)||(position>=high&&velocity>0)){reset();return 0;}
    return velocity;
  }
  // gain = reactivite (6 d'origine) ; la boucle interne suit dans le meme rapport (40 pour 6).
  float update(float position, float target, float feedforward, float dt,
               float maximum, float maxAcceleration, float maxJerk, float low, float high, float gain = 6.0f) {
    if (dt <= 0 || maximum <= 0 || maxAcceleration <= 0 || maxJerk <= 0 || high <= low) {
      reset(); return 0;
    }
    dt = fminf(dt, 0.004f);
    target = clamp(target, low, high);
    const float error = target - position;
    // PD direct sur l'acceleration (pas d'etage intermediaire "vitesse desiree" a rejoindre) :
    // la version precedente calculait une vitesse cible puis limitait l'acceleration reelle pour la
    // rejoindre - ce retard supplementaire entretenait une oscillation permanente (confirme par
    // TRACE : cible fixe, chahut d'amplitude ~1300 pas sans aucun amortissement sur 8+ secondes).
    // Ici l'acceleration est commandee directement depuis l'ecart ET la vitesse mesures (comme un
    // ressort+amortisseur), sans etage de retard : a = Kp*ecart - Kd*vitesse, amorti au-dela du
    // critique (Kd ~ 2*sqrt(Kp)*1.2) pour qu'il n'y ait structurellement pas de depassement.
    // Loin de la cible l'ecart est enorme -> accel saturee a maxAcceleration (freinage/lancement
    // brut, rien de visible de loin) ; pres de la cible le terme en vitesse freine fort et net.
    if (fabsf(error) < 1.5f && fabsf(velocity) < 2) {
      reset(); return 0;
    }
    // 80*e-40*v = 40*(2e-v) : on vise la vitesse 2*e, limitee a ce qu'on peut encore freiner avec la
    // moitie de l'acceleration (marge pour le jerk). Pres de la cible : strictement le meme PD qu'avant.
    // Loin : plus de depassement (avant : ~1 cm a 50 cm/s, bien plus avec les blocages de boucle).
    // Gain 6 (avant 2) : pres de la cible la raquette rejoignait le codeur avec une constante de temps de
    // 0,5 s (reaction molle). 6 = toujours sans depassement (simule), 1 cm en 0,23 s au lieu de 1,1 s.
    // Freinage prevu a 35 % de l'acceleration (marge pour le jerk) : aucun depassement simule a 0,75 m/s2.
    const float reach = fminf(gain * fabsf(error), sqrtf(0.7f * maxAcceleration * fabsf(error)));
    const float wanted = error < 0 ? -reach : reach;
    const float requestedAcceleration = clamp(gain * (40.0f / 6.0f) * (wanted - velocity), -maxAcceleration, maxAcceleration);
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
  // stride = pas 1/16 par impulsion (2 en comptage direct 1/8). Le premier pas qui sortirait des butees est refuse.
  int tick(uint32_t increment, int8_t requestedDirection, int32_t low, int32_t high, int32_t stride = 1) {
    if (!increment || !requestedDirection) { phase = 0; direction = requestedDirection; return 0; }
    if (direction != requestedDirection) {
      direction = requestedDirection; phase = 0;
      return 0; // une période complète pour établir DIR avant STEP
    }
    if ((direction > 0 && position + stride > high) || (direction < 0 && position - stride < low)) {
      phase = 0; return 0;
    }
    const uint32_t previous = phase;
    phase += increment;
    if (phase >= previous) return 0;
    position += direction * stride;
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
