#pragma once
#include <stdint.h>
#include <math.h>

// Game identity is separate from the existing Solo J1 / Solo J2 / two-player mode.
#ifndef HOCKEY_SECONDS
#define HOCKEY_SECONDS 180   // duree d'une partie HOCKEY (Studio, 60 a 900 s)
#endif
#ifndef HOCKEY_GOAL_MM
#define HOCKEY_GOAL_MM 150   // HOCKEY : largeur du but centre en mm (Studio ; 0 = 40 % de la largeur, reglage d'origine)
#endif
namespace makers {
enum Game:uint8_t {SMASH=0,HOCKEY=1,STRANGE=2,GAME_COUNT=3};
enum Menu:uint8_t {CHOOSE_GAME=0,CHOOSE_PLAYERS=1,INTRO=2,PLAYING=3,RESULTS=4};
struct Profile {const char*name;uint32_t introMs,matchMs;uint8_t goalPercent;uint32_t riftPeriodMs,riftDurationMs,riftWarningMs;};
inline const Profile&profile(Game game){
 static const Profile profiles[]={
  {"SMASH MAKERS",2500,0,100,0,0,0},
  {"SMASH HOCKEY",10520,uint32_t(HOCKEY_SECONDS)*1000UL,40,0,0,0},
#ifdef SMASH_FILM
  // Firmware FILM : l'horloge (22,28 s) arrive apres 3 s de jeu au lieu de 29,7 s, puis le monde s'inverse 8 s.
  // Sinon une partie en 3 points finit avant et on ne voit jamais l'inversion. Le jeu normal n'est pas modifie.
  {"STRANGE MAKERS",53480,0,100,3000+22280+8000,8000,22280}
#else
  {"STRANGE MAKERS",53480,0,100,60000,8000,22280}
#endif
 };
 return profiles[game<GAME_COUNT?game:SMASH];
}
enum Action:uint8_t {NONE,SHOW_MENU,SHOW_PLAYERS,START_MATCH,ENTER_SERVICE};
#ifndef AI_LEVEL
#define AI_LEVEL 2   // niveau propose par defaut (Studio) : 1 Easy, 2 Medium, 3 Hard
#endif
struct Selector {
 Game selected=SMASH,active=SMASH;Menu stage=CHOOSE_GAME;uint32_t since=0;
 // Player mode values match game_modes.h: 1=solo J1, 2=duel, 3=solo J2.
 uint8_t players=1;
 // Solo contre l'IA : apres le choix SOLO J1 / SOLO J2, un ecran de difficulte (codeur ou MODE = niveau,
 // bouton du joueur = depart). Le niveau reste choisi pour les parties suivantes.
 uint8_t level=AI_LEVEL;bool choosingLevel=false;
 // Entree SERVICE apres le dernier jeu (comme les flippers) : valider = redemarrage dans le menu service.
 bool service=false;
 Action input(bool mode,bool j1,bool j2,uint32_t now,int8_t dir=1){
  if(stage==CHOOSE_GAME){
   if(mode){uint8_t i=service?GAME_COUNT:selected;i=uint8_t((i+(dir<0?GAME_COUNT:1))%(GAME_COUNT+1));service=i==GAME_COUNT;if(!service)selected=Game(i);since=now;return SHOW_MENU;}
   if(service&&(j1||j2)){since=now;return ENTER_SERVICE;}
   if(j1||j2){stage=CHOOSE_PLAYERS;since=now;return SHOW_PLAYERS;}
  }else if(stage==CHOOSE_PLAYERS&&choosingLevel){
   if(mode){level=dir<0?(level==1?3:level-1):(level==3?1:level+1);since=now;return SHOW_PLAYERS;}
   if((players==1&&j1)||(players==3&&j2)){choosingLevel=false;active=selected;stage=INTRO;since=now;return START_MATCH;}
  }else if(stage==CHOOSE_PLAYERS){
   if(mode){players=dir<0?(players==1?2:players==2?3:1):(players==1?3:players==3?2:1);since=now;return SHOW_PLAYERS;}
   if((players==1&&j1)||(players==3&&j2)){choosingLevel=true;since=now;return SHOW_PLAYERS;}
   if(players==2&&(j1||j2)){active=selected;stage=INTRO;since=now;return START_MATCH;}
  }else if(stage==RESULTS){
   if(mode){stage=CHOOSE_GAME;choosingLevel=false;service=false;since=now;return SHOW_MENU;}
   if((players==1&&j1)||(players==3&&j2)||(players==2&&(j1||j2))){stage=INTRO;since=now;return START_MATCH;}
  }
  return NONE;
 }
 bool tick(uint32_t now){if(stage==INTRO&&uint32_t(now-since)>=profile(active).introMs){stage=PLAYING;since=now;return true;}return false;}
 void result(uint32_t now){stage=RESULTS;since=now;}
};

struct Session {
 Game game=SMASH;uint32_t activeMs=0,last=0,worldStart=0;uint8_t server=1;bool finished=false;
 void begin(Game selected,uint32_t now){game=selected;activeMs=worldStart=0;last=now;server=1;finished=false;}
 void tick(uint32_t now,bool advancing){
  uint32_t delta=now-last;last=now;
  // A late scheduler tick must not burn minutes or jump the rift phase.
  if(advancing&&!finished)activeMs+=delta>100?100:delta;
 }
 uint16_t secondsLeft()const{
  if(game!=HOCKEY)return 0;
  uint32_t duration=profile(game).matchMs;
  return activeMs>=duration?0:uint16_t((duration-activeMs+999)/1000);
 }
 bool expired()const{return game==HOCKEY&&activeMs>=profile(game).matchMs;}
 // heightMm : largeur reelle du terrain (mm). SMASH : point sur toute la largeur.
 // HOCKEY : but de HOCKEY_GOAL_MM centre (0 = goalPercent du profil) ; hors du but = poteau, la balle repart.
 bool goal(float y,float height,float heightMm=0.f)const{
  if(game!=HOCKEY)return true;
  if(HOCKEY_GOAL_MM>0&&heightMm>0.f){if(float(HOCKEY_GOAL_MM)>=heightMm)return true;
   const float h=height*float(HOCKEY_GOAL_MM)/heightMm*.5f;return y>=height*.5f-h&&y<=height*.5f+h;}
  float half=height*profile(game).goalPercent*.005f;
  return y>=height*.5f-half&&y<=height*.5f+half;
 }
 // 0=normal, 1=active rift, 2=visual/audio announcement before the rift.
 uint8_t event()const{
  if(game!=STRANGE)return 0;
  const auto&p=profile(game);uint32_t phase=(activeMs-worldStart)%p.riftPeriodMs;
  if(phase>=p.riftPeriodMs-p.riftDurationMs)return 1;
  if(phase>=p.riftPeriodMs-p.riftDurationMs-p.riftWarningMs)return 2;
  return 0;
 }
 void normalWorld(){worldStart=activeMs;}
 uint16_t eventAge()const{
  if(game!=STRANGE)return 0;const auto&p=profile(game);uint32_t phase=(activeMs-worldStart)%p.riftPeriodMs;
  return event()==1?uint16_t(phase-(p.riftPeriodMs-p.riftDurationMs)):event()==2?uint16_t(phase-(p.riftPeriodMs-p.riftDurationMs-p.riftWarningMs)):0;
 }
 float riftEnvelope()const{
  if(event()!=1)return 0;
  const auto&p=profile(game);uint32_t elapsed=(activeMs-worldStart)%p.riftPeriodMs-(p.riftPeriodMs-p.riftDurationMs);
  float v=fminf(elapsed/800.0f,(p.riftDurationMs-elapsed)/800.0f);
  return fmaxf(0,fminf(1,v));
 }
};
}
