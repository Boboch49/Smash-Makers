#pragma once
#include <stdint.h>
// A CRC byte of zero is valid when the frame header and computed CRC match.
inline bool smashTmcFrameValid(const uint8_t frame[8],uint8_t reg,uint8_t computed){
 return frame[0]==5&&frame[1]==255&&frame[2]==reg&&frame[7]==computed;
}
