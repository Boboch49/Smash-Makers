#pragma once
#include <stdint.h>
// Validated bench21Nov2026: Y53099steps, Ymax22000, Z13000..14000.
// General game integration retains these measured limits and requested currents.
#ifndef TRAVEL_STEPS
#define TRAVEL_STEPS 44000     // course X/Z/E0 en micro-pas (80 pas/mm : 44000 = 550 mm)
#endif
#ifndef TRAVEL_Y_STEPS
#define TRAVEL_Y_STEPS 53099   // course Y en micro-pas (663,7 mm)
#endif
namespace Mechanical {
constexpr uint16_t MAX_SPEED=30000,ACCELERATION=24000;
constexpr uint16_t AXIS_MAX_SPEED[4]={10000,22000,14000,10000};
constexpr int32_t MIN_POSITION=800,TRAVEL=TRAVEL_STEPS,CENTER=TRAVEL_STEPS/2,SEEK_LIMIT=65000;
constexpr int32_t AXIS_TRAVEL[4]={TRAVEL_STEPS,TRAVEL_Y_STEPS,TRAVEL_STEPS,TRAVEL_STEPS}; // X/Y/Z/E0; Y663.7375mm
constexpr int32_t AXIS_CENTER[4]={TRAVEL_STEPS/2,TRAVEL_Y_STEPS/2,TRAVEL_STEPS/2,TRAVEL_STEPS/2};
constexpr uint16_t DETECTION_CURRENT[4]={50,50,100,50}; // X / Y / shared Z / E0
constexpr uint16_t HOME_PERIOD_US=500,BACKOFF_PERIOD_US=2000;
inline float ballPosition(float coordinate,float extent,int32_t travel){
 float position=coordinate/extent*travel;
 return position<0?0:position>travel?travel:position;
}
}
