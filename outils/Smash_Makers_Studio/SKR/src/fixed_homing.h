#pragma once
#include "mechanical_profile.h"
#include "driver_diagnostics.h"
static bool loadCalibration(){paddleTravel[0]=Mechanical::AXIS_TRAVEL[0];paddleTravel[1]=Mechanical::AXIS_TRAVEL[3];BALL_RANGE_X_STEPS=Mechanical::AXIS_TRAVEL[1];BALL_RANGE_Y_STEPS=Mechanical::AXIS_TRAVEL[2];calibrationLoaded=true;return true;}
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
 Serial.println("DONNEE REJETEE - AUCUN CONTACT VALIDE - AUCUNE REPRISE AUTOMATIQUE");setFaultText("UART",calibrationFaultAxis);
}
static void fail(const Axis&a,uint32_t status,const char*reason){fault=true;referenceValid=false;paused=true;disableAll();calibrationFaultStatusValid=true;calibrationFaultStatus=status;calibrationFaultAxis=a.driver==&driverX?0:a.driver==&driverY?1:a.driver==&driverZ?2:3;Serial.print(a.name);Serial.print(" DRV_STATUS=0x");Serial.println(status,HEX);Serial.print("ARRET HOME: ");Serial.println(reason);setFaultText((status&bench::DRIVER_FAULT_MASK)?"DRIVER":"ORIGINE",calibrationFaultAxis);}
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
#ifdef SPEED_TEST_APP
// Test de vitesse (firmware skr_speed uniquement) : table de rampe precalculee hors interruption.
// speedRamp[i] = vitesse (pas/s) apres 16*i pas d'acceleration ; la meme table sert a freiner.
static constexpr unsigned SPEED_RAMP_LEN=2048;
static uint16_t speedRamp[SPEED_RAMP_LEN];static unsigned speedRampUsed=1;
static inline unsigned speedTestRate(uint32_t done,uint32_t limit){
 uint32_t left=limit>done?limit-done:0;uint32_t a=done>>4,d=left>>4;
 if(a>=speedRampUsed)a=speedRampUsed-1;if(d>=speedRampUsed)d=speedRampUsed-1;
 unsigned r=speedRamp[a]<speedRamp[d]?speedRamp[a]:speedRamp[d];return r?r:500;
}
#define SPEED_DIR_MIN(p) ||(p)==7
#else
#define SPEED_DIR_MIN(p)
#endif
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
#ifdef SPEED_TEST_APP
  if(activeHomePhase>=6){rate=speedTestRate(next,timerLimit[j]);rampUs=0;}
#endif
  unsigned units=50000+rampUs*(rate/20);unsigned ticks=units/rate;
  periodRemainder[j]+=units%rate;if(periodRemainder[j]>=rate){++ticks;periodRemainder[j]-=rate;}due[j]=clockTicks+ticks;
 }
 GPIOB->BSRR=highMask;
}
static void stopPulseTimer(){timerRun=false;pulseTimer.pause();GPIOB->BSRR=((1UL<<13)|(1UL<<3)|(1UL<<10)|(1UL<<0))<<16;}

// Seuil de contact StallGuard par axe (prises d'origine et tests) : contact quand SG_RESULT reste
// sous ce pourcentage de la valeur apprise en roulant. Plus haut = contact detecte plus tot (utile si la
// transmission est souple), trop haut = faux contacts en route. Reglable depuis le Studio.
#ifndef SG_CONTACT_PCT_X
#define SG_CONTACT_PCT_X 78
#endif
#ifndef SG_CONTACT_PCT_Y
#define SG_CONTACT_PCT_Y 84  // valide au banc : contacts serres (dispersion faible)
#endif
#ifndef SG_CONTACT_PCT_Z
#define SG_CONTACT_PCT_Z 78
#endif
#ifndef SG_CONTACT_PCT_E0
#define SG_CONTACT_PCT_E0 78
#endif
static_assert(SG_CONTACT_PCT_X>=60&&SG_CONTACT_PCT_X<=92&&SG_CONTACT_PCT_Y>=60&&SG_CONTACT_PCT_Y<=92&&
              SG_CONTACT_PCT_Z>=60&&SG_CONTACT_PCT_Z<=92&&SG_CONTACT_PCT_E0>=60&&SG_CONTACT_PCT_E0<=92,"Seuil contact StallGuard : 60..92 %");
