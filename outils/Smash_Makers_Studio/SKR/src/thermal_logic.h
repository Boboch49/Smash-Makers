#pragma once
#include <stdint.h>
// No temperature in degrees: DRV_STATUS bits 0=otpw, 1=ot.
struct ThermalState {
  uint8_t warm = 0, hot = 0, unavailable = 0;
  bool critical = false, communicationFault = false, cooling = false;
  uint8_t faultAxis=255;uint32_t faultStatus=0;
  uint32_t lastWarm = 0;
  void status(unsigned axis, uint32_t value, uint32_t now) {
    const uint8_t bit = 1U << axis;
    unavailable &= ~bit;
    warm = (value & 1) ? warm | bit : warm & ~bit;
    hot = (value & 2) ? hot | bit : hot & ~bit;
    if (warm || hot) { cooling = true; lastWarm = now; }
    if(value&0x3E){
      if(faultAxis==255){faultAxis=axis;faultStatus=value;}
      critical=true; // OT, short-to-ground or short-to-supply: retain before EN goes off.
    }
  }
  void missing(unsigned axis, bool persistent) {
    unavailable |= 1U << axis;
    if (persistent) communicationFault = true;
  }
  void tick(uint32_t now) {
    if (warm || hot) { cooling = true; lastWarm = now; }
    else if (cooling && !unavailable && uint32_t(now-lastWarm) >= 30000U) cooling = false;
  }
  bool warning() const { return cooling || warm || hot; }
  bool full() const { return warning() || unavailable || critical || communicationFault; }
};
struct TmcReply {
  uint8_t bytes[8] = {}; unsigned count = 0;
  static uint8_t crc(const uint8_t *data, unsigned size) {
    uint8_t result=0;
    for (unsigned i=0;i<size;++i) {
      uint8_t b=data[i];
      for (unsigned n=0;n<8;++n) {
        bool x=((result>>7)^(b&1)); result <<= 1;
        if(x) result ^= 7;
        b >>= 1;
      }
    }
    return result;
  }
  bool push(uint8_t b,uint32_t &value) {
    if(count<8) bytes[count++]=b;
    if(count<8)return false;
    bool valid=bytes[0]==5 && bytes[1]==255 && bytes[2]==0x6F && crc(bytes,7)==bytes[7];
    if(valid){value=uint32_t(bytes[3])<<24|uint32_t(bytes[4])<<16|uint32_t(bytes[5])<<8|bytes[6];count=0;return true;}
    for(unsigned i=0;i<7;++i)bytes[i]=bytes[i+1];
    count=7;return false;
  }
};
