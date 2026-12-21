#pragma once
static uint16_t advanceRally(){if(rallyHits<65535)++rallyHits;return rallyHits;}
static void astraRallyAccent(){
  if(rallyHits && !(rallyHits%8))astraEvent(Sfx::RALLY_COMBO);
  else if(rallyHits && !(rallyHits%5))astraEvent(Sfx::SPEED);
}
static void astraPointEffects(int player,SmashRules::Result result);
// Calcul local du point (bancs, FILM, ou secours si l'ESP32 ne repond pas).
static void astraPointLocal(int player){
  auto result=SmashRules::Result::Point;
  if(gameMenu.active==makers::HOCKEY){
    if(player<1||player>2)return;
    if(match.points[player-1]==65535)result=SmashRules::Result::Overflow;
    else{++match.points[player-1];gameSession.server=3-player;}
  }else result=match.award(uint8_t(player));
  if(result==SmashRules::Result::Overflow){faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();setFaultText("SCORE MAX",9);if(serialReady)Serial.println(F("ARRET: SCORE MAXIMUM ATTEINT - redemarrer pour reinitialiser."));return;}
  if(result==SmashRules::Result::Ignored)return;
  astraPointEffects(player,result);
}
static void astraPoint(int player){
  if(currentMode==MODE_DEMO){resetBall(player);return;}
  if(linkPointPending||waitingServe||pointHoldUntil||matchOver||match.betweenSets)return;
  linkBallEvent(smash_wire::BE_POINT,uint8_t(player),currentBallXSteps,currentBallYSteps);
  if(linkRulesMaster){linkPointPending=true;linkPointPendingAt=millis()|1;linkPointPlayer=uint8_t(player);return;}   // 5c : decision de l'ESP32
  astraPointLocal(player);
}
// Effets d'un point decide (son, pause, recentrage, balle au service) : identiques avec ou sans ESP32 maitre.
static void astraPointEffects(int player,SmashRules::Result result){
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
  ballRestUntil=millis()+POINT_REST_MS; // balle posee au fond un instant avant de revenir au service
}
static void linkRulesTimeout();
static void astraTick(){
  const uint32_t now=millis();
  linkRulesTimeout();   // etape 5c
  // Fin du retour au centre apres un point : raquettes arrivees, balle a sa place de service (6 s maximum).
  // Seulement alors les codeurs repartent de 0 et le service redevient possible.
  // Fin de la pause balle (ou pas de pause) : les raquettes partent vers le centre.
  // ... et seulement quand la balle est ressortie devant les deux lignes de frappe (sinon une raquette qui
  // revient au centre pourrait la percuter par le cote). Securite : 4 s maximum apres la fin de la pause.
  static uint32_t restEndedAt=0;
  const bool resting=ballRestUntil&&int32_t(now-ballRestUntil)<0;
  if(!pointRecenterArmed||resting)restEndedAt=0;else if(!restEndedAt)restEndedAt=now|1;
  const bool ballBehind=currentBallXSteps<SafePlay::reboundInsetSteps(1)-40||currentBallXSteps>BALL_RANGE_X_STEPS-SafePlay::reboundInsetSteps(2)+40;
  if(pointRecenterArmed&&!resting&&(!ballBehind||uint32_t(now-restEndedAt)>4000)){
    // Fin de match ou de set : toujours au centre. Point simple : selon le reglage du Studio (POINT_RECENTER).
    if(POINT_RECENTER||matchOver||match.betweenSets){noInterrupts();targetPosJ1=paddleTravel[0]/2;targetPosJ2=paddleTravel[1]/2;pointRecenterArmed=false;interrupts();}
    else pointRecenterArmed=false; // test : les raquettes restent ou elles se sont arretees
  }
  if(pointRecentering&&!pointHoldUntil&&!pointRecenterArmed){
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
    if(match.betweenSets && !matchOver && !linkRulesMaster){   // 5c : set suivant decide par l'ESP32 (RR_NEXT_SET)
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
// ---------------------------------------------------------------------------------------------------------
// Etape 5c : l'ESP32 est maitre des regles (score, sets, service, fin de match, horloge de partie : chrono
// HOCKEY et failles STRANGE). Sur un point, la SKR envoie BALL_EVENT POINT puis attend la decision de l'ESP32
// (REQ_RULES) et execute alors les memes effets qu'avant (astraPointEffects : son, pause, recentrage, balle).
// Sans reponse en 500 ms : calcul local de secours (message REGLES>), l'ESP32 renvoie ensuite son score.
// Le service (lancement de la balle) est aussi decide par l'ESP32 (RR_SERVE) ; la SKR verifie toujours que
// la balle est prete (servePlacementReady) avant de la lancer.
// ---------------------------------------------------------------------------------------------------------
static void linkRulesApply(const smash_wire::Rules&r){
#if defined(SMASH_AI_BENCH)
  return;   // bancs et FILM : regles locales
#endif
  if(appMode!=APP_SMASH)return;
  linkRulesMaster=true;
  const bool changed=match.points[0]!=r.points[0]||match.points[1]!=r.points[1]||match.sets[0]!=r.sets[0]||match.sets[1]!=r.sets[1];
  match.points[0]=r.points[0];match.points[1]=r.points[1];match.sets[0]=r.sets[0];match.sets[1]=r.sets[1];
  match.setIndex=r.setIndex>=1&&r.setIndex<=3?r.setIndex:1;match.betweenSets=(r.flags&smash_wire::RF_BETWEEN_SETS)!=0;match.over=(r.flags&smash_wire::RF_OVER)!=0;
  if(r.server==1||r.server==2){servicePlayer=r.server;gameSession.server=r.server;}
  gameSession.activeMs=r.activeMs;gameSession.worldStart=r.worldStart;
  if(changed)scoreNeedsUpdate=true;
  const uint32_t now=millis();
  switch(r.result){
   case smash_wire::RR_POINT:case smash_wire::RR_SET:case smash_wire::RR_MATCH:
    if(linkPointPending){
      linkPointPending=false;
      astraPointEffects(r.player,r.result==smash_wire::RR_MATCH?SmashRules::Result::Match:r.result==smash_wire::RR_SET?SmashRules::Result::Set:SmashRules::Result::Point);
    }
    break;
   case smash_wire::RR_NEXT_SET:
    pendingWinner=0;scoreNeedsUpdate=true;waitingServe=true;resetBall(gameServer());astraEvent(Sfx::ROUND);
    break;
   case smash_wire::RR_HOCKEY_END:
    if(!matchOver){
      gameSession.finished=true;match.over=matchOver=true;pendingWinner=r.winner;
      waitingServe=true;pointHoldUntil=now+5000;matchAlertAt=0;visualPhaseAt=now;
      resetBall(gameServer());scoreNeedsUpdate=true;astraAudio.stop();astraEvent(pendingWinner?Sfx::VICTORY:Sfx::ROUND);
    }
    break;
   case smash_wire::RR_SERVE:
    if(gameMenu.stage==makers::PLAYING&&waitingServe&&!ballRepositioning&&!pointHoldUntil&&!pointRecentering&&!match.betweenSets&&
       referenceValid&&!paused&&!faultLatched&&gamePeerReady()&&servePlacementReady()){
      if(r.serveAngleMrad!=smash_wire::SERVE_ANGLE_NONE){   // service oriente par la raquette, vitesse du premier palier
        const float a=fmaxf(-.35f,fminf(.35f,float(r.serveAngleMrad)*.001f)),k=float(r.speedPct>=50&&r.speedPct<=100?r.speedPct:100)*.01f;
        ballSpeedX=(gameServer()==1?1.f:-1.f)*SafePlay::startSpeedMm*k*cosf(a)*TABLE_WIDTH/TABLE_WIDTH_MM*.015f;
        ballSpeedY=SafePlay::startSpeedMm*k*sinf(a)*TABLE_HEIGHT/TABLE_HEIGHT_MM*.015f;
      }
      paddleServeAttached=false;stepEngine.stopServeFollow();
      waitingServe=false;rallyHits=0;lastBallUpdate=millis();astraEvent(Sfx::LAUNCH);
    }
    break;
   default:break;
  }
}
// Secours : pas de reponse de l'ESP32 au point (appele par astraTick).
static void linkRulesTimeout(){
  if(!linkPointPending||uint32_t(millis()-linkPointPendingAt)<500)return;
  linkPointPending=false;
  Serial.println(F("REGLES> pas de reponse de l'ESP32 au point en 500 ms : calcul local"));
  astraPointLocal(linkPointPlayer);
}
// Etape 5d : effet LED de frappe / rebond decide par l'ESP32, place sur le ruban par la SKR (ledAt).
static void linkLedCommand(const uint8_t*d,uint8_t len){
  smash_wire::LedHit l;if(!smash_wire::unpack(d,len,l)||l.kind<1||l.kind>3||l.side>3)return;
  linkLedMaster=true;
  smash_lights::noteHit(l.kind,ledAt(l.side,float(l.permille)*.001f),millis());
}
