#pragma once
static uint8_t gameServer(){return gameMenu.active==makers::HOCKEY?gameSession.server:servicePlayer;}
static void multiGameTick(){
 const uint32_t now=millis();
 // A broken presentation link must not leave a live rally running unseen.
 // Halt the step engine while preserving its counted positions; resume still
 // requires the existing pause button/command and a usable return channel.
 if(!paused&&!faultLatched&&referenceValid&&!gamePeerReady()){
  paused=true;motionStopAndSync();astraAudio.stop();dispPrint("SYNC PERDUE");
  // Message non bloquant : explique une pause que personne n'a demandee.
  {static const char m[]="PAUSE AUTO: LIEN AFFICHEUR ESP32 PERDU (pas de reponse depuis 600 ms)\r\n";
   if(Serial.dtr()&&Serial.availableForWrite()>=(int)(sizeof(m)-1))Serial.write((const uint8_t*)m,sizeof(m)-1);}
 }
 // A paused/interrupted introduction restarts completely after re-arming.
 if(gameMenu.stage==makers::INTRO&&(paused||faultLatched||!referenceValid||!gamePeerReady()))gameMenu.since=now;
 const bool moving=gameMenu.stage==makers::PLAYING&&!paused&&!faultLatched&&referenceValid&&gamePeerReady()&&
                   !waitingServe&&!ballRepositioning&&!pointHoldUntil&&!matchOver;
 if(paused||faultLatched||!referenceValid||!gamePeerReady()||gameMenu.stage!=makers::PLAYING)gameSession.normalWorld();
 // HOCKEY : le chrono tourne aussi quand la balle n'est pas lancee ; il ne s'arrete qu'en pause, defaut,
 // liaison ESP32 perdue ou fin de match. STRANGE garde le temps de jeu effectif (faille).
 const bool clockRuns=gameMenu.active==makers::HOCKEY
   ?(gameMenu.stage==makers::PLAYING&&!paused&&!faultLatched&&referenceValid&&gamePeerReady()&&!matchOver):moving;
 if(!linkRulesMaster)gameSession.tick(now,clockRuns);   // 5c : horloge de partie tenue par l'ESP32
 if(!linkRulesMaster&&gameMenu.active==makers::HOCKEY&&gameMenu.stage==makers::PLAYING&&gameSession.expired()&&!matchOver){
  gameSession.finished=true;match.over=matchOver=true;
  pendingWinner=scoreJ1==scoreJ2?0:scoreJ1>scoreJ2?1:2;
  waitingServe=true;pointHoldUntil=now+5000;matchAlertAt=0;visualPhaseAt=now;
  gameMenu.result(now);resetBall(gameServer());scoreNeedsUpdate=true;
  astraAudio.stop();astraEvent(pendingWinner?Sfx::VICTORY:Sfx::ROUND);
 }
 static uint8_t previousRift=0;
 uint8_t rift=gameMenu.stage==makers::PLAYING?gameSession.event():0;
 if(rift!=previousRift){
  previousRift=rift;
  if(rift==2)astraEvent(Sfx::MATCH_POINT);
  else if(rift==1)astraEvent(Sfx::POWERUP);
 }
}
