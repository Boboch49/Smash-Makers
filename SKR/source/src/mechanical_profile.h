#pragma once
#include <stdint.h>
// Validated bench21Nov2026: Y53099steps, Ymax22000, Z13000..14000.
// General game integration retains these measured limits and requested currents.
namespace Mechanical {
constexpr uint16_t MAX_SPEED=30000,ACCELERATION=24000;
constexpr uint16_t AXIS_MAX_SPEED[4]={10000,22000,14000,10000};
constexpr int32_t MIN_POSITION=800,TRAVEL=44000,CENTER=22000,SEEK_LIMIT=65000;
constexpr int32_t AXIS_TRAVEL[4]={44000,53099,44000,44000}; // X/Y/Z/E0; Y663.7375mm
constexpr int32_t AXIS_CENTER[4]={22000,26549,22000,22000};
constexpr uint16_t DETECTION_CURRENT[4]={50,50,100,50}; // X / Y / shared Z / E0
constexpr uint16_t HOME_PERIOD_US=500,BACKOFF_PERIOD_US=2000;
inline float ballPosition(float coordinate,float extent,int32_t travel){
 float position=coordinate/extent*travel;
 return position<0?0:position>travel?travel:position;
}
}
