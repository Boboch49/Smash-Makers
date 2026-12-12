#pragma once
#include "thermal_logic.h"
// FAN2 is PB15 AF5 TIM15_CH2. Do not use default analogWrite(PB15):
// its first variant mapping is TIM1_CH3N, shared with PA10 audio.
static ThermalState thermal;
static bool thermalUartReady=false, thermalExclusive=false;
static uint8_t fanPercent=100;
static void fanWrite(uint8_t percent) {
  fanPercent=percent;
  TIM15->CCR2=(TIM15->ARR+1)*percent/100;
}
static void thermalBegin() {
  __HAL_RCC_GPIOB_CLK_ENABLE();__HAL_RCC_TIM15_CLK_ENABLE();
  TIM15->CR1=0;TIM15->PSC=0;TIM15->ARR=SystemCoreClock/25000UL-1; // 25 kHz; TIM1/2/3 untouched
  TIM15->CCMR1=(6UL<<TIM_CCMR1_OC2M_Pos)|TIM_CCMR1_OC2PE;
  TIM15->CCER=TIM_CCER_CC2E;TIM15->BDTR=TIM_BDTR_MOE;
  MODIFY_REG(GPIOB->MODER,3UL<<30,2UL<<30);
  MODIFY_REG(GPIOB->AFR[1],15UL<<28,5UL<<28);GPIOB->OTYPER&=~(1UL<<15);
  fanWrite(100);TIM15->EGR=TIM_EGR_UG;TIM15->CR1=TIM_CR1_ARPE|TIM_CR1_CEN;
}
static void thermalPoll() {
  static uint32_t sent=0,lastRequest=0;
  static bool waiting=false;
  static uint8_t axis=0,misses[4]={};
  static TmcReply reply;
  const uint32_t now=millis();
  thermal.tick(now);
  fanWrite(now<1000 || thermalExclusive || thermal.full()?100:20);
  if(!thermalUartReady || thermalExclusive) {waiting=false;reply.count=0;return;}
  if(waiting) {
    uint32_t value;
    // Bound RX work even if a cable produces continuous garbage.
    for(unsigned n=0;n<24 && TMC_SERIAL.available();++n) {
      if(reply.push(TMC_SERIAL.read(),value)) {
        thermal.status(axis,value,now);misses[axis]=0;
        waiting=false;axis=(axis+1)%4;break;
      }
    }
    if(waiting && uint32_t(now-sent)>=8) {
      if(misses[axis]<3)++misses[axis];
      thermal.missing(axis,misses[axis]>=3);
      waiting=false;axis=(axis+1)%4;
    }
  }
  if(!waiting && uint32_t(now-lastRequest)>=100 && TMC_SERIAL.availableForWrite()>=4) {
    // Shared bus addresses: X=0, Y=2, Z=1, E0=3.
    const uint8_t address[4]={0,2,1,3};
    for(unsigned n=0;n<24 && TMC_SERIAL.available();++n)TMC_SERIAL.read();
    if(TMC_SERIAL.available())return;
    uint8_t request[4]={5,address[axis],0x6F,0};request[3]=TmcReply::crc(request,3);
    reply.count=0;TMC_SERIAL.write(request,4);
    waiting=true;sent=lastRequest=now;
  }
  if((thermal.critical || thermal.communicationFault) && !faultLatched) {
    faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();
    if(thermal.critical)setFaultText((thermal.faultStatus&3)?"CHAUFFE":"DRIVER",thermal.faultAxis);
    else{unsigned ax=9;for(unsigned i=0;i<4;++i)if(thermal.unavailable&(1U<<i)){ax=i;break;}setFaultText("UART",ax);}
  }
  fanWrite(thermalExclusive || thermal.full()?100:(now<1000?100:20));
}
// Transfer ownership from the asynchronous thermal monitor before a synchronous
// TMC test/homing transaction. No motor movement is performed here.
static bool tmcExclusiveEnter(){
 thermalExclusive=true;thermalPoll(); // Cancel pending parser state.
 TMC_SERIAL.flush();delay(4);         // Let a previously transmitted reply finish.
 for(unsigned n=0;n<64&&TMC_SERIAL.available();++n)TMC_SERIAL.read();
 return !TMC_SERIAL.available();
}
static void thermalDisplayTick() {
#if ENABLE_DISPLAY
  static uint32_t last=0,start=0;static bool previous=false;
  bool alert=thermal.critical||thermal.communicationFault||(!faultLatched&&thermal.warning());
  thermalOwnsDisplay=alert;
  if(!alert){
    if(previous){scoreNeedsUpdate=true;demoTextShown=false;}
    previous=false;return;
  }
  uint32_t now=millis();
  if(!previous){start=now;last=now-40;}previous=true;
  if(uint32_t(now-last)<40)return;last=now;
  const char *text=thermal.critical?"SECU CHAUFFE ARRET":thermal.communicationFault?"SECU TMC UART":"SECU CHAUFFE";
  int width=mxTextWidth(text),x=MATRIX_W-int((uint32_t(now-start)/80U)%(MATRIX_W+width+8));
  thermalDrawing=true;scrolling=false;mxRainbow=false;flashUntil=0;
  mxClear();mxText(text,x,matrix.Color(255,0,0));mxPush();thermalDrawing=false;
#endif
}
