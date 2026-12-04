#pragma once
#include <stdint.h>
struct SmashRegisterReply {
 uint8_t bytes[8]={};unsigned count=0;bool sawBadCrc=false;
 static uint8_t crc(const uint8_t*p,unsigned len){uint8_t c=0;for(unsigned j=0;j<len;++j){uint8_t b=p[j];for(unsigned k=0;k<8;++k){bool x=(c>>7)^(b&1);c<<=1;if(x)c^=7;b>>=1;}}return c;}
 bool push(uint8_t b,uint8_t reg,uint32_t&value){
  if(count<8)bytes[count++]=b;if(count<8)return false;
  if(bytes[0]==5&&bytes[1]==255&&bytes[2]==reg){
   if(crc(bytes,7)==bytes[7]){value=uint32_t(bytes[3])<<24|uint32_t(bytes[4])<<16|uint32_t(bytes[5])<<8|bytes[6];return true;}
   sawBadCrc=true;
  }
  for(unsigned j=0;j<7;++j)bytes[j]=bytes[j+1];count=7;return false;
 }
};