static constexpr uint8_t SG_CONTACT_PCT[4]={SG_CONTACT_PCT_X,SG_CONTACT_PCT_Y,SG_CONTACT_PCT_Z,SG_CONTACT_PCT_E0};
struct SeekState{unsigned count=0,sum=0,drops=0,last=0;uint16_t minimum=65535,base=0,threshold=0,lastSg=0;bool armed=false,contact=false;uint32_t hit=0;};
static SeekState seek[4];
static bool timerPhase(unsigned phase){
 activeHomePhase=phase;
 stopPulseTimer();clockTicks=0;highMask=0;timerStop=false;minSeekPhase=phase==1||phase==5;homingPeriodUs=(phase==1||phase==5)?1000000/homeMinRate:500;for(unsigned j=0;j<axisCount;++j)timerLimit[j]=phase==0?(homeMinRate>=3000?800:480):((phase==1||phase==5)?56000:(phase==2?160:transferSteps[j]));activeMask=(1U<<axisCount)-1;
 for(unsigned j=0;j<axisCount;++j){timerSteps[j]=0;lastEdge[j]=0;minEdge[j]=0xFFFFFFFF;maxEdge[j]=0;due[j]=76;periodRemainder[j]=0;if(phase==1||phase==5)seek[j]=SeekState{};digitalWrite(axes[j].dir,(phase==1 SPEED_DIR_MIN(phase)||((phase==3&&transferTowardMin)||(phase==4&&(j==0||j==3))))==axes[j].inverted?HIGH:LOW);}
 delayMicroseconds(5);pulseTimer.setOverflow(50'000,HERTZ_FORMAT);pulseTimer.attachInterrupt(pulseTick);pulseTimer.setInterruptPriority(1,0);
 const uint32_t phaseStarted=millis();heartbeat=millis();timerRun=true;pulseTimer.resume();unsigned lastCheck[4]={};
 while(true){heartbeat=millis();service();if(fault||timerStop)break;
  if(uint32_t(millis()-phaseStarted)>120000){failRead(axes[0],"DELAI PHASE TIMER DEPASSE");break;}
  bool complete=true;
  for(unsigned j=0;j<axisCount;++j){const auto&a=axes[j];auto&v=seek[j];uint32_t count=timerSteps[j];
   if((phase==1||phase==5)&&v.contact)continue;
   if(count>=timerLimit[j]){if(phase==1||phase==5){failRead(a,"CONTACT TIMER ABSENT AVANT LIMITE AXE");}continue;}
   complete=false;if(count-lastCheck[j]<32)continue;lastCheck[j]=count;heartbeat=millis();
   if(!statusOK(a))break;
   if(phase==3||phase==4){uint16_t sg=a.driver->SG_RESULT();if(a.driver->CRCerror){communicationFail(a,"SG_RESULT_TRANSFERT");break;}v.drops=sg<=12?v.drops+1:0;if(v.drops>=3){failRead(a,"BLOCAGE TRANSFERT");break;}}
   if(phase==1||phase==5){uint32_t first=timerSteps[j];uint16_t sg=a.driver->SG_RESULT();if(a.driver->CRCerror){communicationFail(a,"SG_RESULT_CONTACT");break;}v.lastSg=sg;
    if(!v.armed&&first>=160){v.sum+=sg;++v.count;v.minimum=sg<v.minimum?sg:v.minimum;
     if(v.count==6){v.base=v.sum/v.count;if(v.base<120||v.minimum<100){failRead(a,"APPRENTISSAGE TIMER INSUFFISANT");break;}v.threshold=v.base*SG_CONTACT_PCT[axisIndex(a)]/100;v.armed=true;}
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
  if(phase==1||phase==5){auto&v=seek[j];Serial.print(axes[j].name);Serial.print(" BASE_SG=");Serial.print(v.base);Serial.print(" MIN_APPRENTISSAGE=");Serial.print(v.minimum);Serial.print(" SEUIL=");Serial.print(v.threshold);Serial.print(" (");Serial.print(SG_CONTACT_PCT[axisIndex(axes[j])]);Serial.print("%)");Serial.print(" CONTACT=");Serial.print(v.contact);Serial.print(" PAS_CONTACT=");Serial.print(v.hit);Serial.print(" SG_FINAL=");Serial.println(v.lastSg);}}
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
 // Courses et centres = valeurs mesurees (Studio, TRAVEL_*_STEPS). Avant : 43200 / 21200 / 26549 / 22000 ecrits en
 // dur pour des courses de 550 mm : avec les courses mesurees (577 / 667 / 573 / 576 mm), les axes etaient
 // centres a 275 mm alors que le firmware les croyait au centre reel -> balle decalee de 11 a 14 mm par rapport
 // aux raquettes, au service comme a la frappe.
 const int32_t maxX=Mechanical::AXIS_TRAVEL[0]-800,maxE0=Mechanical::AXIS_TRAVEL[3]-800; // 10 mm avant la butee haute
 static_assert(Mechanical::AXIS_CENTER[0]<Mechanical::AXIS_TRAVEL[0]-800&&Mechanical::AXIS_CENTER[3]<Mechanical::AXIS_TRAVEL[3]-800,"Centre raquette au-dela du maximum utile");
 Serial.print("FULL 2 RAQUETTES MAX UTILE (MARGE 10 MM) X MM=");Serial.print(maxX/80.0f,2);Serial.print(" E0 MM=");Serial.println(maxE0/80.0f,2);
 transferTowardMin=false;transferSteps[0]=uint32_t(maxX-160);transferSteps[1]=uint32_t(maxE0-160);
 if(!timerPhase(3))return false;
 axes[0]=ballAxes[0];axes[1]=ballAxes[1];
 Serial.println("FULL 3 Y Z MIN ENSEMBLE - SEUILS EXPERIMENTAUX");if(!pairTest())return false;
 Serial.println("FULL 4 CENTRAGE X Y Z E0 ENSEMBLE A10000 PAS/S");
 axes[0]=paddleAxes[0];axes[1]=ballAxes[0];axes[2]=ballAxes[1];axes[3]=paddleAxes[1];axisCount=4;
 transferSteps[0]=uint32_t(maxX-Mechanical::AXIS_CENTER[0]);transferSteps[1]=uint32_t(Mechanical::AXIS_CENTER[1]-160);
 transferSteps[2]=uint32_t(Mechanical::AXIS_CENTER[2]-160);transferSteps[3]=uint32_t(maxE0-Mechanical::AXIS_CENTER[3]);
 bool centred=timerPhase(4);axisCount=2;if(!centred)return false;
 stopPulseTimer();Serial.print("HOME TERMINE - CENTRES MM X=");Serial.print(Mechanical::AXIS_CENTER[0]/80.0f,2);Serial.print(" Y=");Serial.print(Mechanical::AXIS_CENTER[1]/80.0f,2);
 Serial.print(" Z=");Serial.print(Mechanical::AXIS_CENTER[2]/80.0f,2);Serial.print(" E0=");Serial.println(Mechanical::AXIS_CENTER[3]/80.0f,2);return true;
}

// Mesure la longueur physique reelle d'un axe isole : recherche de la butee basse (phase 1,
// StallGuard, identique au homing normal) puis, sans repositionnement, recherche de la butee
// haute dans l'autre sens (phase 5, meme algorithme d'apprentissage/seuil). Le nombre de pas de
// la phase 5 est alors la distance reelle entre les deux butees de cet axe. N'ecrit rien en jeu :
// un HOME normal reste necessaire ensuite avant de reprendre une partie.
static int32_t measuredTravel[4]={-1,-1,-1,-1};
// Pre-positionnement de securite mecanique avant de mesurer un axe isole : la balle (Y) et le
// pont (Z) partagent la meme structure que les raquettes (X/E0), donc mesurer un axe en laissant
// l'autre n'importe ou peut forcer des pieces mecaniques l'une contre l'autre. Ces deux fonctions
// laissent l'axe prepare sous tension (maintien de position) une fois terminees.
static bool prepSeekMin(const Axis&a){
 axisCount=1;axes[0]=a;
 if(!statusOK(a))return false;
 digitalWrite(a.en,HIGH);auto&d=*a.driver;d.en_spreadCycle(false);d.pwm_autoscale(true);d.pwm_autograd(true);d.TPWMTHRS(0);d.TCOOLTHRS(0xFFFFF);d.SGTHRS(25);d.rms_current(axisCurrent(a),1.0f);digitalWrite(a.en,LOW);
 if(!waitChecked(a,300))return false;
 if(!timerPhase(0))return false;
 if(!waitChecked(a,150))return false;
 if(!timerPhase(1))return false;
 digitalWrite(a.en,LOW);
 if(!waitChecked(a,150))return false;
 return true;
}
static bool prepCenter(const Axis&a,int32_t centerSteps){
 if(!prepSeekMin(a))return false;
 if(!timerPhase(2))return false;
 if(!waitChecked(a,150))return false;
 transferTowardMin=false;transferSteps[0]=centerSteps-160;
 if(!timerPhase(3))return false;
 if(!waitChecked(a,150))return false;
 return true;
}
// Preparation securisee avant une mesure ou un test d'axe isole. Depuis que les butees Y sont reculees, la
// balle peut aller DERRIERE la ligne des raquettes quand Y cherche une butee : il faut que les raquettes
// soient hors de son couloir. Ordre (comme le HOME normal) : raquettes X / E0 au centre, puis pont Z en
// butee basse (couloir de la balle loin des raquettes), puis Y et Z selon l'axe a mesurer.
static bool prepSafe(unsigned axisN,const char*tag){
 Serial.print(tag);Serial.println(" : RAQUETTES AU CENTRE PUIS PONT (Z) EN BUTEE BASSE");
 if(axisN!=0&&!prepCenter(paddleAxes[0],Mechanical::AXIS_CENTER[0]))return false;
 if(axisN!=3&&!prepCenter(paddleAxes[1],Mechanical::AXIS_CENTER[3]))return false;
 if(axisN==0&&!prepCenter(paddleAxes[1],Mechanical::AXIS_CENTER[3]))return false;
 if(axisN==3&&!prepCenter(paddleAxes[0],Mechanical::AXIS_CENTER[0]))return false;
 if(!prepSeekMin(ballAxes[1]))return false;                       // Z en bas : couloir de la balle degage
 if(axisN==1)return true;                                          // mesure de Y : tout est pret
 Serial.print(tag);Serial.println(" : CENTRAGE DE LA BALLE (Y)");
 if(!prepCenter(ballAxes[0],Mechanical::AXIS_CENTER[1]))return false;
 if(axisN==2)return true;                                          // mesure de Z : balle au centre en Y
 Serial.print(tag);Serial.println(" : CENTRAGE DU PONT (Z)");
 return prepCenter(ballAxes[1],Mechanical::AXIS_CENTER[2]);        // mesure d'une raquette : balle au centre
}
static bool measureAxisTravel(unsigned axisN){
 if(axisN>3)return false;
 fullSequence=false;
 if(!prepSafe(axisN,"MESURE"))return false;
 axisCount=1;
 axes[0]=axisN==0?paddleAxes[0]:axisN==1?ballAxes[0]:axisN==2?ballAxes[1]:paddleAxes[1];
 const Axis&a=axes[0];
 if(!statusOK(a))return false;
 digitalWrite(a.en,HIGH);auto&d=*a.driver;d.en_spreadCycle(false);d.pwm_autoscale(true);d.pwm_autograd(true);d.TPWMTHRS(0);d.TCOOLTHRS(0xFFFFF);d.SGTHRS(25);d.rms_current(axisCurrent(a),1.0f);digitalWrite(a.en,LOW);
 if(!waitChecked(a,300))return false;
 Serial.print("MESURE AXE=");Serial.print(a.name);Serial.print(" DEGAGEMENT MAX MM=");Serial.println(homeMinRate>=3000?10:6);
 if(!timerPhase(0))return false;
 if(!waitChecked(a,150))return false;
 Serial.println("MESURE : RECHERCHE BUTEE BASSE (MIN)");
 if(!timerPhase(1))return false;
 digitalWrite(a.en,LOW);
 if(!waitChecked(a,150))return false;
 Serial.println("MESURE : RECHERCHE BUTEE HAUTE (MAX)");
 if(!timerPhase(5))return false;
 const int32_t travel=int32_t(seek[0].hit);
 measuredTravel[axisN]=travel;
 disableAll();
 Serial.print("MESURE RESULTAT AXE=");Serial.print(a.name);Serial.print(" PAS=");Serial.print(travel);Serial.print(" MM=");Serial.println(travel/80.0f,2);
 return true;
}

#ifdef SPEED_TEST_APP
static bool speedBuildRamp(uint32_t vmax,uint32_t accel,float v0=1000.0f){
unsigned i=0;
 for(;i<SPEED_RAMP_LEN;++i){float v=sqrtf(v0*v0+2.0f*float(accel)*16.0f*float(i));if(v>=float(vmax)){speedRamp[i]=uint16_t(vmax);++i;break;}speedRamp[i]=uint16_t(v);}
 speedRampUsed=i;return speedRamp[i-1]>=vmax;
}
static void speedPrepAxis(const Axis&a,uint16_t mA){
 auto&d=*a.driver;digitalWrite(a.en,HIGH);d.en_spreadCycle(a.driver==&driverZ&&FORCE_Z_SPREADCYCLE);d.pwm_autoscale(true);d.pwm_autograd(true);d.TPWMTHRS(0);d.TCOOLTHRS(0xFFFFF);d.SGTHRS(25);d.rms_current(mA,1.0f);digitalWrite(a.en,LOW);
}
// Pas perdus = (contact butee MIN apres le test) - (contact de reference avant le test), meme approche.
// ms = micro-pas pendant les allers-retours (16, 8 ou 4). vmax, accel et stroke restent exprimes en pas 1/16
// (80 pas/mm) pour comparer directement ; les prises d'origine et le controle restent en 1/16 (seuils StallGuard).
// spread = SpreadCycle pendant les allers-retours (plus de couple a haute vitesse, mais pas de StallGuard).
// testMa = courant pendant les allers-retours (0 = courant de jeu de l'axe), pour essayer plus de couple.
static bool speedTestAxis(unsigned axisN,uint32_t vmax,uint32_t accel,uint32_t stroke,unsigned cycles,unsigned ms=16,bool spread=false,uint16_t testMa=0){
 if(axisN>3)return false;
 if(ms!=16&&ms!=8&&ms!=4)return false;
 const uint32_t div=16/ms;
 fullSequence=false;
 if(!prepSafe(axisN,"VT"))return false;
 axisCount=1;
 axes[0]=axisN==0?paddleAxes[0]:axisN==1?ballAxes[0]:axisN==2?ballAxes[1]:paddleAxes[1];
 const Axis&a=axes[0];
 const uint16_t homeMa=axisCurrent(a);
 const uint16_t gameMa=axisN==0?GAME_CURRENT_X_MA:axisN==1?GAME_CURRENT_Y_MA:axisN==2?GAME_CURRENT_Z_MA:GAME_CURRENT_E0_MA;
 if(!statusOK(a))return false;
 speedPrepAxis(a,homeMa);if(!waitChecked(a,300))return false;
 const uint32_t clear=800;
 Serial.println("VT : RECHERCHE BUTEE BASSE");
 if(!timerPhase(0)||!waitChecked(a,150)||!timerPhase(1))return false;
 digitalWrite(a.en,LOW);if(!waitChecked(a,150))return false;
 transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
 // Trois contacts de reference (+2 apres le test) : un contact isole peut arriver 150 a 200 pas trop tard
 // (vu : 1105 et 1140 au lieu de ~920) ; la mediane des 5 l'ecarte.
 int32_t refHit[3]={0,0,0};
 for(int k=0;k<3;++k){
  Serial.print("VT : CONTACT DE REFERENCE ");Serial.print(k+1);Serial.println("/3");
  if(!timerPhase(1))return false;refHit[k]=int32_t(seek[0].hit);
  digitalWrite(a.en,LOW);if(!waitChecked(a,150))return false;
  transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
 }
 
 speedRampUsed=1;speedBuildRamp(vmax/div,accel/div,1000.0f/div);
 const uint16_t runMa=testMa?testMa:gameMa;
 speedPrepAxis(a,runMa);a.driver->microsteps(ms);if(spread)a.driver->en_spreadCycle(true);if(!waitChecked(a,150))return false;
 Serial.print("VT : ALLERS-RETOURS COURANT_MA=");Serial.print(runMa);Serial.print(testMa?" (TEST)":" (JEU)");Serial.print(" MICROPAS=1/");Serial.print(ms);Serial.print(spread?" HACHEUR=SPREADCYCLE":" HACHEUR=STEALTHCHOP");
 Serial.print(" PAS_MOTEUR_S=");Serial.println(vmax/div);
 uint32_t best=0xFFFFFFFF;
 for(unsigned c=0;c<cycles;++c){
  transferSteps[0]=stroke/div;
  if(!timerPhase(6))return false;if(minEdge[0]<best)best=minEdge[0];
  if(!waitChecked(a,80))return false;
  if(!timerPhase(7))return false;if(minEdge[0]<best)best=minEdge[0];
  if(!waitChecked(a,80))return false;
  Serial.print("VT CYCLE ");Serial.print(c+1);Serial.print("/");Serial.println(cycles);
 }
 a.driver->microsteps(16);speedPrepAxis(a,homeMa);if(!waitChecked(a,150))return false;
 // Degagement de 800 pas AVANT le controle : si des pas ont ete perdus, la raquette peut etre collee a la
 // butee basse, et le controle echouait ("APPRENTISSAGE TIMER INSUFFISANT") au lieu de mesurer la perte.
 Serial.println("VT : DEGAGEMENT AVANT CONTROLE");
 transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
 Serial.println("VT : CONTROLE APRES TEST (mesure de la perte)");
 if(!timerPhase(1))return false;int32_t afterHit[3]={int32_t(seek[0].hit)-int32_t(clear),0,0};
 for(int k=1;k<3;++k){
  digitalWrite(a.en,LOW);if(!waitChecked(a,150))return false;
  transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
  Serial.print("VT : REFERENCE APRES TEST ");Serial.print(k);Serial.println("/2");
  if(!timerPhase(1))return false;afterHit[k]=int32_t(seek[0].hit);
 }
 // SEUL le 1er controle mesure la position apres le test : les suivants repartent d'un contact frais et
 // sont donc de nouvelles REFERENCES. Reference = mediane des 5 contacts de reference (3 avant + 2 apres).
 const int32_t after=afterHit[0];
 int32_t pool[5]={refHit[0],refHit[1],refHit[2],afterHit[1],afterHit[2]};
 for(int i=1;i<5;++i){int32_t v=pool[i];int j=i-1;while(j>=0&&pool[j]>v){pool[j+1]=pool[j];--j;}pool[j+1]=v;}
 const int32_t ref=pool[2];
 disableAll();
 // Vitesse de crete reellement commandee (milieu de course, rampe triangulaire si la course est courte).
 // L'ancien calcul 1/plus_petit_intervalle etait fausse par la gigue de micros() (ex. 26 us -> 38461).
 const uint32_t reached=speedTestRate(stroke/div/2,stroke/div)*div;
 const uint32_t jitterRate=best&&best!=0xFFFFFFFF?1000000UL*div/best:0;
 Serial.print("VT RESULTAT AXE=");Serial.print(a.name);Serial.print(" CIBLE_PAS_S=");Serial.print(vmax);
 Serial.print(" ATTEINT_PAS_S=");Serial.print(reached);Serial.print(" REF=");Serial.print(ref);Serial.print(" APRES=");Serial.print(after);
 Serial.print(" COURANT_MA=");Serial.print(runMa);Serial.print(" MICROPAS=");Serial.print(ms);Serial.print(spread?" HACHEUR=SPREADCYCLE":" HACHEUR=STEALTHCHOP");Serial.print(" PAS_PERDUS=");Serial.print(after-ref);Serial.print(" (");Serial.print((after-ref)/80.0f,2);Serial.print(" mm) PIC_INSTANTANE_PAS_S=");Serial.println(jitterRate);
 Serial.print("VT DISPERSION REF=");Serial.print(refHit[0]);Serial.print("/");Serial.print(refHit[1]);Serial.print("/");Serial.print(refHit[2]);
 Serial.print("/");Serial.print(afterHit[1]);Serial.print("/");Serial.print(afterHit[2]);Serial.print(" (mediane ");Serial.print(ref);
 Serial.print(") CONTROLE=");Serial.println(afterHit[0]);
 // Verdict comme le test rebonds : ecart au contact de reference le plus proche (le contact StallGuard du Z
 // tombe sur deux valeurs, ~920 et ~1080 : comparer a la mediane peut annoncer ~160 pas perdus a tort).
 int32_t nearV=pool[0];for(int i=1;i<5;++i)if(abs(after-pool[i])<abs(after-nearV))nearV=pool[i];
 const int32_t nearGap=after-nearV;
 Serial.print("VT ECART_PROCHE=");Serial.print(nearGap);Serial.print(" (");Serial.print(nearGap/80.0f,2);Serial.print(" mm, contact de reference ");Serial.print(nearV);
 Serial.println(abs(nearGap)<64?") VERDICT=OK":") VERDICT=A_REFAIRE");
 Serial.println("VT NOTE : verdict sur ECART_PROCHE : |ecart| < 64 = OK. PAS_PERDUS (mediane) peut sauter de ~160-260 pas car le contact de butee a deux positions possibles.");
 return true;
}
#endif
#ifdef BOUNCE_TEST_APP
// ============================================================================
// Test REBONDS ARRONDIS (firmware skr_rebond uniquement, le jeu n'est pas modifie).
// Principe repris du projet de Mark Polak (table d arcade motorisee) : chaque axe de la balle suit SON PROPRE profil
// de vitesse, comme au banc VT. Y fait des allers-retours entre deux "lignes de raquette", Z entre deux "bords".
// Aucun axe ne change de sens d'un coup : il freine a son acceleration jusqu'a 0 puis repart dans l'autre
// sens -> la balle dessine des coins arrondis, plus aucun saut de vitesse. Pas perdus mesures sur Y et Z
// comme VT (contact butee MIN avant / apres, mediane de 5 references).
// ============================================================================
static bool bounceFirstContact(const Axis&a){
 axisCount=1;axes[0]=a;
 if(!statusOK(a))return false;
 speedPrepAxis(a,axisCurrent(a));if(!waitChecked(a,300))return false;
 if(!timerPhase(0)||!waitChecked(a,150)||!timerPhase(1))return false;
 digitalWrite(a.en,LOW);return waitChecked(a,150);
}
// Axe pose sur sa butee MIN (contact) : 3 contacts de reference, termine a contact+800.
static bool bounceRefs(const Axis&a,int32_t ref[3]){
 axisCount=1;axes[0]=a;const uint32_t clear=800;
 transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
 for(int k=0;k<3;++k){
  Serial.print("VR : ");Serial.print(a.name);Serial.print(" CONTACT DE REFERENCE ");Serial.print(k+1);Serial.println("/3");
  if(!timerPhase(1))return false;ref[k]=int32_t(seek[0].hit);
  digitalWrite(a.en,LOW);if(!waitChecked(a,150))return false;
  transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
 }
 return true;
}
// Axe a contact+800+T (au centre) : retour de T vers MIN puis controle (1 mesure) + 2 nouvelles references.
// Termine pose sur la butee MIN (contact), axe sous tension.
static bool bounceAfter(const Axis&a,int32_t back,int32_t&after,int32_t extra[2]){
 axisCount=1;axes[0]=a;const uint32_t clear=800;
 if(back>0){transferTowardMin=true;transferSteps[0]=uint32_t(back);if(!timerPhase(3)||!waitChecked(a,150))return false;}
 Serial.print("VR : ");Serial.print(a.name);Serial.println(" CONTROLE APRES TEST (mesure de la perte)");
 if(!timerPhase(1))return false;after=int32_t(seek[0].hit);
 for(int k=0;k<2;++k){
  digitalWrite(a.en,LOW);if(!waitChecked(a,150))return false;
  transferTowardMin=false;transferSteps[0]=clear;if(!timerPhase(3)||!waitChecked(a,150))return false;
  Serial.print("VR : ");Serial.print(a.name);Serial.print(" REFERENCE APRES TEST ");Serial.print(k+1);Serial.println("/2");
  if(!timerPhase(1))return false;extra[k]=int32_t(seek[0].hit);
 }
 digitalWrite(a.en,LOW);return waitChecked(a,150);
}
static int32_t bounceMedian(const int32_t ref[3],const int32_t extra[2]){
 int32_t p[5]={ref[0],ref[1],ref[2],extra[0],extra[1]};
 for(int i=1;i<5;++i){int32_t v=p[i];int j=i-1;while(j>=0&&p[j]>v){p[j+1]=p[j];--j;}p[j+1]=v;}
 return p[2];
}
// Profil d'un axe : vitesse signee v, sens vise dir. Freine quand la distance restante devient egale a la
// distance d'arret v^2/(2a) (+ marge d'un pas de calcul), puis repart dans l'autre sens a la meme acceleration.
struct BounceAxis{float v=0,vmax=0,acc=0;int8_t dir=1;int32_t lo=0,hi=0,minSeen=0,maxSeen=0;uint32_t bounces=0;
 void step(float pos,float dt,bool run){
  const float stop=v*v/(2.f*acc)+fabsf(v)*dt*2.f;
  if(run){
   if(dir>0&&pos+stop>=float(hi)){dir=-1;++bounces;}
   else if(dir<0&&pos-stop<=float(lo)){dir=1;++bounces;}
  }
  const float target=run?float(dir)*vmax:0.f;const float dv=acc*dt;
  if(v<target)v=fminf(target,v+dv);else v=fmaxf(target,v-dv);
 }
 // Retour au point de depart (0) en trapeze : vitesse limitee par la distance d'arret.
 bool home(float pos,float dt,float vret){
  const float e=-pos;
  if(fabsf(e)<=2.f&&fabsf(v)<=acc*dt*2.f){v=0;return true;}
  float want=fminf(vret,sqrtf(2.f*acc*fmaxf(fabsf(e)-1.f,0.f)));want=e>0?want:-want;
  const float dv=acc*dt;if(v<want)v=fminf(want,v+dv);else v=fmaxf(want,v-dv);return false;
 }
};
static bool bounceSetGame(const Axis&a,uint16_t mA){
 speedPrepAxis(a,mA);a.driver->microsteps(8);a.driver->en_spreadCycle(true);
 const uint16_t back=a.driver->microsteps();
 if(a.driver->CRCerror||back!=8){Serial.print("ARRET VR MICROPAS AXE ");Serial.print(a.name);Serial.print(" LU=");Serial.println(back);fault=true;disableAll();return false;}
 return waitChecked(a,150);
}
static bool bounceTest(uint32_t vY,uint32_t vZ,uint32_t aY,uint32_t aZ,int32_t courseY,int32_t courseZ,uint32_t seconds,uint16_t maY,uint16_t maZ){
 fullSequence=false;
 const Axis&axY=ballAxes[0];const Axis&axZ=ballAxes[1];
 const int32_t centerY=Mechanical::AXIS_CENTER[1],centerZ=Mechanical::AXIS_CENTER[2];
 const int32_t TY=centerY-800,TZ=centerZ-800;
 // 1. Z (pont) en butee basse, puis Y : contact + 3 references (Y mesure avec Z en bas, comme VT Y).
 if(!prepSafe(1,"VR"))return false;                    // raquettes au centre, pont (Z) en butee basse
 Serial.println("VR : Y BUTEE BASSE PUIS REFERENCES");
 if(!bounceFirstContact(axY))return false;
 int32_t refY[3]={0,0,0},refZ[3]={0,0,0};
 if(!bounceRefs(axY,refY))return false;
 Serial.println("VR : Y AU CENTRE");
 axisCount=1;axes[0]=axY;transferTowardMin=false;transferSteps[0]=uint32_t(TY);if(!timerPhase(3)||!waitChecked(axY,150))return false;
 // 2. Z : references avec Y au centre (comme VT Z), puis Z au centre.
 axisCount=1;axes[0]=axZ;digitalWrite(axZ.en,LOW);if(!waitChecked(axZ,150))return false;
 if(!bounceRefs(axZ,refZ))return false;
 Serial.println("VR : Z AU CENTRE");
 transferTowardMin=false;transferSteps[0]=uint32_t(TZ);if(!timerPhase(3)||!waitChecked(axZ,150))return false;
 stopPulseTimer();
 // 3. Rebonds arrondis : Y et Z en 1/8 SpreadCycle (mode du jeu), profils independants.
 const uint16_t runY=maY?maY:GAME_CURRENT_Y_MA,runZ=maZ?maZ:GAME_CURRENT_Z_MA;
 digitalWrite(axY.en,LOW);digitalWrite(axZ.en,LOW);
 if(!bounceSetGame(axY,runY)||!bounceSetGame(axZ,runZ))return false;
 BounceAxis by,bz;by.vmax=float(vY);by.acc=float(aY);by.lo=-courseY/2;by.hi=courseY/2;
 bz.vmax=float(vZ);bz.acc=float(aZ);bz.lo=-courseZ/2;bz.hi=courseZ/2;
 const int32_t lows[4]={0,-(courseY/2+2000),-(courseZ/2+2000),0},highs[4]={0,courseY/2+2000,courseZ/2+2000,0},start[4]={0,0,0,0};
 const bool wasBegun=stepEngine.begun;
 stepEngine.halfStepMask=0b0110;stepEngine.begin(start,lows,highs,0b0110);
 Serial.print("VR : REBONDS ARRONDIS Y=");Serial.print(vY);Serial.print(" pas/s ");Serial.print(aY);Serial.print(" pas/s2 COURANT_MA=");Serial.print(runY);
 Serial.print(" | Z=");Serial.print(vZ);Serial.print(" pas/s ");Serial.print(aZ);Serial.print(" pas/s2 COURANT_MA=");Serial.print(runZ);Serial.print(" | 1/8 SPREADCYCLE | MOTEUR DE PAS ");Serial.print(StepEngine::frequency/1000);Serial.println(StepEngine::NATIVE8?" kHz COMPTAGE DIRECT 1/8":" kHz");
 Serial.print("VR : ARRONDI Y=");Serial.print(float(vY)*vY/(2.f*aY)/80.f,1);Serial.print(" mm (");Serial.print(2000.f*vY/aY,0);Serial.print(" ms) ARRONDI Z=");
 Serial.print(float(vZ)*vZ/(2.f*aZ)/80.f,1);Serial.print(" mm (");Serial.print(2000.f*vZ/aZ,0);Serial.println(" ms)");
 uint32_t t0=millis(),last=micros(),lastLog=millis(),lastStatus=millis();uint8_t phase=0;bool ok=true;uint8_t statusAxis=0;
 const float vret=fminf(16000.f,fmaxf(float(vY),float(vZ)));
 while(true){
  heartbeat=millis();service();
  if(fault||aiStopRequested||digitalRead(PC2)==LOW){Serial.println("ARRET VR : STOP PC2 OU DEFAUT");ok=false;break;}
  const uint32_t now=micros();const float dt=float(now-last)*1e-6f;if(dt<0.0004f){continue;}last=now;
  int32_t pos[4];uint32_t cnt[4];stepEngine.snapshot(pos,cnt);
  if(stepEngine.segmentFault){Serial.println("ARRET VR : LIMITE DE SECURITE ATTEINTE");ok=false;break;}
  if(pos[1]<by.minSeen)by.minSeen=pos[1];if(pos[1]>by.maxSeen)by.maxSeen=pos[1];
  if(pos[2]<bz.minSeen)bz.minSeen=pos[2];if(pos[2]>bz.maxSeen)bz.maxSeen=pos[2];
  const float d=fminf(dt,0.02f);
  if(phase==0&&uint32_t(millis()-t0)>=seconds*1000UL)phase=1;
  if(phase<=1){by.step(float(pos[1]),d,phase==0);bz.step(float(pos[2]),d,phase==0);if(phase==1&&by.v==0&&bz.v==0)phase=2;}
  else{const bool hy=by.home(float(pos[1]),d,vret),hz=bz.home(float(pos[2]),d,vret);if(hy&&hz){const float z0[4]={0,0,0,0};stepEngine.publish(z0);break;}}
  const float rates[4]={0,by.v,bz.v,0};stepEngine.publish(rates);
  if(uint32_t(millis()-t0)>seconds*1000UL+60000UL){Serial.println("ARRET VR : RETOUR AU CENTRE TROP LONG");ok=false;break;}
  if(uint32_t(millis()-lastStatus)>=50){lastStatus=millis();const Axis&s=statusAxis?axZ:axY;statusAxis^=1;if(!statusOK(s)){ok=false;break;}}
  if(uint32_t(millis()-lastLog)>=1000&&Serial.availableForWrite()>=100){lastLog=millis();char b[100];
   snprintf(b,sizeof b,"VR T=%lus Y=%ld Z=%ld VY=%d VZ=%d REBONDS Y=%lu Z=%lu\r\n",(unsigned long)((millis()-t0)/1000),(long)pos[1],(long)pos[2],int(by.v),int(bz.v),(unsigned long)by.bounces,(unsigned long)bz.bounces);Serial.write(b);}
 }
 const float zr[4]={0,0,0,0};stepEngine.publish(zr);delay(20);
 int32_t fin[4];uint32_t fc[4];stepEngine.snapshot(fin,fc);
 stepEngine.halt();stepEngine.halfStepMask=0;stopPulseTimer();stepEngine.begun=wasBegun;
 if(!ok){fault=true;disableAll();return false;}
 Serial.print("VR : FIN DES REBONDS. REBONDS Y=");Serial.print(by.bounces);Serial.print(" Z=");Serial.print(bz.bounces);
 Serial.print(" | Y MIN/MAX=");Serial.print(by.minSeen);Serial.print("/");Serial.print(by.maxSeen);Serial.print(" (limites ");Serial.print(by.lo);Serial.print("/");Serial.print(by.hi);
 Serial.print(") Z MIN/MAX=");Serial.print(bz.minSeen);Serial.print("/");Serial.print(bz.maxSeen);Serial.print(" (limites ");Serial.print(bz.lo);Serial.print("/");Serial.print(bz.hi);
 Serial.print(") ECART FINAL Y=");Serial.print(fin[1]);Serial.print(" Z=");Serial.println(fin[2]);
 // 4. Retour en 1/16 StealthChop (StallGuard) et mesure : Z d'abord (Y au centre), puis Y (Z en butee basse).
 axY.driver->microsteps(16);axZ.driver->microsteps(16);
 speedPrepAxis(axY,axisCurrent(axY));speedPrepAxis(axZ,axisCurrent(axZ));
 if(!waitChecked(axY,150)||!waitChecked(axZ,150))return false;
 int32_t afterY=0,afterZ=0,extraY[2]={0,0},extraZ[2]={0,0};
 if(!bounceAfter(axZ,TZ+fin[2],afterZ,extraZ))return false;
 if(!bounceAfter(axY,TY+fin[1],afterY,extraY))return false;
 disableAll();
 const int32_t medY=bounceMedian(refY,extraY),medZ=bounceMedian(refZ,extraZ);
 // Le contact StallGuard tombe sur 2 positions (~260 pas d'ecart, vu le 10/12 : 807 ou ~1070 sur Y) :
 // ecart au contact de reference LE PLUS PROCHE = mesure robuste (une vraie perte sort de toutes les references).
 auto nearest=[](int32_t c,const int32_t r[3],const int32_t e[2]){int32_t best=c-r[0];const int32_t all[5]={r[0],r[1],r[2],e[0],e[1]};
  for(int k=1;k<5;++k){const int32_t d=c-all[k];if((d<0?-d:d)<(best<0?-best:best))best=d;}return best;};
 const int32_t nearY=nearest(afterY,refY,extraY),nearZ=nearest(afterZ,refZ,extraZ);
 Serial.print("VR RESULTAT Y_PAS_PERDUS=");Serial.print(afterY-medY);Serial.print(" (");Serial.print((afterY-medY)/80.0f,2);
 Serial.print(" mm) Z_PAS_PERDUS=");Serial.print(afterZ-medZ);Serial.print(" (");Serial.print((afterZ-medZ)/80.0f,2);
 Serial.print(" mm) REBONDS_Y=");Serial.print(by.bounces);Serial.print(" REBONDS_Z=");Serial.print(bz.bounces);
 Serial.print(" VY=");Serial.print(vY);Serial.print(" VZ=");Serial.print(vZ);Serial.print(" AY=");Serial.print(aY);Serial.print(" AZ=");Serial.print(aZ);
 Serial.print(" Y_ECART_PROCHE=");Serial.print(nearY);Serial.print(" Z_ECART_PROCHE=");Serial.println(nearZ);
 Serial.print("VR DISPERSION Y=");for(int k=0;k<3;++k){Serial.print(refY[k]);Serial.print("/");}Serial.print(extraY[0]);Serial.print("/");Serial.print(extraY[1]);Serial.print(" CONTROLE=");Serial.print(afterY);
 Serial.print(" | Z=");for(int k=0;k<3;++k){Serial.print(refZ[k]);Serial.print("/");}Serial.print(extraZ[0]);Serial.print("/");Serial.print(extraZ[1]);Serial.print(" CONTROLE=");Serial.println(afterZ);
 Serial.println("VR NOTE : verdict sur ECART_PROCHE (ecart au contact de reference le plus proche) : |ecart| < 64 = OK par axe. PAS_PERDUS (mediane) peut sauter de ~260 car le contact StallGuard tombe sur 2 positions.");
 return true;
}
#endif

} // namespace validated_home
static bool runCalibration(bool){
 if(calibrationRunning||faultLatched||!allDriversReadyForMotion())return false;
 stopIsArmed=true;resetGameUart();motionStopAndSync();bool oldPause=paused;paused=true;referenceValid=false;
 calibrationRunning=thermalExclusive=true;fanWrite(100);
 if(!tmcExclusiveEnter()){faultLatched=true;calibrationRunning=thermalExclusive=false;stopAllDrivers();setFaultText("BUS TMC",9);Serial.println("HOME REFUSE BUS TMC NON CALME");return false;}
 loadCalibration();
 calibrationFaultAxis=255;calibrationFaultStatus=0;calibrationFaultStatusValid=true;homingStopHook=validated_home::stopPulseTimer;
 if(!setGameDrivers(false)){faultLatched=true;calibrationRunning=thermalExclusive=false;homingStopHook=nullptr;stopAllDrivers();return false;}
 bool ok=validated_home::fullTest();validated_home::stopPulseTimer();homingStopHook=nullptr;
 calibrationRunning=thermalExclusive=false;
 if(!ok||faultLatched){referenceValid=false;paused=true;stopAllDrivers();return false;}
 currentPosJ1=targetPosJ1=Mechanical::AXIS_CENTER[0];currentBallXSteps=Mechanical::AXIS_CENTER[1];currentBallYSteps=Mechanical::AXIS_CENTER[2];currentPosJ2=targetPosJ2=Mechanical::AXIS_CENTER[3];
 if(appMode==APP_SMASH&&!applyGameCurrents()){paused=true;referenceValid=false;return false;}
 referenceValid=true;paused=oldPause;waitingServe=true;dispPrint("HOME OK");return true;
}
void performHoming(){homingSucceeded=homingEnabled()&&runCalibration(false);}
static bool runAxisMeasure(unsigned axisN){
 if(calibrationRunning||faultLatched||!allDriversReadyForMotion())return false;
 stopIsArmed=true;resetGameUart();motionStopAndSync();paused=true;referenceValid=false;
 calibrationRunning=thermalExclusive=true;fanWrite(100);
 if(!tmcExclusiveEnter()){faultLatched=true;calibrationRunning=thermalExclusive=false;stopAllDrivers();Serial.println("MESURE REFUSE BUS TMC NON CALME");return false;}
 calibrationFaultAxis=255;calibrationFaultStatus=0;calibrationFaultStatusValid=true;homingStopHook=validated_home::stopPulseTimer;
 if(!setGameDrivers(false)){faultLatched=true;calibrationRunning=thermalExclusive=false;homingStopHook=nullptr;stopAllDrivers();return false;}
 bool ok=validated_home::measureAxisTravel(axisN);validated_home::stopPulseTimer();homingStopHook=nullptr;
 calibrationRunning=thermalExclusive=false;
 if(!ok||faultLatched){referenceValid=false;paused=true;stopAllDrivers();return false;}
 paused=true;referenceValid=false;
 Serial.println("MESURE TERMINEE : HOME requis avant ARM.");
 return true;
}
#ifdef SPEED_TEST_APP
static bool runSpeedTest(unsigned axisN,uint32_t vmax,uint32_t accel,uint32_t stroke,unsigned cycles,unsigned ms=16,bool spread=false,uint16_t testMa=0){
 if(calibrationRunning||faultLatched||!allDriversReadyForMotion())return false;
 stopIsArmed=true;resetGameUart();motionStopAndSync();paused=true;referenceValid=false;
 calibrationRunning=thermalExclusive=true;fanWrite(100);
 if(!tmcExclusiveEnter()){faultLatched=true;calibrationRunning=thermalExclusive=false;stopAllDrivers();Serial.println("VT REFUSE BUS TMC NON CALME");return false;}
 calibrationFaultAxis=255;calibrationFaultStatus=0;calibrationFaultStatusValid=true;homingStopHook=validated_home::stopPulseTimer;
 if(!setGameDrivers(false)){faultLatched=true;calibrationRunning=thermalExclusive=false;homingStopHook=nullptr;stopAllDrivers();return false;}
 driverX.microsteps(16);driverY.microsteps(16);driverZ.microsteps(16);driverE0.microsteps(16);
 bool ok=validated_home::speedTestAxis(axisN,vmax,accel,stroke,cycles,ms,spread,testMa);validated_home::stopPulseTimer();homingStopHook=nullptr;
 // Quoi qu'il arrive (echec, arret), tous les pilotes repartent en 1/16 : le reste du firmware compte en 1/16.
 driverX.microsteps(16);driverY.microsteps(16);driverZ.microsteps(16);driverE0.microsteps(16);
 calibrationRunning=thermalExclusive=false;
 if(!ok||faultLatched){paused=true;stopAllDrivers();return false;}
 stopAllDrivers();return true;
}
#endif
#ifdef BOUNCE_TEST_APP
static bool runBounceTest(uint32_t vY,uint32_t vZ,uint32_t aY,uint32_t aZ,int32_t courseY,int32_t courseZ,uint32_t seconds,uint16_t maY,uint16_t maZ){
 if(calibrationRunning||faultLatched||!allDriversReadyForMotion())return false;
 stopIsArmed=true;resetGameUart();motionStopAndSync();paused=true;referenceValid=false;
 calibrationRunning=thermalExclusive=true;fanWrite(100);
 if(!tmcExclusiveEnter()){faultLatched=true;calibrationRunning=thermalExclusive=false;stopAllDrivers();Serial.println("VR REFUSE BUS TMC NON CALME");return false;}
 calibrationFaultAxis=255;calibrationFaultStatus=0;calibrationFaultStatusValid=true;homingStopHook=validated_home::stopPulseTimer;
 if(!setGameDrivers(false)){faultLatched=true;calibrationRunning=thermalExclusive=false;homingStopHook=nullptr;stopAllDrivers();return false;}
 driverX.microsteps(16);driverY.microsteps(16);driverZ.microsteps(16);driverE0.microsteps(16);
 bool ok=validated_home::bounceTest(vY,vZ,aY,aZ,courseY,courseZ,seconds,maY,maZ);validated_home::stopPulseTimer();homingStopHook=nullptr;
 stepEngine.halfStepMask=0;
 driverX.microsteps(16);driverY.microsteps(16);driverZ.microsteps(16);driverE0.microsteps(16);
 calibrationRunning=thermalExclusive=false;
 if(!ok||faultLatched){paused=true;stopAllDrivers();return false;}
 stopAllDrivers();return true;
}
#endif
