#pragma once
static uint16_t advanceRally(){if(rallyHits<65535)++rallyHits;return rallyHits;}
static void astraRallyAccent(){
  if(rallyHits && !(rallyHits%8))astraEvent(Sfx::RALLY_COMBO);
  else if(rallyHits && !(rallyHits%5))astraEvent(Sfx::SPEED);
}
static void astraPoint(int player){
  if(currentMode==MODE_DEMO){resetBall(player);return;}
  if(waitingServe||pointHoldUntil||matchOver||match.betweenSets)return;
  auto result=SmashRules::Result::Point;
  if(gameMenu.active==makers::HOCKEY){
    if(player<1||player>2)return;
    if(match.points[player-1]==65535)result=SmashRules::Result::Overflow;
    else{++match.points[player-1];gameSession.server=3-player;}
  }else result=match.award(uint8_t(player));
  if(result==SmashRules::Result::Overflow){faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();dispPrint("SCORE MAX");if(serialReady)Serial.println(F("ARRET: SCORE MAXIMUM ATTEINT - redemarrer pour reinitialiser."));return;}
  if(result==SmashRules::Result::Ignored)return;
  servicePlayer=uint8_t(3-player);
  const uint32_t now=millis();
  gameSession.normalWorld();
  visualPhaseAt=now;
  rallyHits=0;scoreNeedsUpdate=true;waitingServe=true;matchAlertAt=0;
  astraEvent(player==1?Sfx::SCORE_LEFT:Sfx::SCORE_RIGHT,player==1?NUM_STRIP_LEDS/4:NUM_STRIP_LEDS*3/4);
  if(result==SmashRules::Result::Match){
    pendingWinner=player;matchOver=true;pointHoldUntil=now+5000;
    astraAudio.stop();astraEvent(Sfx::VICTORY);
  }else if(result==SmashRules::Result::Set){
    pendingWinner=player;pointHoldUntil=now+3200;
    astraAudio.stop();astraEvent(Sfx::POWERUP);
  }else{
    pendingWinner=0;pointHoldUntil=now+(gameMenu.active==makers::HOCKEY?960:950);
    if(gameMenu.active!=makers::HOCKEY&&(match.setPoint(1)||match.setPoint(2)))matchAlertAt=now+450;
  }
  recenterPaddlesForPoint();
  resetBall(gameServer());
}
static void astraTick(){
  const uint32_t now=millis();
  // Fin du retour au centre apres un point : raquettes arrivees, balle a sa place de service (6 s maximum).
  // Seulement alors les codeurs repartent de 0 et le service redevient possible.
  if(pointRecentering&&!pointHoldUntil){
    if(!pointRecenterSince)pointRecenterSince=now;
    noInterrupts();const long d1=labs(long(currentPosJ1)-long(targetPosJ1)),d2=labs(long(currentPosJ2)-long(targetPosJ2));interrupts();
    if((d1<=2&&d2<=2&&!ballRepositioning)||uint32_t(now-pointRecenterSince)>6000){
      const bool a1=digitalRead(J1_ENC_A)==HIGH,b1=digitalRead(J1_ENC_B)==HIGH,a2=digitalRead(J2_ENC_A)==HIGH,b2=digitalRead(J2_ENC_B)==HIGH;
      noInterrupts();
      encoderCount[0]=encoderCount[1]=0;quadDecoder[0].reset(a1,b1);quadDecoder[1].reset(a2,b2);
      pointRecentering=false;pointRecenterSince=0;
      interrupts();
    }
  }
  if(matchAlertAt && int32_t(now-matchAlertAt)>=0){matchAlertAt=0;astraEvent(Sfx::MATCH_POINT);}
  if(pointHoldUntil && int32_t(now-pointHoldUntil)>=0){
    pointHoldUntil=0;
    if(match.betweenSets && !matchOver){
      if(match.nextSet()){
        pendingWinner=0;scoreNeedsUpdate=true;waitingServe=true;
        resetBall(gameServer());astraEvent(Sfx::ROUND);
      }
    }else if(!matchOver)astraEvent(Sfx::ROUND);
  }
}
static void astraDisplayDemo(){
  // ESP32 owns the gallery; no physical movement in APP_DISPLAY.
  modeButtonTick();updateLeds();delay(1);
}
