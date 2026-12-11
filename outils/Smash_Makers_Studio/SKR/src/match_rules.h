#pragma once
#include <stdint.h>
// Firmware skr_film (IA contre IA pour filmer) : partie rapide en 2 points, 1 set, quels que soient les reglages du Studio.
#ifdef SMASH_FILM
#undef MATCH_TARGET
#undef MATCH_SETS_TO_WIN
#define MATCH_TARGET 2
#define MATCH_SETS_TO_WIN 1
#ifndef FILM_GAME
#define FILM_GAME 0
#endif
static_assert(FILM_GAME>=0&&FILM_GAME<=2,"FILM_GAME : 0 Smash Makers, 1 Smash Hockey, 2 Strange Makers");
#endif
#ifndef MATCH_TARGET
#define MATCH_TARGET 11
#endif
#ifndef MATCH_SETS_TO_WIN
#define MATCH_SETS_TO_WIN 2
#endif
namespace SmashRules {
static_assert(MATCH_TARGET>=2 && MATCH_TARGET<=99,"Target must fit display protocol");
static_assert(MATCH_SETS_TO_WIN==1 || MATCH_SETS_TO_WIN==2,"One or two sets to win");
enum class Result:uint8_t {Ignored,Point,Set,Match,Overflow};
// Pure scoring engine. Called only on a physical goal; no timers, GPIO or motor code.
struct Match {
 uint16_t points[2]={0,0};uint8_t sets[2]={0,0};
 uint16_t history[3][2]={{0,0},{0,0},{0,0}};
 uint8_t setIndex=1,matchFirstServer=1,lastWinner=0;
 bool betweenSets=false,over=false;
 void reset(uint8_t first=1){*this=Match();matchFirstServer=first==2?2:1;}
 uint8_t firstServer()const{return uint8_t(((matchFirstServer-1+(setIndex-1))%2)+1);}
 uint8_t nextFirstServer()const{return uint8_t(3-firstServer());}
 uint8_t server()const{
  const uint32_t total=uint32_t(points[0])+points[1];
  const uint32_t deuceTotal=2UL*(MATCH_TARGET-1);
  const uint32_t turn=total<deuceTotal?total/2:(MATCH_TARGET-1)+(total-deuceTotal);
  return uint8_t(((firstServer()-1+(turn&1))%2)+1);
 }
 bool authorizedService(bool onePlayer,bool b1,bool b2)const{return !over&&!betweenSets&&(onePlayer?b1:(server()==1?b1:b2));}
 static bool won(uint32_t a,uint32_t b){return a>=MATCH_TARGET && a>=b+2;}
 bool setPoint(uint8_t player)const{if(player<1||player>2||over||betweenSets)return false;return won(uint32_t(points[player-1])+1,points[2-player]);}
 bool matchPoint(uint8_t player)const{return player>=1&&player<=2&&sets[player-1]+1>=MATCH_SETS_TO_WIN&&setPoint(player);}
 Result award(uint8_t player){
  if(player<1||player>2||over||betweenSets)return Result::Ignored;
  uint8_t i=player-1;if(points[i]==65535)return Result::Overflow;
  ++points[i];
  if(!won(points[i],points[1-i]))return Result::Point;
  history[setIndex-1][0]=points[0];history[setIndex-1][1]=points[1];
  ++sets[i];lastWinner=player;
  if(sets[i]>=MATCH_SETS_TO_WIN){over=true;return Result::Match;}
  betweenSets=true;return Result::Set;
 }
 bool nextSet(){if(!betweenSets||over||setIndex>=3)return false;++setIndex;points[0]=points[1]=0;betweenSets=false;lastWinner=0;return true;}
};
}
