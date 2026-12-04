#pragma once
#include <math.h>
namespace MinimumBallRates {
inline void constrainDirection(float&y,float&z){
 const float sy=y<0?-1.f:1.f,sz=z<0?-1.f:1.f;
 float ratio=fabsf(y)>.0001f?fabsf(z/y):14000.f/8000.f;
 ratio=fminf(14000.f/8000.f,fmaxf(13000.f/22000.f,ratio));
 float a=fminf(22000.f,14000.f/ratio);y=sy*a;z=sz*a*ratio;
}
}
