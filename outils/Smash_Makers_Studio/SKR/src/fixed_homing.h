#pragma once
#include "mechanical_profile.h"
#include "driver_diagnostics.h"
static bool loadCalibration(){paddleTravel[0]=paddleTravel[1]=Mechanical::TRAVEL;BALL_RANGE_X_STEPS=Mechanical::AXIS_TRAVEL[1];BALL_RANGE_Y_STEPS=Mechanical::AXIS_TRAVEL[2];calibrationLoaded=true;return true;}
static uint8_t calibrationFaultAxis=255;static uint32_t calibrationFaultStatus=0;static bool calibrationFaultStatusValid=true;
namespace validated_home {
static bool& fault=faultLatched;
static volatile bool timerRun=false,timerStop=false;static volatile uint32_t heartbeat=0;
static void stopPulseTimer();
struct Axis{const char*name;uint8_t step,dir,en;bool inverted;TMC2209Stepper*driver;};
static const Axis paddleAxes[2]={{"X/J1",PB13,PB12,PB14,true,&driverX},{"E0/J2",PB3,PB4,PD1,false,&driverE0}};
static const Axis ballAxes[2]={{"Y/BALLE",PB10,PB2,PB11,false,&driverY},{"Z/PONT_DOUBLE",PB0,PC5,PB1,true,&driverZ}};
static Axis axes[4]={paddleAxes[0],paddleAxes[1],ballAxes[0],ballAxes[1]};
static unsigned axisCount=2;
static bool fullSequence=false;
static uint32_t transferSteps[4]={};static bool transferTowardMin=false;
static uint16_t axisCurrent(const Axis&a){return a.driver==&driverZ?1200:600;}

static void disableAll(){stopPulseTimer();digitalWrite(X_ENABLE_PIN,HIGH);digitalWrite(Y_ENABLE_PIN,HIGH);digitalWrite(Z_ENABLE_PIN,HIGH);digitalWrite(E0_ENABLE_PIN,HIGH);}
static unsigned axisIndex(const Axis&a){return a.driver==&driverX?0:a.driver==&driverY?1:a.driver==&driverZ?2:3;}
static uint8_t activeHomePhase=255;
static uint32_t communicationErrors[4]={};
static void communicationFail(const Axis&a,const char*reg){
 fault=true;referenceValid=false;paused=true;calibrationFaultAxis=axisIndex(a);calibrationFaultStatusValid=false;
 ++communicationErrors[calibrationFaultAxis];disableAll();
 Serial.print("ARRET COMM_CRC AXE=");Serial.print(a.name);Serial.print(" REG=");Serial.print(reg);Serial.print(" PHASE=");Serial.print(activeHomePhase);Serial.print(" ERREURS=");Serial.println(communicationErrors[calibrationFaultAxis]);
 Serial.println("DONNEE REJETEE - AUCUN CONTACT VALIDE - AUCUNE REPRISE AUTOMATIQUE");dispPrint("CRC UART");
}
static void fail(const Axis&a,uint32_t status,const char*reason){fault=true;referenceValid=false;paused=true;disableAll();calibrationFaultStatusValid=true;calibrationFaultStatus=status;calibrationFaultAxis=a.driver==&driverX?0:a.driver==&driverY?1:a.driver==&driverZ?2:3;Serial.print(a.name);Serial.print(" DRV_STATUS=0x");Serial.println(status,HEX);Serial.print("ARRET HOME: ");Serial.println(reason);dispPrint("HOME ECHEC");}
static bool statusOK(const Axis&a){uint32_t status=a.driver->DRV_STATUS();if(a.driver->CRCerror){communicationFail(a,"DRV_STATUS");return false;}thermal.status(a.driver==&driverX?0:a.driver==&driverY?1:a.driver==&driverZ?2:3,status,millis());if(status&bench::DRIVER_FAULT_MASK){fail(a,status,bench::driverFaultDescription(status));return false;}return !fault;}
static void failRead(const Axis&a,const char*reason){uint32_t status=a.driver->DRV_STATUS();if(a.driver->CRCerror){communicationFail(a,"DRV_STATUS_DIAG");return;}fail(a,status,(status&bench::DRIVER_FAULT_MASK)?bench::driverFaultDescription(status):reason);}
static void service(){modeButtonTick();}
static bool waitChecked(const Axis&a,uint32_t ms){uint32_t start=millis(),last=start;while(uint32_t(millis()-start)<ms&&!fault){service();delay(1);if(uint32_t(millis()-last)>=20){last=millis();if(!statusOK(a))return false;}}return !fault;}
static HardwareTimer& pulseTimer=stepEngine.homingTimer();
static volatile uint32_t timerSteps[4]={},lastEdge[4]={},minEdge[4]={},maxEdge[4]={};
static volatile uint32_t timerLimit[4]={800,800};static volatile uint8_t activeMask=(1U<<axisCount)-1;
#ifndef HOMING_MIN_RATE
#define HOMING_MIN_RATE 3000
#endif
static_assert(HOMING_MIN_RATE==2000||HOMING_MIN_RATE==3000||HOMING_MIN_RATE==4000,"Validated scheduler choices only");
static uint32_t due[4]={},clockTicks=0,highMask=0,periodRemainder[4]={};
static uint16_t homingPeriodUs=500,homeMinRate=HOMING_MIN_RATE;
static bool minSeekPhase=false;
static void pulseTick(){
 GPIOB->BSRR=highMask<<16;highMask=0;
 if(!timerRun)return;
 if(fault||digitalRead(PC2)==LOW||uint32_t(millis()-heartbeat)>50){timerStop=true;timerRun=false;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1);GPIOD->BSRR=1UL<<1;return;}
 ++clockTicks;
 for(unsigned j=0;j<axisCount;++j){if(!(activeMask&(1U<<j))||timerSteps[j]>=timerLimit[j]||clockTicks<due[j])continue;
  uint32_t now=micros();if(timerSteps[j]){uint32_t dt=now-lastEdge[j];if(dt<minEdge[j])minEdge[j]=dt;if(dt>maxEdge[j])maxEdge[j]=dt;}lastEdge[j]=now;
  ++timerSteps[j];highMask|=1UL<<(axes[j].step==PB13?13:axes[j].step==PB3?3:axes[j].step==PB10?10:0);
  unsigned next=timerSteps[j]+1;unsigned rate=minSeekPhase?homeMinRate:(activeHomePhase==4?10000:2000);
  unsigned rampUs=next<128?(128-next)*8:0;
  unsigned units=50000+rampUs*(rate/20);unsigned ticks=units/rate;
  periodRemainder[j]+=units%rate;if(periodRemainder[j]>=rate){++ticks;periodRemainder[j]-=rate;}due[j]=clockTicks+ticks;
 }
 GPIOB->BSRR=highMask;
}
static void stopPulseTimer(){timerRun=false;pulseTimer.pause();GPIOB->BSRR=((1UL<<13)|(1UL<<3)|(1UL<<10)|(1UL<<0))<<16;}

