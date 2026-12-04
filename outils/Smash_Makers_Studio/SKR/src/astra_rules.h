#pragma once
#include <math.h>
namespace AstraRules {
// Match scoring lives in match_rules.h (11 points, two clear, best of three).
struct Bounce { float x, y; bool heavy; };
static inline Bounce rebound(float vx,float vy,float relative,bool left,uint16_t rally) {
  relative = relative < -1 ? -1 : relative > 1 ? 1 : relative;
  const float speed = fminf(9.0f, sqrtf(vx*vx+vy*vy)*1.055f + .13f);
  const float angle = relative * 1.04f;
  return {(left?1.0f:-1.0f)*speed*cosf(angle), speed*sinf(angle), rally>=4 && speed>6.5f && !(rally&1)};
}

}
