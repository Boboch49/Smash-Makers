#pragma once
#include <stdint.h>

// Balle en REBONDS ARRONDIS (principe de Mark Polak / table d'arcade motorisee, valide au banc le 10/12/2026 avec le
// firmware skr_rebond : 50 cm/s et 5 m/s2 sur Y et Z, aucun pas perdu).
// Chaque axe de la balle (Y = longueur, Z = pont) suit SON PROPRE profil trapezoidal vers sa ligne d'arret :
// il accelere jusqu'a sa vitesse de croisiere, freine pour arriver a vitesse nulle sur la ligne, puis repart.
// Aucun axe ne change jamais de sens d'un coup -> plus de saut de vitesse, la balle dessine des coins arrondis.
// Tout est calcule dans l'interruption du moteur de pas, en entiers (STM32G0 sans FPU) : une boucle
// principale lente ou bloquee ne peut ni faire depasser une ligne ni couper un mouvement en pleine vitesse.
//
// Unites : v, vmax = increment de phase par tick (2^32 = 1 pas par tick) ; accel = variation de v par tick.
// Test de freinage : distance d'arret v^2/(2a) <= distance restante  <=>  restant*2*accel <= (v>>16)^2.
namespace Motion {
struct BallAxisRun {
  static constexpr uint32_t ARRIVE_TOL = 8;   // pas 1/16 (0,1 mm) : arret accepte comme arrivee
  volatile int32_t target = 0;                // ligne ou l'axe doit s'arreter
  volatile int32_t autoLow = 0, autoHigh = 0; // Z : rebonds automatiques entre les deux bords
  volatile bool autoBounce = false;
  volatile bool halt = false;                 // freiner jusqu'a l'arret sans viser la ligne
  volatile bool arrived = false;              // arrete sur la ligne (Y : la boucle decide frappe ou point)
  volatile uint16_t bounces = 0;              // nombre de rebonds automatiques (Z sur les bords)
  volatile uint32_t vmax = 0;
  uint32_t accel = 1, brakeK = 2, brakeLimit = 0xFFFFFFFFu / 2;
  uint32_t v = 0, phase = 0;
  int8_t motion = 0;                          // sens reel du mouvement, 0 = arrete
  bool dirPending = false;                    // un tick d'attente apres changement de DIR
  // Comptage direct 1/8 (STEP_NATIVE_8) : shift=1, chaque pas emis vaut 2 pas 1/16. v, vmax, accel et les
  // distances internes sont alors en pas 1/8 ; target / pos restent en pas 1/16.
  uint8_t shift = 0;

  void reset() { v = 0; phase = 0; motion = 0; dirPending = false; arrived = false; halt = false; autoBounce = false; vmax = 0; }
  void configure(uint32_t vmaxInc, uint32_t accelInc, uint8_t sh = 0) {
    shift = sh; vmax = vmaxInc; accel = accelInc ? accelInc : 1; brakeK = 2 * accel; brakeLimit = 0xFFFFFFFFu / brakeK;
  }
  // Un tick. Retour : sens du pas a emettre (+1/-1) ou 0. newDir != 0 : regler la broche DIR sur ce sens.
  int8_t tick(int32_t pos, int8_t &newDir) {
    newDir = 0;
    const int32_t diff = (target - pos) >> shift; // en pas emis (1/16, ou 1/8 en comptage direct)
    if (motion == 0) {
      if (halt) return 0;
      const uint32_t distance = uint32_t(diff < 0 ? -diff : diff);
      if (distance <= (ARRIVE_TOL >> shift)) {
        if (autoBounce) { target = target == autoHigh ? autoLow : autoHigh; ++bounces; }
        else arrived = true;
        return 0;
      }
      if (arrived) return 0;
      motion = diff > 0 ? 1 : -1; newDir = motion; dirPending = true; phase = 0;
      return 0;
    }
    if (dirPending) { dirPending = false; return 0; }
    const int8_t want = halt ? 0 : (diff > 0 ? 1 : (diff < 0 ? -1 : 0));
    bool brake;
    if (want != motion) brake = true;
    else {
      const uint32_t remaining = uint32_t(diff < 0 ? -diff : diff), w = v >> 16;
      brake = remaining < brakeLimit && remaining * brakeK <= w * w;
    }
    if (brake) v = v > accel ? v - accel : 0;
    else if (v < vmax) v = vmax - v > accel ? v + accel : vmax;
    else if (v > vmax) v = v - vmax > accel ? v - accel : vmax;
    if (v == 0) { motion = 0; phase = 0; return 0; }
    const uint32_t previous = phase; phase += v;
    return phase < previous ? motion : 0;
  }
  bool stopped() const { return motion == 0; }
};
}
