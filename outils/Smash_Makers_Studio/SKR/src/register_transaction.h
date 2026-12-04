#pragma once
#include "register_reply.h"
// Cooperative UART transaction. No waits, flushes or nested UI/USB servicing.
struct RegisterTransaction {
 enum State:uint8_t {Idle,Quiet,Waiting,Done,Failed};
 State state=Idle; uint8_t axis=0,reg=0; uint32_t started=0,quietSince=0,value=0;
 SmashRegisterReply reply; uint8_t rx[24]={};unsigned count=0;bool badCrc=false;
 void begin(uint8_t a,uint8_t r,uint32_t now){axis=a;reg=r;started=quietSince=now;value=0;reply=SmashRegisterReply{};count=0;badCrc=false;state=Quiet;}
 void stale(uint32_t now){if(state==Quiet)quietSince=now;}
 bool ready(uint32_t now)const{return state==Quiet&&uint32_t(now-quietSince)>=200;}
 void sent(uint32_t now){started=now;state=Waiting;}
 void receive(uint8_t b){if(state!=Waiting)return;if(count<24)rx[count++]=b;if(reply.push(b,reg,value))state=Done;else if(reply.sawBadCrc){badCrc=true;state=Failed;}}
 void tick(uint32_t now){if((state==Quiet||state==Waiting)&&uint32_t(now-started)>=12000)state=Failed;}
};