struct SeekState{unsigned count=0,sum=0,drops=0,last=0;uint16_t minimum=65535,base=0,threshold=0,lastSg=0;bool armed=false,contact=false;uint32_t hit=0;};
static SeekState seek[4];
static bool timerPhase(unsigned phase){
 activeHomePhase=phase;
 stopPulseTimer();clockTicks=0;highMask=0;timerStop=false;minSeekPhase=phase==1;homingPeriodUs=phase==1?1000000/homeMinRate:500;for(unsigned j=0;j<axisCount;++j)timerLimit[j]=phase==0?(homeMinRate>=3000?800:480):(phase==1?(axes[j].driver==&driverY?56000:44800):(phase==2?160:transferSteps[j]));activeMask=(1U<<axisCount)-1;
 for(unsigned j=0;j<axisCount;++j){timerSteps[j]=0;lastEdge[j]=0;minEdge[j]=0xFFFFFFFF;maxEdge[j]=0;due[j]=76;periodRemainder[j]=0;if(phase==1)seek[j]=SeekState{};digitalWrite(axes[j].dir,(phase==1||((phase==3&&transferTowardMin)||(phase==4&&(j==0||j==3))))==axes[j].inverted?HIGH:LOW);}
 delayMicroseconds(5);pulseTimer.setOverflow(50'000,HERTZ_FORMAT);pulseTimer.attachInterrupt(pulseTick);pulseTimer.setInterruptPriority(1,0);
 const uint32_t phaseStarted=millis();heartbeat=millis();timerRun=true;pulseTimer.resume();unsigned lastCheck[4]={};
 while(true){heartbeat=millis();service();if(fault||timerStop)break;
  if(uint32_t(millis()-phaseStarted)>120000){failRead(axes[0],"DELAI PHASE TIMER DEPASSE");break;}
  bool complete=true;
  for(unsigned j=0;j<axisCount;++j){const auto&a=axes[j];auto&v=seek[j];uint32_t count=timerSteps[j];
   if(phase==1&&v.contact)continue;
   if(count>=timerLimit[j]){if(phase==1){failRead(a,"CONTACT TIMER ABSENT AVANT LIMITE AXE");}continue;}
   complete=false;if(count-lastCheck[j]<32)continue;lastCheck[j]=count;heartbeat=millis();
   if(!statusOK(a))break;
   if(phase==3||phase==4){uint16_t sg=a.driver->SG_RESULT();if(a.driver->CRCerror){communicationFail(a,"SG_RESULT_TRANSFERT");break;}v.drops=sg<=12?v.drops+1:0;if(v.drops>=3){failRead(a,"BLOCAGE TRANSFERT");break;}}
   if(phase==1){uint32_t first=timerSteps[j];uint16_t sg=a.driver->SG_RESULT();if(a.driver->CRCerror){communicationFail(a,"SG_RESULT_CONTACT");break;}v.lastSg=sg;
    if(!v.armed&&first>=160){v.sum+=sg;++v.count;v.minimum=sg<v.minimum?sg:v.minimum;
     if(v.count==6){v.base=v.sum/v.count;if(v.base<120||v.minimum<100){failRead(a,"APPRENTISSAGE TIMER INSUFFISANT");break;}v.threshold=v.base*78/100;v.armed=true;}
    }else if(v.armed){v.drops=sg<=v.threshold?v.drops+1:0;
     if(v.drops>=4){activeMask&=~(1U<<j);delayMicroseconds(40);v.hit=timerSteps[j];v.contact=true;digitalWrite(a.en,HIGH);}
    }
   }
   service();if(fault||timerStop)break;
  }
  if(fault||timerStop||complete)break;delayMicroseconds(20);
 }
 if(!fault&&!timerStop)delayMicroseconds(40);stopPulseTimer();
 if(timerStop){fault=true;disableAll();Serial.println("ARRET TIMER PC2 OU BOUCLE >50 MS");}
 for(unsigned j=0;j<axisCount;++j){Serial.print(axes[j].name);Serial.print(" PHASE=");Serial.print(phase);Serial.print(" PAS=");Serial.print(timerSteps[j]);Serial.print(" INTERVALLE_MIN_US=");Serial.print(minEdge[j]);Serial.print(" INTERVALLE_MAX_US=");Serial.println(maxEdge[j]);
  if(phase==1){auto&v=seek[j];Serial.print(axes[j].name);Serial.print(" BASE_SG=");Serial.print(v.base);Serial.print(" MIN_APPRENTISSAGE=");Serial.print(v.minimum);Serial.print(" SEUIL=");Serial.print(v.threshold);Serial.print(" CONTACT=");Serial.print(v.contact);Serial.print(" PAS_CONTACT=");Serial.print(v.hit);Serial.print(" SG_FINAL=");Serial.println(v.lastSg);}}
 return !fault;
}
static bool pairTest(){
 for(unsigned axisN=0;axisN<axisCount;++axisN){const auto&a=axes[axisN];if(!statusOK(a))return false;digitalWrite(a.en,HIGH);auto&d=*a.driver;d.en_spreadCycle(false);d.pwm_autoscale(true);d.pwm_autograd(true);d.TPWMTHRS(0);d.TCOOLTHRS(0xFFFFF);d.SGTHRS(25);d.rms_current(axisCurrent(a),1.0f);digitalWrite(a.en,LOW);}
 for(unsigned j=0;j<axisCount;++j)if(!waitChecked(axes[j],300))return false;
 Serial.print("V34 Z1200 HOME DEGAGEMENT MAX MM=");Serial.println(homeMinRate>=3000?10:6);if(!timerPhase(0))return false;
 for(unsigned j=0;j<axisCount;++j)if(!waitChecked(axes[j],150))return false;
 Serial.println("V34 Z1200 HOME TIM2 ETAPE 2 CONTACT MIN LIMITE PAR AXE");if(!timerPhase(1))return false;
 for(unsigned axisN=0;axisN<axisCount;++axisN){const auto&a=axes[axisN];if(!statusOK(a))return false;digitalWrite(a.en,LOW);}
 for(unsigned j=0;j<axisCount;++j)if(!waitChecked(axes[j],150))return false;
 Serial.println("V34 Z1200 HOME TIM2 ETAPE 3 DEGAGEMENT MAX 2 MM");if(!timerPhase(2))return false;
 if(!fullSequence)disableAll();Serial.println("PAIRE MIN ET DEGAGEMENT TERMINES");return true;
}

static bool fullTest(){
 fullSequence=true;axisCount=2;axes[0]=paddleAxes[0];axes[1]=paddleAxes[1];
 Serial.print("ORIGINE MIN CIBLE_PAS_S=");Serial.println(homeMinRate);
 Serial.println("FULL 1 RAQUETTES MIN ENSEMBLE");if(!pairTest())return false;
 Serial.println("FULL 2 RAQUETTES MAX UTILE 540 MM (MARGE 10 MM)");
 transferTowardMin=false;transferSteps[0]=transferSteps[1]=43200-160;
 if(!timerPhase(3))return false;
 axes[0]=ballAxes[0];axes[1]=ballAxes[1];
 Serial.println("FULL 3 Y Z MIN ENSEMBLE - SEUILS EXPERIMENTAUX");if(!pairTest())return false;
 Serial.println("FULL 4 CENTRAGE X Y Z E0 ENSEMBLE A10000 PAS/S");
 axes[0]=paddleAxes[0];axes[1]=ballAxes[0];axes[2]=ballAxes[1];axes[3]=paddleAxes[1];axisCount=4;
 transferSteps[0]=21200;transferSteps[1]=26549-160;transferSteps[2]=22000-160;transferSteps[3]=21200;
 bool centred=timerPhase(4);axisCount=2;if(!centred)return false;
 stopPulseTimer();Serial.println("HOME TERMINE - X E0 Z 275 MM Y 331.8625 MM");return true;
}

} // namespace validated_home
static bool runCalibration(bool){
 if(calibrationRunning||faultLatched||!allDriversReadyForMotion())return false;
 stopIsArmed=true;resetGameUart();motionStopAndSync();bool oldPause=paused;paused=true;referenceValid=false;
 calibrationRunning=thermalExclusive=true;fanWrite(100);
 if(!tmcExclusiveEnter()){faultLatched=true;calibrationRunning=thermalExclusive=false;stopAllDrivers();Serial.println("HOME REFUSE BUS TMC NON CALME");return false;}
 loadCalibration();
 calibrationFaultAxis=255;calibrationFaultStatus=0;calibrationFaultStatusValid=true;homingStopHook=validated_home::stopPulseTimer;
 bool ok=validated_home::fullTest();validated_home::stopPulseTimer();homingStopHook=nullptr;
 calibrationRunning=thermalExclusive=false;
 if(!ok||faultLatched){referenceValid=false;paused=true;stopAllDrivers();return false;}
 currentPosJ1=targetPosJ1=Mechanical::AXIS_CENTER[0];currentBallXSteps=Mechanical::AXIS_CENTER[1];currentBallYSteps=Mechanical::AXIS_CENTER[2];currentPosJ2=targetPosJ2=Mechanical::AXIS_CENTER[3];
 if(appMode==APP_SMASH&&!applyGameCurrents()){paused=true;referenceValid=false;return false;}
 referenceValid=true;paused=oldPause;waitingServe=true;dispPrint("HOME OK");return true;
}
void performHoming(){homingSucceeded=homingEnabled()&&runCalibration(false);}
