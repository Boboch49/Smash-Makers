#pragma once
#include <math.h>
#include "mechanical_profile.h"
namespace MinimumBallRates {
// Maxima Y/Z = reglages du jeu (22000 / 14000 par defaut). Minima de banc inchanges : Z 13000, Y 8000.
inline void constrainDirection(float&y,float&z){
 const float ymax=float(Mechanical::AXIS_MAX_SPEED[1]),zmax=float(Mechanical::AXIS_MAX_SPEED[2]);
 const float sy=y<0?-1.f:1.f,sz=z<0?-1.f:1.f;
 float ratio=fabsf(y)>.0001f?fabsf(z/y):zmax/8000.f;
 ratio=fminf(zmax/8000.f,fmaxf(13000.f/ymax,ratio));
 float a=fminf(ymax,zmax/ratio);y=sy*a;z=sz*a*ratio;
}
}
