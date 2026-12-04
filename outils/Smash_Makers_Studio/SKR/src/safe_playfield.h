#pragma once
#include <math.h>
namespace SafePlay {
constexpr float stepsPerMm=80, paddleMm=60,ballMm=20,clearanceMm=5,paddleFaceMm=30;
constexpr float trajectoryStepsPerSecond=26076.81f;
constexpr float startSpeedMm=trajectoryStepsPerSecond/stepsPerMm,maxSpeedMm=startSpeedMm;
constexpr float paddleSpeedSteps=10000;
constexpr int paddleInsetSteps=int((paddleMm*.5f+clearanceMm)*stepsPerMm);
inline float reboundInset(){return 10.f;}
inline float xInset(){return 0.f;} // physical stop placement already includes clearance
inline float yInset(){return ballMm*.5f+clearanceMm;}
inline float fold(float value,float low,float high){float span=high-low;float t=fmodf(value-low,2*span);if(t<0)t+=2*span;return low+(t<=span?t:2*span-t);}
struct Bounce{float x,y;bool heavy;};
inline Bounce rebound(float vx,float vy,float relative,bool left,unsigned rally,float widthMm,float heightMm,float width,float height){
 float mmx=vx/0.015f*widthMm/width,mmy=vy/0.015f*heightMm/height;
 float speed=maxSpeedMm;relative=fmaxf(-1,fminf(1,relative));float angle=relative*1.04f;
 if(fabsf(angle)<.22f)angle=(vy>=0?1.f:-1.f)*.22f;
 return {(left?1.f:-1.f)*speed*cosf(angle)*width/widthMm*.015f,speed*sinf(angle)*height/heightMm*.015f,rally>=4&&speed>100&&!(rally&1)};
}
}
