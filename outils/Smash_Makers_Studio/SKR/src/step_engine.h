#pragma once
#include <Arduino.h>
#include <HardwareTimer.h>
#include "motion_profile.h"
#include "ball_motion.h"
#include "mechanical_profile.h"

// SMASH_FAST=1 (par defaut, valide en jeu le 11/12/2026) : l'interruption moteurs s'execute depuis la RAM (pas
// d'attente de la flash a 64 MHz) et le firmware est compile en -O2 (scripts/compiler_override.py) au lieu de -Os.
// Mesure : boucle principale ~3,5 fois plus rapide en jeu, trous max 125 ms -> 18 ms. SMASH_FAST=0 pour revenir.
#ifndef SMASH_FAST
#define SMASH_FAST 1
#endif
#if SMASH_FAST
#define SMASH_RAMFUNC __attribute__((section(".RamFunc"), noinline))
#else
#define SMASH_RAMFUNC
#endif
// TIM2 réservé aux impulsions. TIM1 reste aux LED, TIM3/4 aux usages existants.
class StepEngine {
public:
  // 48 kHz (avant 64 kHz) : l'interruption mangeait la majorite du processeur (VIVANT TOURS=7..47 en 2 s).
  // Axes en 1/8 : une impulsion physique tous les 2 pas comptes -> en comptage direct, une impulsion par passage (voir mechanical_profile.h).
  // Axes en 1/16 (mode codeurs, avant prise d'origine) : jusqu'a 24000 pas/s (un tick bas entre 2 impulsions).
  static constexpr uint32_t frequency = STEP_ISR_HZ; // 48000 (valide) ou 56000 (essai, voir mechanical_profile.h)
  static constexpr uint32_t FULL_STEP_LIMIT = frequency / 2;
  static constexpr bool NATIVE8 = STEP_NATIVE_8;
  // 1/8 : comptage direct = une impulsion (2 pas comptes) par passage ; sinon un pas compte par passage.
  static constexpr uint32_t HALF_STEP_LIMIT = NATIVE8 ? 2 * frequency - 1000 : frequency - 1000;
  static_assert(Mechanical::PADDLE_SPEED_LIMIT<=HALF_STEP_LIMIT&&Mechanical::BALL_SPEED_LIMIT<=HALF_STEP_LIMIT,"Vitesse 1/8 trop haute pour la frequence du moteur de pas");
  Motion::PulseAxis axes[4];
  volatile uint32_t emitted[4] = {};
  volatile bool stopRequested = false;
  volatile uint8_t context=0;
  bool begun = false;
  // Balle en jeu : un profil par axe (Y = ball[0], Z = ball[1]), voir ball_motion.h.
  Motion::BallAxisRun ball[2];
  volatile bool serveFollowMode=false;uint8_t serveOwner=0;
  // Lisse le suivi balle/raquette : n'inverse le sens de l'axe Z (pont, plus lourd/2 moteurs) que si la
  // raquette confirme ce nouveau sens plusieurs pas de suite, au lieu de recopier chaque micro-tremblement.
  volatile int8_t serveFollowPendingDir=0;volatile uint8_t serveFollowPendingCount=0;
  #ifndef SERVE_FOLLOW_HYSTERESIS
  #define SERVE_FOLLOW_HYSTERESIS 2
  #endif
  void stopServeFollow(){const uint32_t key=__get_PRIMASK();__disable_irq();serveFollowMode=false;serveFollowPendingDir=0;serveFollowPendingCount=0;__set_PRIMASK(key);}
  // expectedOffset = ecart Z balle - raquette quand la balle est en face (pas) : Z suit ensuite la raquette pas a pas.
  bool startServeFollow(uint8_t player,int32_t expectedOffset){
    if(player!=1&&player!=2)return false;
    uint8_t axis=player==2?3:0;
    const uint32_t key=__get_PRIMASK();__disable_irq();
    int32_t offset=axes[2].position-axes[axis].position-expectedOffset;
    bool ok=!ballMode&&(enabled&(1U<<axis))&&(enabled&4)&&offset>=-2&&offset<=2&&strideShift(axis)==strideShift(2);
    if(ok){serveOwner=axis;serveFollowMode=true;axes[axis].phase=0;}
    __set_PRIMASK(key);return ok;
  }
  // ballMode : la balle (Y/Z) est pilotee par ball[] dans l'interruption. segmentFault : pas hors limites.
  volatile bool ballMode=false,segmentFault=false;
  // Bit i = pilote de l'axe i reellement en 1/8 (confirme par UART) : une impulsion physique tous les
  // 2 pas 1/16 comptes (positions paires). 0 pendant prises d'origine, tests et mode codeurs seul.
  volatile uint8_t halfStepMask=0;
  inline bool physicalPulse(unsigned i,int32_t position)const{return NATIVE8||!(((halfStepMask>>i)&1U)&&(position&1));}
  // Comptage direct 1/8 : l'axe avance de 2 pas 1/16 par impulsion (shift 1). Sinon 1 pas par impulsion.
  inline uint8_t strideShift(unsigned i)const{return (NATIVE8&&((halfStepMask>>i)&1U))?1:0;}
  // Increments en pas EMIS par tick (2^32 = 1 impulsion par passage).
  uint32_t axisSpeedIncrement(unsigned i,float stepsPerSecond)const{const float v=fminf(fmaxf(stepsPerSecond,0.f),float(HALF_STEP_LIMIT))/float(1u<<strideShift(i));return uint32_t(fminf(v*(4294967296.0f/frequency),4294967040.0f));}
  uint32_t axisAccelIncrement(unsigned i,float stepsPerSecond2)const{return uint32_t(fmaxf(stepsPerSecond2/float(1u<<strideShift(i)),1.f)*(4294967296.0f/frequency/frequency));}
  // ---- Balle : API appelee par la boucle principale (sections courtes protegees) ----
  static uint32_t speedIncrement(float stepsPerSecond){return uint32_t(fminf(fmaxf(stepsPerSecond,0.f),float(HALF_STEP_LIMIT))*(4294967296.0f/frequency));}
  static uint32_t accelIncrement(float stepsPerSecond2){return uint32_t(fmaxf(stepsPerSecond2,1.f)*(4294967296.0f/frequency/frequency));}
  // Lance (ou reprend) la balle depuis l'arret ou en mouvement. Y vise yTarget (ligne de raquette), Z rebondit
  // tout seul entre zLow et zHigh en commencant vers zTarget. Vitesses en pas 1/16 par s, acceleration en pas/s2.
  bool ballStart(int32_t yTarget,float vy,int32_t zTarget,int32_t zLow,int32_t zHigh,float vz,float accel){
    if(yTarget<lower[1]||yTarget>upper[1]||zLow<lower[2]||zHigh>upper[2]||zLow>=zHigh||zTarget<zLow||zTarget>zHigh)return false;
    const uint32_t ay=axisAccelIncrement(1,accel),az=axisAccelIncrement(2,accel);
    const uint32_t key=__get_PRIMASK();__disable_irq();
    serveFollowMode=false;
    if(!ballMode){ball[0].reset();ball[1].reset();ballYCaptured=false;}
    ball[0].configure(axisSpeedIncrement(1,vy),ay,strideShift(1));ball[1].configure(axisSpeedIncrement(2,vz),az,strideShift(2));
    ball[0].target=yTarget;ball[0].halt=false;ball[0].arrived=false;ballYCaptured=false;
    ball[1].autoLow=zLow;ball[1].autoHigh=zHigh;ball[1].autoBounce=true;ball[1].target=zTarget;ball[1].halt=false;ball[1].arrived=false;
    ballReleaseRequested=false;ballMode=true;
    __set_PRIMASK(key);return true;
  }
  // Nouvelle trajectoire apres une frappe : Y repart vers yTarget, Z change de vitesse et/ou de bord vise.
  // L'interruption freine d'abord si le sens change : jamais de demi-tour instantane.
  bool ballRedirect(int32_t yTarget,float vy,int32_t zTarget,float vz){
    if(!ballMode||yTarget<lower[1]||yTarget>upper[1])return false;
    const uint32_t key=__get_PRIMASK();__disable_irq();
    ball[0].vmax=axisSpeedIncrement(1,vy);ball[0].target=yTarget;ball[0].arrived=false;ballYCaptured=false;
    ball[1].vmax=axisSpeedIncrement(2,vz);if(zTarget==ball[1].autoLow||zTarget==ball[1].autoHigh)ball[1].target=zTarget;
    __set_PRIMASK(key);return true;
  }
  // Arret doux : les deux axes freinent a l'acceleration de la balle (jamais au-dela d'une ligne, puisqu'un
  // axe en mouvement a toujours sa distance d'arret devant lui), puis la balle est rendue au suivi normal.
  void cancelSegment(){const uint32_t key=__get_PRIMASK();__disable_irq();if(ballMode){ball[0].halt=ball[1].halt=true;ballReleaseRequested=true;}__set_PRIMASK(key);}
  bool ballActive()const{return ballMode;}
  bool ballMoving()const{return ballMode&&!(ball[0].stopped()&&ball[1].stopped());}
  // Y arrete sur sa ligne de raquette ; zAtArrival = position Z a cet instant (decision frappe/point).
  bool ballYArrived(int32_t&zAtArrival)const{if(!ballMode||ball[0].halt||!ball[0].arrived||!ballYCaptured)return false;zAtArrival=ballYArrivalZ;return true;}
  uint16_t ballWallBounces()const{return ball[1].bounces;}
  // Vitesse reelle d'un axe de la balle (0 = Y, 1 = Z), pas 1/16 par s, toujours positive.
  float ballAxisSpeed(unsigned i)const{if(!ballMode||i>1)return 0;return float(ball[i].v)*(float(frequency<<ball[i].shift)/4294967296.0f);}
  int32_t ballYTarget()const{return ball[0].target;}
  // Sortie apres un point : Y file vers yTarget, Z freine jusqu'a l'arret sur place (plus de rebond ni de
  // glissement de cote : la balle ne peut pas venir taper le flanc d'une raquette derriere la ligne).
  bool ballRunoutY(int32_t yTarget,float vy,bool haltZ=true){
    if(!ballMode||yTarget<lower[1]||yTarget>upper[1])return false;
    const uint32_t key=__get_PRIMASK();__disable_irq();
    ball[0].vmax=axisSpeedIncrement(1,vy);ball[0].target=yTarget;ball[0].arrived=false;ball[0].halt=false;ballYCaptured=false;
    if(haltZ)ball[1].halt=true;   // sinon Z continue sa diagonale (et ses rebonds) pendant la sortie
    __set_PRIMASK(key);return true;
  }
  int8_t ballZHeading()const{const int32_t d=ball[1].target-axes[2].position;return d>0?1:d<0?-1:0;}
  // Vitesse vectorielle reelle de la balle (pas/s), pour les traces.
  float ballSpeed()const{if(!ballMode)return 0;const float vy=float(ball[0].v)*(float(frequency<<ball[0].shift)/4294967296.0f),vz=float(ball[1].v)*(float(frequency<<ball[1].shift)/4294967296.0f);return sqrtf(vy*vy+vz*vz);}
  HardwareTimer& homingTimer(){return timer;}
  int32_t lowerBound(unsigned i)const{return lower[i];}
  int32_t upperBound(unsigned i)const{return upper[i];}
  void begin(const int32_t positions[4], const int32_t lows[4], const int32_t highs[4], uint8_t mask) {
    { // Restore TIM2 ownership after the homing timer borrowed it.
      owner = this;
      timer.pause(); timer.setOverflow(frequency, HERTZ_FORMAT);
      timer.attachInterrupt(interrupt); timer.setInterruptPriority(1, 0);
      begun = true;
    }
    const uint32_t key = __get_PRIMASK(); __disable_irq();
    running = false;serveFollowMode=false;ballHardReset();segmentFault=false;
    for (int i = 0; i < 4; ++i) {
      axes[i].position = positions[i]; axes[i].phase = 0; axes[i].direction = 0;
      lower[i] = lows[i]; upper[i] = highs[i]; increment[i] = 0; direction[i] = 0; emitted[i] = 0;
    }
    enabled = mask; stopRequested = false;
    __set_PRIMASK(key);
    timer.resume();
  }
  void halt() {
    const uint32_t key = __get_PRIMASK(); __disable_irq();
    running = false;serveFollowMode=false;ballHardReset();
    for (auto &rate : increment) rate = 0;
    __set_PRIMASK(key);
  }
  // Securite si la boucle principale se bloque (vu jusqu'a 470 ms) : sans nouvelle consigne depuis
  // 50 ms, les vitesses sont reduites progressivement (3 m/s2) au lieu de continuer a pleine vitesse.
  static constexpr uint32_t WATCHDOG_TICKS = frequency / 20;
  static constexpr uint32_t WATCHDOG_DECREMENT = uint32_t(3.0f * 80000.0f / frequency * (4294967296.0f / frequency));
  volatile uint32_t sinceCommand = 0;
  void publish(const float rates[4]) {
    uint32_t magnitudes[4]; int8_t signs[4];
    for (int i = 0; i < 4; ++i) {
#ifdef BOUNCE_TEST_APP
      float limit = float(HALF_STEP_LIMIT); // firmware skr_rebond : pas de plafond de jeu, le test cherche la limite
#else
      float limit = Mechanical::AXIS_MAX_SPEED[i];
#endif
      // Pilote encore en 1/16 (prise d'origine non faite, mode codeurs) : une impulsion par pas compte,
      // donc jamais plus de FULL_STEP_LIMIT pas/s (un tick bas entre deux impulsions).
      const float axisLimit = ((halfStepMask >> i) & 1U) ? float(HALF_STEP_LIMIT) : float(FULL_STEP_LIMIT);
      if (limit > axisLimit) limit = axisLimit;
      if (serveFollowMode && i == serveOwner && limit > Mechanical::AXIS_MAX_SPEED[2]) limit = Mechanical::AXIS_MAX_SPEED[2];
      const float speed = fminf(limit, fabsf(rates[i]));
      magnitudes[i] = (uint32_t)fminf(speed / float(1u << strideShift(i)) * (4294967296.0f / frequency), 4294967040.0f);
      signs[i] = rates[i] > 0 ? 1 : rates[i] < 0 ? -1 : 0;
    }
    const uint32_t key = __get_PRIMASK(); __disable_irq();
    for (int i = 0; i < 4; ++i) { increment[i] = magnitudes[i]; direction[i] = signs[i]; }
    sinceCommand = 0;
    running = !stopRequested;
    __set_PRIMASK(key);
  }
  void snapshot(int32_t positions[4], uint32_t counts[4]) {
    const uint32_t key = __get_PRIMASK(); __disable_irq();
    for (int i = 0; i < 4; ++i) { positions[i] = axes[i].position; counts[i] = emitted[i]; }
    __set_PRIMASK(key);
  }
private:
  HardwareTimer timer{TIM2};
  static StepEngine *owner;
  volatile uint32_t increment[4] = {};
  volatile int8_t direction[4] = {};
  int32_t lower[4] = {}, upper[4] = {};
  uint8_t enabled = 0;
  volatile bool running = false;
  uint32_t highMask = 0;
  volatile bool ballReleaseRequested=false,ballYCaptured=false;volatile int32_t ballYArrivalZ=0;
  void ballHardReset(){ball[0].reset();ball[1].reset();ballMode=false;ballReleaseRequested=false;ballYCaptured=false;}
  const uint8_t stepBits[4] = {13, 10, 0, 3}; // X/Y/Z/E0, tous sur GPIOB
  const uint8_t dirBits[4] = {12, 2, 5, 4};
  const bool inverted[4] = {INVERT_X_DIR, INVERT_Y_DIR, INVERT_Z_DIR, INVERT_E0_DIR};
  // Diagnostic : duree max de l'interruption, mesuree 1 fois sur 64 (affichee dans VIVANT).
  static volatile uint32_t isrMaxUs, isrSample, isrSumUs, isrSamples;
  SMASH_RAMFUNC static void interrupt() {
    if (!owner) return;
    if ((++isrSample & 63U) == 0) { const uint32_t t0 = micros(); owner->tick(); const uint32_t d = micros() - t0; if (d > isrMaxUs) isrMaxUs = d; isrSumUs += d; ++isrSamples; }
    else owner->tick();
  }
public:
  static uint32_t takeIsrMaxUs() { const uint32_t v = isrMaxUs; isrMaxUs = 0; return v; }
  // Part du processeur prise par l'interruption (%), estimee sur les echantillons (duree moyenne x frequence).
  static uint32_t takeIsrLoadPct() { const uint32_t s = isrSumUs, n = isrSamples; isrSumUs = 0; isrSamples = 0; return n ? uint32_t(uint64_t(s) * frequency / n / 10000U) : 0; }
private:
  SMASH_RAMFUNC void tick() {
    GPIOB->BSRR = highMask << 16; // largeur STEP de 25 µs
    highMask = 0;
    if(aiStopRequested){running=false;stopRequested=true;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
    if (!running) return;
    // Chemin rapide : rien ne bouge (attente de service, balle en place) -> presque rien a faire.
    if (!ballMode && !serveFollowMode && !(increment[0] | increment[1] | increment[2] | increment[3])) { sinceCommand = 0; return; }
    if (++sinceCommand > WATCHDOG_TICKS) {
      for (int i = 0; i < 4; ++i) increment[i] = increment[i] > WATCHDOG_DECREMENT ? increment[i] - WATCHDOG_DECREMENT : 0;
      sinceCommand = WATCHDOG_TICKS;
    }
    // Dedicated user-requested bench: no command-age timeout. STOP and bounds remain.
    bool serveFollowHold=false;
    if(serveFollowMode){
      int8_t requested=direction[serveOwner];
      if(requested!=axes[2].direction){
        if(requested==serveFollowPendingDir){
          if(++serveFollowPendingCount>=SERVE_FOLLOW_HYSTERESIS){
            const uint32_t bit=1UL<<dirBits[2];GPIOC->BSRR=((requested>0)!=inverted[2])?bit:bit<<16;axes[2].direction=requested;
            serveFollowPendingCount=0;serveFollowPendingDir=0;
          } else serveFollowHold=true;
        } else { serveFollowPendingDir=requested;serveFollowPendingCount=1;serveFollowHold=true; }
      } else { serveFollowPendingCount=0;serveFollowPendingDir=0; }
    }
    if(ballMode){
      for(unsigned j=0;j<2;++j){
        const unsigned i=j+1;int8_t newDir;const int8_t stepDir=ball[j].tick(axes[i].position,newDir);
        if(newDir){GPIO_TypeDef* port=i==2?GPIOC:GPIOB;const uint32_t bit=1UL<<dirBits[i];port->BSRR=((newDir>0)!=inverted[i])?bit:bit<<16;axes[i].direction=newDir;}
        if(!stepDir)continue;
        const int32_t next=axes[i].position+(int32_t(stepDir)<<ball[j].shift);
        if(!(enabled&(1U<<i))||next<lower[i]||next>upper[i]){ballHardReset();segmentFault=true;running=false;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
        axes[i].position=next;emitted[i]+=1u<<ball[j].shift;if(physicalPulse(i,next))highMask|=1UL<<stepBits[i];
      }
      if(ball[0].arrived&&!ballYCaptured){ballYArrivalZ=axes[2].position;ballYCaptured=true;}
      if(ballReleaseRequested&&ball[0].stopped()&&ball[1].stopped()){ballMode=false;ballReleaseRequested=false;}
    }
    for (int i = 0; i < 4; ++i) {
      if((ballMode||serveFollowMode)&&(i==1||i==2))continue;
      if (!(enabled & (1U << i))) continue;
      const int8_t requested = direction[i];
      if (requested != axes[i].direction) {
        GPIO_TypeDef *port = i == 2 ? GPIOC : GPIOB;
        const uint32_t bit = 1UL << dirBits[i];
        port->BSRR = ((requested > 0) != inverted[i]) ? bit : bit << 16;
      }
      const int32_t stride = int32_t(1) << strideShift(i);
      if (axes[i].tick(increment[i], requested, lower[i], upper[i], stride)) {
        if(serveFollowMode&&i==serveOwner&&!serveFollowHold){
          const int8_t zDir=axes[2].direction;
          int32_t next=axes[2].position+zDir*stride; // meme pas que la raquette (strides egaux, voir startServeFollow)
          if(next<lower[2]||next>upper[2]){running=false;serveFollowMode=false;segmentFault=true;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
          axes[2].position=next;emitted[2]+=uint32_t(stride);if(physicalPulse(2,next))highMask|=1UL<<stepBits[2];
        }
        // Raquettes en 1/8 : impulsion seulement sur les positions paires (un pas 1/8 = 2 pas 1/16).
        // La position comptee reste en 1/16 ; l'ecart physique est au plus d'un pas 1/16 (0,0125 mm).
        if(physicalPulse(i,axes[i].position))highMask |= 1UL << stepBits[i];
        emitted[i] += uint32_t(stride);
      }
    }
    GPIOB->BSRR = highMask;
  }
};
StepEngine *StepEngine::owner = nullptr;
volatile uint32_t StepEngine::isrMaxUs = 0, StepEngine::isrSample = 0, StepEngine::isrSumUs = 0, StepEngine::isrSamples = 0;
