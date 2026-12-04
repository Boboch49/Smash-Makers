#pragma once
#include <Arduino.h>
#include <HardwareTimer.h>
#include "motion_profile.h"
#include "segment_line.h"
#include "mechanical_profile.h"

// TIM2 réservé aux impulsions. TIM1 reste aux LED, TIM3/4 aux usages existants.
class StepEngine {
public:
  static constexpr uint32_t frequency = 64000;
  static_assert(2U*Mechanical::MAX_SPEED<=frequency,"STEP needs one low tick between pulses");
  Motion::PulseAxis axes[4];
  volatile uint32_t emitted[4] = {};
  volatile bool stopRequested = false;
  volatile uint8_t context=0;
  bool begun = false;
  Motion::SegmentLine segment;
  uint8_t nextBallImpact=0;
  volatile bool serveFollowMode=false;uint8_t serveOwner=0;
  void stopServeFollow(){const uint32_t key=__get_PRIMASK();__disable_irq();serveFollowMode=false;__set_PRIMASK(key);}
  bool startServeFollow(uint8_t player){
    if(player!=1&&player!=2)return false;
    uint8_t axis=player==2?3:0;
    const uint32_t key=__get_PRIMASK();__disable_irq();
    int32_t offset=axes[2].position-axes[axis].position;
    bool ok=!segment.active&&(enabled&(1U<<axis))&&(enabled&4)&&offset>=-2&&offset<=2;
    if(ok){segmentMode=false;serveOwner=axis;serveFollowMode=true;axes[axis].phase=0;}
    __set_PRIMASK(key);return ok;
  }
  volatile bool segmentMode=false,segmentFault=false;
  bool segmentBusy()const{return segment.active;}
  void cancelSegment(){const uint32_t key=__get_PRIMASK();__disable_irq();segment.cancel();segmentMode=false;nextBallImpact=0;__set_PRIMASK(key);}
  void advanceSegment(float dt){segment.advanceRate(dt);}
  bool startSegment(int32_t tx,int32_t ty,float speed,float acceleration){
    if(tx<lower[1]||tx>upper[1]||ty<lower[2]||ty>upper[2])return false;
    int32_t x=axes[1].position,y=axes[2].position;
    // V29 arcade test: constant vector speed through the whole leg, including junctions.
    float cruise=fminf(speed,26076.81f);
    const float dx=float(tx-x),dz=float(ty-y),length=sqrtf(dx*dx+dz*dz);
    if(fabsf(dx)>.0001f)cruise=fminf(cruise,22000.f*length/fabsf(dx));
    if(fabsf(dz)>.0001f)cruise=fminf(cruise,14000.f*length/fabsf(dz));
    Motion::SegmentLine planned;if(!planned.begin(x,y,tx,ty,cruise,cruise,cruise,acceleration))return false;
    const uint32_t key=__get_PRIMASK();__disable_irq();
    segment=planned;segmentMode=true;serveFollowMode=false;
    for(unsigned j=0;j<2;++j){unsigned i=j+1;int8_t requested=segment.sign[j];GPIO_TypeDef* port=i==2?GPIOC:GPIOB;uint32_t bit=1UL<<dirBits[i];port->BSRR=((requested>0)!=inverted[i])?bit:bit<<16;axes[i].direction=requested;axes[i].phase=0;}
    segmentDirectionDelay=true;__set_PRIMASK(key);return true;
  }
  HardwareTimer& homingTimer(){return timer;}
  void begin(const int32_t positions[4], const int32_t lows[4], const int32_t highs[4], uint8_t mask) {
    { // Restore TIM2 ownership after the homing timer borrowed it.
      owner = this;
      timer.pause(); timer.setOverflow(frequency, HERTZ_FORMAT);
      timer.attachInterrupt(interrupt); timer.setInterruptPriority(1, 0);
      begun = true;
    }
    const uint32_t key = __get_PRIMASK(); __disable_irq();
    running = false;serveFollowMode=false;segment.cancel();segmentMode=false;nextBallImpact=0;segmentFault=false;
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
    running = false;serveFollowMode=false;segment.cancel();segmentMode=false;nextBallImpact=0;
    for (auto &rate : increment) rate = 0;
    __set_PRIMASK(key);
  }
  void publish(const float rates[4]) {
    uint32_t magnitudes[4]; int8_t signs[4];
    for (int i = 0; i < 4; ++i) {
      const float speed = fminf(Mechanical::AXIS_MAX_SPEED[i], fabsf(rates[i]));
      magnitudes[i] = (uint32_t)(speed * (4294967296.0f / frequency));
      signs[i] = rates[i] > 0 ? 1 : rates[i] < 0 ? -1 : 0;
    }
    const uint32_t key = __get_PRIMASK(); __disable_irq();
    for (int i = 0; i < 4; ++i) { increment[i] = magnitudes[i]; direction[i] = signs[i]; }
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
  bool segmentDirectionDelay=false;
  const uint8_t stepBits[4] = {13, 10, 0, 3}; // X/Y/Z/E0, tous sur GPIOB
  const uint8_t dirBits[4] = {12, 2, 5, 4};
  const bool inverted[4] = {INVERT_X_DIR, INVERT_Y_DIR, INVERT_Z_DIR, INVERT_E0_DIR};
  static void interrupt() { if (owner) owner->tick(); }
  void tick() {
    GPIOB->BSRR = highMask << 16; // largeur STEP de 25 µs
    highMask = 0;
    if(aiStopRequested){running=false;stopRequested=true;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
    if (!running) return;
    // Dedicated user-requested bench: no command-age timeout. STOP and bounds remain.
    if(serveFollowMode){
      int8_t requested=direction[serveOwner];
      if(requested!=axes[2].direction){const uint32_t bit=1UL<<dirBits[2];GPIOC->BSRR=((requested>0)!=inverted[2])?bit:bit<<16;axes[2].direction=requested;}
    }
    if(segmentMode){
      uint8_t mask=0;if(segmentDirectionDelay)segmentDirectionDelay=false;else mask=segment.tick();
      bool invalid=false;
      for(unsigned j=0;j<2;++j)if(mask&(1U<<j)){unsigned i=j+1;int32_t next=axes[i].position+segment.sign[j];if(!(enabled&(1U<<i))||next<lower[i]||next>upper[i])invalid=true;}
      if(invalid){segment.cancel();segmentFault=true;running=false;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
      for(unsigned j=0;j<2;++j)if(mask&(1U<<j)){unsigned i=j+1;axes[i].position+=segment.sign[j];++emitted[i];highMask|=1UL<<stepBits[i];}
    }
    for (int i = 0; i < 4; ++i) {
      if((segmentMode||serveFollowMode)&&(i==1||i==2))continue;
      if (!(enabled & (1U << i))) continue;
      const int8_t requested = direction[i];
      if (requested != axes[i].direction) {
        GPIO_TypeDef *port = i == 2 ? GPIOC : GPIOB;
        const uint32_t bit = 1UL << dirBits[i];
        port->BSRR = ((requested > 0) != inverted[i]) ? bit : bit << 16;
      }
      if (axes[i].tick(increment[i], requested, lower[i], upper[i])) {
        if(serveFollowMode&&i==serveOwner){
          int32_t next=axes[2].position+requested;
          if(next<lower[2]||next>upper[2]){running=false;serveFollowMode=false;segmentFault=true;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
          axes[2].position=next;++emitted[2];highMask|=1UL<<stepBits[2];
        }
        highMask |= 1UL << stepBits[i]; ++emitted[i];
      }
    }
    GPIOB->BSRR = highMask;
  }
};
StepEngine *StepEngine::owner = nullptr;
