#pragma once
#include <math.h>
namespace PointCorridor {
// Conservative transverse swept envelope until score, including paddle motion.
inline bool clear(float ballZ,float paddleZ,float distanceY,float speedY,float speedZ){
 const float t=fabsf(distanceY)/fmaxf(1.f,fabsf(speedY));
 const float halfSizes=(60.f+20.f)*.5f*80.f;
 const float margin=5.f*80.f;
 const float swept=(fabsf(speedZ)+10000.f)*(t+.015f);
 return fabsf(ballZ-paddleZ)>halfSizes+margin+swept;
}
}
