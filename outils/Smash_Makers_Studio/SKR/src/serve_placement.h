#pragma once
#include <stdint.h>
#include <math.h>
namespace ServePlacement {
struct Target {int32_t x,z;};
inline Target target(uint8_t server,int32_t paddle,int32_t paddleTravel,int32_t xTravel,int32_t zTravel,int32_t xInset,int32_t zInset){
  int32_t z=paddleTravel>0?int32_t((int64_t(paddle)*zTravel+paddleTravel/2)/paddleTravel):zTravel/2;
  z=z<zInset?zInset:z>zTravel-zInset?zTravel-zInset:z;
  return {server==2?xTravel-xInset:xInset,z};
}
inline bool ready(Target goal,int32_t x,int32_t z,int32_t paddle,int32_t paddleTarget,float paddleVelocity,float vx,float vz){
  return fabsf(float(goal.x-x))<=2&&fabsf(float(goal.z-z))<=2&&fabsf(float(paddleTarget-paddle))<=2&&fabsf(paddleVelocity)<10&&fabsf(vx)<10&&fabsf(vz)<10;
}
inline bool pressed(uint8_t server,bool one,bool two){return server==2?two:one;}
}
