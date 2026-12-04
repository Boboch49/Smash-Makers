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
  if(result==SmashRules::Result::Overflow){faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();dispPrint("SCORE MAX");return;}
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
  resetBall(gameServer());
}
static void astraTick(){
  const uint32_t now=millis();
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
