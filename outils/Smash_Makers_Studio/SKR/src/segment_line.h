#pragma once
#include <stdint.h>
#include <math.h>

// One scalar profile and one DDA clock for both Cartesian ball axes.
// Tick performs integer arithmetic only; configure/rate changes are protected
// by the StepEngine interrupt lock.
namespace Motion {
struct SegmentLine {
  volatile bool active=false;
  volatile uint32_t completed=0,increment=0;
  uint32_t length=0,delta[2]={},error[2]={},phase=0;
  int8_t sign[2]={};
  float ratio=1,speed=0,maximum=0,ending=0,accel=0;
  void cancel(){active=false;increment=0;speed=0;}
  bool begin(int32_t x,int32_t y,int32_t tx,int32_t ty,float maxNorm,float startNorm,float endNorm,float acceleration){
    cancel();completed=0;phase=0;
    int32_t d[2]={tx-x,ty-y};
    for(unsigned i=0;i<2;++i){sign[i]=d[i]>0?1:d[i]<0?-1:0;delta[i]=d[i]<0?uint32_t(-d[i]):uint32_t(d[i]);error[i]=0;}
    length=delta[0]>delta[1]?delta[0]:delta[1];
    if(!length||maxNorm<=0||acceleration<=0)return false;
    ratio=float(length)/sqrtf(float(delta[0])*delta[0]+float(delta[1])*delta[1]);
    maximum=maxNorm*ratio;speed=fminf(startNorm,maxNorm)*ratio;ending=fminf(endNorm,maxNorm)*ratio;accel=acceleration*ratio;
    active=true;setIncrement();return true;
  }
  void setIncrement(){increment=uint32_t(speed*(4294967296.0f/64000.f));}
  void advanceRate(float dt){
    if(!active)return;
    // Short trapezoid ending at a nonzero junction speed, not an alignment wait.
    float remaining=float(length-completed);
    float allowed=sqrtf(ending*ending+2*accel*remaining);
    speed=fminf(maximum,fminf(speed+accel*fminf(dt,.020f),allowed));setIncrement();
  }
  uint8_t tick(){
    if(!active)return 0;
    uint32_t previous=phase;phase+=increment;if(phase>=previous)return 0;
    uint8_t mask=0;
    for(unsigned i=0;i<2;++i){error[i]+=delta[i];if(error[i]>=length){error[i]-=length;mask|=1U<<i;}}
    if(++completed>=length){active=false;increment=0;}
    return mask;
  }
  float normSpeed()const{return active?speed/ratio:0;}
};
}
