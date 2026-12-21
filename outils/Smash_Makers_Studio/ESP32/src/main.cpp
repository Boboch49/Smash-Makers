#include <Arduino.h>
#include "radio_off.h"
#include "display_transport.h"
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include "config.h"
#include "display_model.h"
#include "animations_index.h"
#include "presentation.h"
#include "animation_data.h"
#include "animations_flipper_index.h"
#include "pinball_data.h"
#include "rle_decoder.h"
#include "strange_assets.h"
#include "hockey_assets.h"
#include "audio_output.h"
#include "audio_sync.h"
static AudioOutput audio;
static AudioSync audioSync;
#ifndef SMASH_HOCKEY_TEST
#define SMASH_HOCKEY_TEST 0
#endif
#ifndef SMASH_STRANGE_TEST
#define SMASH_STRANGE_TEST 0
#endif
#ifndef SMASH_STRANGE_CHECK
#define SMASH_STRANGE_CHECK 0
#endif
#ifndef SMASH_DEMO
#define SMASH_DEMO 0
#endif
#ifndef SMASH_TEST
#define SMASH_TEST 0
#endif
using namespace smash_assets;
using namespace smash_display;
MatrixPanel_I2S_DMA* panel=nullptr;
HardwareSerial skr(2);Model model;DisplayTransport transport;
// Liaison SKR (etape 1 de la refonte) : 921 600 bauds, enveloppe link_protocol.h.
// Une tache epinglee sur le COEUR 1 lit l'UART, verifie l'enveloppe (CRC) et passe le contenu a la boucle
// d'affichage HUB75 (loop, COEUR 0 via ARDUINO_RUNNING_CORE=0) par un StreamBuffer. Le son reste sur le coeur 0.
#include "link_protocol.h"
#include <freertos/stream_buffer.h>
static StreamBufferHandle_t linkRx=nullptr;
static smash_wire::Parser linkParser;
static volatile uint32_t linkFrames=0,linkCrc=0,linkDropped=0;
static uint16_t linkTxSeq=0;
// Etape 3 : numero de sequence partage par la boucle (coeur 0) et la tache de liaison (coeur 1), et heure du dernier envoi.
static portMUX_TYPE linkSeqMux=portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t linkLastTxMs=0;
static uint16_t linkNextSeq(){portENTER_CRITICAL(&linkSeqMux);const uint16_t s=linkTxSeq++;portEXIT_CRITICAL(&linkSeqMux);return s;}
struct LinkPort {
 int available(){return linkRx?int(xStreamBufferBytesAvailable(linkRx)):0;}
 int read(){uint8_t b=0;return (linkRx&&xStreamBufferReceive(linkRx,&b,1,0)==1)?int(b):-1;}
 int availableForWrite(){return skr.availableForWrite();}
 size_t write(const uint8_t*d,size_t n){
  if(n>smash_wire::MAX_PAYLOAD)return 0;
  uint8_t f[smash_wire::OVERHEAD+smash_wire::MAX_PAYLOAD];
  const size_t m=smash_wire::encode(smash_wire::LEGACY_ACK,linkNextSeq(),d,uint8_t(n),f);
  if(skr.write(f,m)!=m)return 0;
  linkLastTxMs=millis();return n;
 }
};
static LinkPort linkPort;
#include "esp_timer.h"
// Etape 2 : la tache de liaison decode aussi la telemetrie (100 Hz) et les evenements de la SKR.
//  - LEGACY_STATE : contenu passe tel quel a la boucle d'affichage (StreamBuffer), comme a l'etape 1
//  - TELEMETRY    : derniere valeur gardee dans linkShared (protegee par linkMux), lisible par tous
//  - BALL / INPUT / FAULT / HELLO : file linkEvents, videe par la boucle (journal USB pour l'instant)
// La tache est reveillee par l'UART des qu'une trame arrive (onReceive), sinon toutes les 2 ms au plus tard.
static TaskHandle_t linkHandle=nullptr;
struct LinkShared{smash_wire::Telemetry tel;uint32_t telAtMs=0,telCount=0,evtCount=0,badPayload=0;};
static LinkShared linkShared;
static portMUX_TYPE linkMux=portMUX_INITIALIZER_UNLOCKED;
struct LinkEvt{uint8_t type,len;uint8_t data[smash_wire::MAX_PAYLOAD];};
static QueueHandle_t linkEvents=nullptr;
static volatile uint32_t linkTaskMaxUs=0,linkHeartbeats=0;
static void linkRxNotify(){if(linkHandle)xTaskNotifyGive(linkHandle);}
// ---------------------------------------------------------------------------------------------------------
// Etape 4 : IA des raquettes, calculee ici (tache de liaison, coeur 1) a chaque TELEMETRY (100 Hz).
// Meme logique que l'ancien updateAI de la SKR, en pas : prediction du point d'arrivee avec les rebonds
// (fold), erreur de visee tiree au hasard a chaque balle qui arrive, temps de reaction et vitesse selon le
// niveau ; firmware FILM : erreur +/-55 mm, pleine vitesse, sans delai. Geometrie recue dans HELLO.
// ---------------------------------------------------------------------------------------------------------
namespace esp_ai{
constexpr int16_t ERROR_MM[3]={70,40,18};
constexpr uint16_t REACTION_MS[3]={260,140,60};
constexpr uint8_t SPEED_PCT[3]={45,70,95};
}
static smash_wire::Hello aiGeo;static bool aiGeoOk=false;   // utilises seulement par la tache de liaison
static volatile uint32_t aiSent=0;
static float aiFold(float v,float lo,float hi){const float span=hi-lo;if(span<=0)return lo;float t=fmodf(v-lo,2*span);if(t<0)t+=2*span;return lo+(t<=span?t:2*span-t);}
static int32_t aiRandom(int32_t lo,int32_t hi){return lo+int32_t(esp_random()%uint32_t(hi-lo+1));}   // entier dans [lo, hi]
static void aiSend(uint8_t player,uint8_t flags,int32_t goal,uint32_t speed){
 smash_wire::AiPaddle a;a.player=player;a.flags=flags;a.goal=goal;a.speed=speed;
 uint8_t p[smash_wire::AI_PADDLE_SIZE],fr[smash_wire::OVERHEAD+smash_wire::AI_PADDLE_SIZE];
 const size_t m=smash_wire::encode(smash_wire::AI_PADDLE,linkNextSeq(),p,smash_wire::pack(a,p),fr);
 if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m){linkLastTxMs=millis();++aiSent;}
}
static void aiStep(const smash_wire::Telemetry&t){
 static bool wasIncoming[3]={};static float errorMm[3]={};static uint32_t incomingSince[3]={};
 if(!aiGeoOk||!t.aiGate)return;
 const smash_wire::Hello&g=aiGeo;
 const uint8_t lvl=(t.aiLevel>=1&&t.aiLevel<=3)?uint8_t(t.aiLevel-1):1;
 const float zPerMm=float(g.zStepsPerMmX1000)/1000.f;
 const uint32_t now=millis();
 for(uint8_t p=1;p<=2;++p){
  if(!(t.aiMask&(1u<<(p-1))))continue;
  float aim=float(t.pos[2]);const bool incoming=p==1?t.cmdVy<0:t.cmdVy>0;
  if(incoming&&t.cmdVy!=0){
   const float plane=float(p==1?g.planeLeft:g.planeRight);const float travel=(plane-float(t.pos[1]))/float(t.cmdVy);
   aim=aiFold(float(t.pos[2])+fmaxf(0.f,travel)*float(t.cmdVz),float(g.wallLow),float(g.wallHigh));
  }
  uint8_t flags=0;
  if(t.aiFilm){
   if(incoming&&!wasIncoming[p])errorMm[p]=float(aiRandom(-55,55));
   wasIncoming[p]=incoming;if(incoming)aim+=errorMm[p]*zPerMm;
  }else{
   const int16_t e=esp_ai::ERROR_MM[lvl];
   if(incoming&&!wasIncoming[p]){errorMm[p]=e?float(aiRandom(-e,e)):0.f;incomingSince[p]=now;}
   wasIncoming[p]=incoming;
   if(incoming){if(now-incomingSince[p]<esp_ai::REACTION_MS[lvl])flags|=smash_wire::AI_HOLD;else aim+=errorMm[p]*zPerMm;}
  }
  int32_t goal=int32_t(aim)-g.zOffset[p-1];
  if(goal<g.paddleMin)goal=g.paddleMin;if(goal>g.paddleMax[p-1])goal=g.paddleMax[p-1];
  const uint32_t speed=t.aiFilm?g.paddleSpeed:uint32_t(uint64_t(g.paddleSpeed)*esp_ai::SPEED_PCT[lvl]/100u);
  aiSend(p,flags,goal,speed);
 }
}
// ---------------------------------------------------------------------------------------------------------
// Etape 5a : regles, scores et menus portes sur l'ESP32 et executes EN OMBRE (tache de liaison, coeur 1).
// Etape 5b : l'ESP32 devient MAITRE DU MENU. Il interprete les entrees (IN_MENU) avec son propre selecteur et
// envoie a la SKR l'etat du menu et l'action a executer (STATE_REQUEST / REQ_MENU), ainsi que les demandes
// HOME / ARM / PAUSE / RESUME / STOP / SERVICE. Les scores et les regles restent sur la SKR (etape 5c) :
// pour eux l'ESP32 reste en ombre. Firmware FILM : pas de menu, l'ESP32 reste en ombre. L'ESP32 refait les memes calculs a partir des trames recues :
//  - menu (jeu, joueurs, niveau, entree SERVICE, intro -> partie -> resultats) : entrees IN_MENU de la SKR ;
//  - points, sets, service, fin de match, chrono HOCKEY : BALL_EVENT POINT et horloge de l'ESP32 ;
//  - parties du firmware FILM : IN_MATCH_START et relance automatique comme sur la SKR.
// Chaque TELEMETRY, il compare son etat avec celui de la SKR. Un ecart qui dure plus de 800 ms (les deux
// horloges ne basculent pas exactement au meme instant) est signale, puis l'ombre se recale sur la SKR.
// Les messages partent vers la SKR (trame ESP_TEXT) : ils s'affichent dans son journal USB, prefixe "ESP>".
// ---------------------------------------------------------------------------------------------------------
static void linkSendText(const char*s){
 const size_t n=strnlen(s,smash_wire::ESP_TEXT_MAX);
 uint8_t fr[smash_wire::OVERHEAD+smash_wire::ESP_TEXT_MAX];
 const size_t m=smash_wire::encode(smash_wire::ESP_TEXT,linkNextSeq(),(const uint8_t*)s,uint8_t(n),fr);
 if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m)linkLastTxMs=millis();
 Serial.printf("%s\n",s);   // aussi sur l'USB de l'ESP32 si branche
}
namespace shadow{
enum Game:uint8_t{SMASH=0,HOCKEY=1,STRANGE=2,GAME_COUNT=3};
enum Stage:uint8_t{CHOOSE_GAME=0,CHOOSE_PLAYERS=1,INTRO=2,PLAYING=3,RESULTS=4};
enum Action:uint8_t{NONE,SHOW_MENU,SHOW_PLAYERS,START_MATCH,ENTER_SERVICE};
enum class Result:uint8_t{Ignored,Point,Set,Match,Overflow};
static const uint32_t INTRO_MS[3]={2500,10520,53480};   // memes durees que game_catalog.h de la SKR
struct Config{uint8_t target=11,setsToWin=2,filmGame=0;uint32_t hockeyMs=180000;};
static Config cfg;
// Port de SmashRules::Match (match_rules.h) avec la cible et les sets lus dans HELLO.
struct Match{
 uint16_t points[2]={0,0};uint8_t sets[2]={0,0};uint8_t setIndex=1;bool betweenSets=false,over=false;
 void reset(){*this=Match();}
 static bool won(uint32_t a,uint32_t b){return a>=cfg.target&&a>=b+2;}
 Result award(uint8_t player){
  if(player<1||player>2||over||betweenSets)return Result::Ignored;
  const uint8_t i=player-1;if(points[i]==65535)return Result::Overflow;
  ++points[i];if(!won(points[i],points[1-i]))return Result::Point;
  ++sets[i];if(sets[i]>=cfg.setsToWin){over=true;return Result::Match;}
  betweenSets=true;return Result::Set;
 }
 bool nextSet(){if(!betweenSets||over||setIndex>=3)return false;++setIndex;points[0]=points[1]=0;betweenSets=false;return true;}
};
// Port de makers::Selector (game_catalog.h).
struct Selector{
 Game selected=SMASH,active=SMASH;Stage stage=CHOOSE_GAME;uint32_t since=0;uint8_t players=1,level=2;bool choosingLevel=false,service=false;
 Action input(bool mode,bool j1,bool j2,uint32_t now,int8_t dir){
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
 bool tick(uint32_t now){if(stage==INTRO&&uint32_t(now-since)>=INTRO_MS[active<3?active:0]){stage=PLAYING;since=now;return true;}return false;}
};
struct State{
 Selector sel;Match match;uint8_t server=1,winner=0;uint32_t holdUntil=0,activeMs=0,hockeyLast=0,worldStart=0,lastSync=0;uint16_t lastFlags=0;bool hockeyFinished=false;
 int16_t serveAngle=smash_wire::SERVE_ANGLE_NONE;uint8_t servePct=100;int32_t padPrev[2]={};uint32_t padPrevAt=0;float padV[2]={};   // service oriente
 bool synced=false,master=false,prevRef=false;uint32_t lastHelloMs=0;uint32_t diffSince=0,menuDiffSince=0,compares=0,mismatches=0,resends=0,requests=0,lastReport=0;char lastDiff[90]={};
};
static State st;
static void sendRequest(uint8_t req,uint8_t action){
 smash_wire::StateRequest q;q.request=req;q.action=action;q.selected=st.sel.selected;q.active=st.sel.active;q.stage=st.sel.stage;
 q.players=st.sel.players;q.level=st.sel.level;q.flags=uint8_t((st.sel.choosingLevel?smash_wire::MF_CHOOSING_LEVEL:0)|(st.sel.service?smash_wire::MF_SERVICE:0));
 uint8_t p[smash_wire::STATE_REQUEST_SIZE],fr[smash_wire::OVERHEAD+smash_wire::STATE_REQUEST_SIZE];
 const size_t m=smash_wire::encode(smash_wire::STATE_REQUEST,linkNextSeq(),p,smash_wire::pack(q,p),fr);
 if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m){linkLastTxMs=millis();++st.requests;}
}
// Vitesse de la balle par palier selon l'echange en cours (82 / 88 / 94 / 100 % a 0, 4, 8, 12 frappes).
static uint8_t rallyPct(uint16_t rally){return rally>=12?100:rally>=8?94:rally>=4?88:82;}
static void sendMenu(uint8_t action){if(st.master)sendRequest(smash_wire::REQ_MENU,action);}
// Etape 5c : decision des regles envoyee a la SKR (score complet + ce qu'elle doit faire).
static void sendRules(uint8_t result,uint8_t player){
 if(!st.master)return;
 smash_wire::Rules q;q.result=result;q.player=player;q.points[0]=st.match.points[0];q.points[1]=st.match.points[1];
 q.sets[0]=st.match.sets[0];q.sets[1]=st.match.sets[1];q.setIndex=st.match.setIndex;q.server=st.server;q.winner=st.winner;
 q.flags=uint8_t((st.match.betweenSets?smash_wire::RF_BETWEEN_SETS:0)|(st.match.over?smash_wire::RF_OVER:0));
 q.activeMs=st.activeMs;q.worldStart=st.worldStart;q.serveAngleMrad=st.serveAngle;q.speedPct=st.servePct;
 st.serveAngle=smash_wire::SERVE_ANGLE_NONE;st.servePct=100;
 uint8_t p[smash_wire::RULES_SIZE],fr[smash_wire::OVERHEAD+smash_wire::RULES_SIZE];
 const size_t m=smash_wire::encode(smash_wire::STATE_REQUEST,linkNextSeq(),p,smash_wire::pack(q,p),fr);
 if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m){linkLastTxMs=millis();++st.requests;}
 st.lastSync=millis();
}
static void startMatch(Game g,uint32_t now){
 st.match.reset();st.server=1;st.winner=0;st.holdUntil=0;st.activeMs=0;st.worldStart=0;st.hockeyLast=now;st.hockeyFinished=false;(void)g;
}
// Recalage complet sur l'etat de la SKR (demarrage de l'ombre, ou apres un ecart signale).
static void adoptScores(const smash_wire::Telemetry&t,uint32_t now){
 st.match.points[0]=t.score1;st.match.points[1]=t.score2;st.match.sets[0]=t.sets1;st.match.sets[1]=t.sets2;st.match.setIndex=t.setIndex;
 st.match.betweenSets=t.betweenSets!=0;st.match.over=(t.flags&smash_wire::TF_MATCH_OVER)!=0;st.server=t.server;st.holdUntil=0;
 st.activeMs=t.secondsLeft&&cfg.hockeyMs>uint32_t(t.secondsLeft)*1000u?cfg.hockeyMs-uint32_t(t.secondsLeft)*1000u:0;st.hockeyLast=now;
 st.hockeyFinished=st.match.over;st.diffSince=0;
}
static void adopt(const smash_wire::Telemetry&t,uint32_t now){
 st.sel.stage=Stage(t.menu<=4?t.menu:0);st.sel.active=Game(t.game<3?t.game:0);st.sel.selected=Game(t.selGame<3?t.selGame:0);
 st.sel.players=t.players;st.sel.level=t.aiLevel;st.sel.service=t.menuService!=0;st.sel.since=now;
 st.match.points[0]=t.score1;st.match.points[1]=t.score2;st.match.sets[0]=t.sets1;st.match.sets[1]=t.sets2;st.match.setIndex=t.setIndex;
 st.match.betweenSets=t.betweenSets!=0;st.match.over=(t.flags&smash_wire::TF_MATCH_OVER)!=0;st.server=t.server;st.holdUntil=0;
 st.activeMs=t.secondsLeft&&cfg.hockeyMs>uint32_t(t.secondsLeft)*1000u?cfg.hockeyMs-uint32_t(t.secondsLeft)*1000u:0;st.hockeyLast=now;
 st.hockeyFinished=st.match.over;st.diffSince=0;st.synced=true;
}
static uint16_t secondsLeft(){
 if(st.sel.active!=HOCKEY)return 0;
 return st.activeMs>=cfg.hockeyMs?0:uint16_t((cfg.hockeyMs-st.activeMs+999)/1000);
}
static void resetToMenu(uint32_t now){   // 5d : demarrage propre sur CHOIX_JEU
 st.sel.stage=CHOOSE_GAME;st.sel.choosingLevel=false;st.sel.service=false;st.sel.since=now;
 st.match.reset();st.server=1;st.winner=0;st.holdUntil=0;st.activeMs=st.worldStart=0;st.hockeyFinished=false;
 sendMenu(smash_wire::MA_SHOW_MENU);linkSendText("MENU : origine faite, retour sur CHOIX_JEU");
}
static void onHello(const smash_wire::Hello&h){
 if(h.skrMs<st.lastHelloMs)st.prevRef=false;   // la SKR a redemarre : prochaine origine = retour au menu
 st.lastHelloMs=h.skrMs;
 cfg.target=h.matchTarget>=2?h.matchTarget:11;cfg.setsToWin=h.setsToWin==1?1:2;cfg.hockeyMs=uint32_t(h.hockeySeconds?h.hockeySeconds:180)*1000u;cfg.filmGame=h.filmGame;
}
static void onMenuInput(uint8_t bits,uint16_t dirCode,uint32_t now){
 if(!st.synced){linkSendText("MENU recu mais ombre pas encore synchronisee (pas de telemetrie)");return;}
 const Action a=st.sel.input(bits&1,(bits&2)!=0,(bits&4)!=0,now,dirCode==0xFFFF?-1:1);
 if(a==SHOW_MENU){st.match.reset();st.server=1;st.holdUntil=0;}
 else if(a==START_MATCH)startMatch(st.sel.active,now);
 if(a==ENTER_SERVICE){if(st.master){sendRequest(smash_wire::REQ_SERVICE,smash_wire::MA_ENTER_SERVICE);linkSendText("MENU : entree SERVICE demandee a la SKR");}}
 else sendMenu(uint8_t(a));   // reponse a chaque entree, meme sans effet : la SKR sait que l'ESP32 a bien recu
 st.menuDiffSince=0;
#ifdef DEBUG_UART_LINK   // trace detaillee du menu (desactivee par defaut)
 {char msg[80];snprintf(msg,sizeof(msg),"MENU recu%s%s%s -> action=%u etape=%u jeu=%u joueurs=%u maitre=%u",(bits&1)?(dirCode==0xFFFF?" CRAN-":" CRAN+"):"",(bits&2)?" J1":"",(bits&4)?" J2":"",
   unsigned(a),unsigned(st.sel.stage),unsigned(st.sel.selected),unsigned(st.sel.players),unsigned(st.master));linkSendText(msg);}
#endif
 // Etape 5c : service. Le bouton du serveur (ou du joueur solo) lance la balle si la SKR attend le service.
 if(st.master&&st.sel.stage==PLAYING&&(st.lastFlags&smash_wire::TF_WAIT_SERVE)&&!st.holdUntil&&!st.match.over&&!st.match.betweenSets){
  const uint8_t who=st.sel.players==1?1:st.sel.players==3?2:st.server;
  if((who==1&&(bits&2))||(who==2&&(bits&4))){
   // Service oriente par le mouvement de la raquette du serveur (vitesse mesuree sur la telemetrie) :
   // raquette qui monte -> balle qui part vers le haut, angle max 0,35 rad comme avant, zone morte 0,22 rad.
   // Raquette immobile : angle au hasard entre 0,22 et 0,35 rad.
   const float v=st.padV[who-1],vmax=aiGeoOk&&aiGeo.paddleSpeed?float(aiGeo.paddleSpeed):48000.f;
   float a;
   if(fabsf(v)<.05f*vmax)a=float(aiRandom(22,35))*.01f*(aiRandom(0,1)?1.f:-1.f);
   else{a=fmaxf(-1.f,fminf(1.f,v/vmax))*.35f;if(fabsf(a)<.22f)a=(a<0?-1.f:1.f)*.22f;}
   st.serveAngle=int16_t(lroundf(a*1000.f));st.servePct=rallyPct(0);
   sendRules(smash_wire::RR_SERVE,who);
  }
 }
}
static void onTestRequest(uint8_t req){   // commande ESPREQ tapee sur l'USB de la SKR : l'ESP32 renvoie la demande
 static const char*const N[]={"?","HOME","ARM","PAUSE","RESUME","STOP","SERVICE","MENU"};
 if(req<smash_wire::REQ_HOME||req>smash_wire::REQ_MENU)return;
 sendRequest(req,smash_wire::MA_NONE);
 char msg[48];snprintf(msg,sizeof(msg),"STATE_REQUEST %s envoyee a la SKR",N[req]);linkSendText(msg);
}
static void onMatchStart(uint8_t game,uint8_t players,uint32_t now){   // firmware FILM : partie lancee par la SKR
 if(!st.synced)return;
 st.sel.selected=st.sel.active=Game(game<3?game:0);st.sel.players=players;st.sel.stage=INTRO;st.sel.since=now;startMatch(st.sel.active,now);
}
static void sendLed(uint8_t kind,uint8_t side,float u){
 if(!st.master)return;
 if(u<0)u=0;if(u>1)u=1;
 smash_wire::LedHit l;l.kind=kind;l.side=side;l.permille=uint16_t(u*1000.f+.5f);
 uint8_t p[smash_wire::LED_HIT_SIZE],fr[smash_wire::OVERHEAD+smash_wire::LED_HIT_SIZE];
 const size_t m=smash_wire::encode(smash_wire::LED,linkNextSeq(),p,smash_wire::pack(l,p),fr);
 if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m)linkLastTxMs=millis();
}
// BALL_EVENT -> effet LED (5d). Fractions le long des axes a partir des courses recues dans HELLO.
static void onBallLed(const smash_wire::BallEvent&b,const smash_wire::Hello&g){
 const float ySpan=float(g.upper[1]-g.lower[1]),zSpan=float(g.upper[2]-g.lower[2]);
 const float fx=ySpan>0?float(b.ballY-g.lower[1])/ySpan:.5f,fz=zSpan>0?float(b.ballZ-g.lower[2])/zSpan:.5f;
 if(b.kind==smash_wire::BE_HIT||b.kind==smash_wire::BE_POST){
  const uint8_t kind=b.kind==smash_wire::BE_POST?3:b.side;
  if(b.side==1)sendLed(kind,0,1.f-fz);else sendLed(kind,2,fz);
 }else if(b.kind==smash_wire::BE_WALL){
  if(b.side==1)sendLed(3,1,fx);else sendLed(3,3,1.f-fx);
 }
}
// Etape 6 : ARM_IMPACT. Des que la balle part vers une ligne de frappe, la loi de renvoi (cos/sin de l'angle,
// fidele a SafePlay::rebound) et le fond de course de la sortie sont envoyes a la SKR, qui decide seule au choc.
static int8_t armHeading=0;static uint32_t armSent=0,armLate=0;
static void sendArm(uint8_t side,const smash_wire::Telemetry&t){
 static smash_wire::ArmImpact lut;static bool built=false;
 if(!built){
  for(uint8_t i=0;i<smash_wire::ARM_POINTS;++i){const float ang=(-1.f+float(i)/8.f)*1.04f;lut.cosQ[i]=int16_t(lroundf(cosf(ang)*10000.f));lut.sinQ[i]=int16_t(lroundf(sinf(ang)*10000.f));}
  lut.dzCos=int16_t(lroundf(cosf(.22f)*10000.f));lut.dzSin=int16_t(lroundf(sinf(.22f)*10000.f));built=true;
 }
 lut.side=side;lut.exitY=side==1?aiGeo.lower[1]:aiGeo.upper[1];lut.speedPct=shadow::rallyPct(t.rally);
 uint8_t p[smash_wire::ARM_IMPACT_SIZE],fr[smash_wire::OVERHEAD+smash_wire::ARM_IMPACT_SIZE];
 const size_t m=smash_wire::encode(smash_wire::ARM_IMPACT,linkNextSeq(),p,smash_wire::pack(lut,p),fr);
 if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m){linkLastTxMs=millis();++armSent;}
 const float plane=float(side==1?aiGeo.planeLeft:aiGeo.planeRight);
 if(t.cmdVy&&fabsf((plane-float(t.pos[1]))/float(t.cmdVy))<.1f)++armLate;   // moins de 100 ms avant l'arrivee
}
static void onPoint(uint8_t player,uint32_t now){   // meme logique que astraPoint() de la SKR
 if(!st.synced||player<1||player>2)return;
 Result r=Result::Point;
 if(st.sel.active==HOCKEY){if(st.match.points[player-1]==65535)r=Result::Overflow;else{++st.match.points[player-1];}}
 else r=st.match.award(player);
 if(r==Result::Ignored||r==Result::Overflow)return;
 st.server=uint8_t(3-player);st.worldStart=st.activeMs;   // faille STRANGE : monde normal apres un point
 if(r==Result::Match){st.holdUntil=now+5000;st.winner=player;}
 else if(r==Result::Set){st.holdUntil=now+3200;st.winner=player;}
 else {st.holdUntil=now+(st.sel.active==HOCKEY?960:950);st.winner=0;}
 sendRules(r==Result::Match?smash_wire::RR_MATCH:r==Result::Set?smash_wire::RR_SET:smash_wire::RR_POINT,player);
}
static void tick(const smash_wire::Telemetry&t,uint32_t now){
 const bool film=t.aiFilm!=0;
 // Intro interrompue (pause, defaut, origine) : elle recommence au debut, comme sur la SKR.
 if(st.sel.stage==INTRO&&(t.state==smash_wire::ST_PAUSED||t.state==smash_wire::ST_FAULT||!(t.flags&smash_wire::TF_REFERENCED)))st.sel.since=now;
 if(st.sel.tick(now))sendMenu(smash_wire::MA_NONE);   // fin de l'intro : la partie commence
 // Chrono HOCKEY : tourne en partie (balle lancee ou non), s'arrete en pause, defaut, fin de match.
 st.lastFlags=t.flags;
 {const uint32_t dt=now-st.padPrevAt;   // vitesse des raquettes (pas/s), lissee, pour le service oriente
  if(st.padPrevAt&&dt>0&&dt<100)for(int k=0;k<2;++k){const float v=float(t.pos[k?3:0]-st.padPrev[k])*1000.f/float(dt);st.padV[k]=st.padV[k]*.5f+v*.5f;}
  st.padPrev[0]=t.pos[0];st.padPrev[1]=t.pos[3];st.padPrevAt=now;}
 {const int8_t h=t.cmdVy<0?1:t.cmdVy>0?2:0;   // etape 6 : nouvelle direction de la balle -> ARM_IMPACT
  if(st.master&&aiGeoOk&&st.sel.stage==PLAYING&&h&&h!=armHeading)sendArm(uint8_t(h),t);
  armHeading=h;}
 {const uint32_t d=now-st.hockeyLast;st.hockeyLast=now;
  const bool playing=st.sel.stage==PLAYING&&t.state==smash_wire::ST_PLAYING;
  const bool moving=playing&&!(t.flags&(smash_wire::TF_WAIT_SERVE|smash_wire::TF_REPOSITION))&&!st.holdUntil&&!st.match.over;
  const bool runs=st.sel.active==HOCKEY?(playing&&!st.match.over&&!st.hockeyFinished):moving;
  if(runs)st.activeMs+=d>100?100:d;
  if(!playing)st.worldStart=st.activeMs;   // comme gameSession.normalWorld() de la SKR hors partie
  if(st.sel.active==HOCKEY&&st.sel.stage==PLAYING&&st.activeMs>=cfg.hockeyMs&&!st.match.over){
   st.hockeyFinished=true;st.match.over=true;st.holdUntil=now+5000;st.winner=st.match.points[0]==st.match.points[1]?0:st.match.points[0]>st.match.points[1]?1:2;
   sendRules(smash_wire::RR_HOCKEY_END,0);st.sel.stage=RESULTS;st.sel.since=now;sendMenu(smash_wire::MA_NONE);}}   // la SKR passe aux resultats meme en FILM
 // Fin de la pause apres un point : set suivant, ou relance FILM.
 if(st.holdUntil&&int32_t(now-st.holdUntil)>=0){
  st.holdUntil=0;
  if(st.match.betweenSets&&!st.match.over){if(st.match.nextSet()){st.winner=0;sendRules(smash_wire::RR_NEXT_SET,0);}}
  else if(st.match.over&&film){st.sel.stage=INTRO;st.sel.since=now;startMatch(st.sel.active,now);}   // FILM : la SKR relance seule
 }
 if(st.match.over&&!film&&st.sel.stage!=RESULTS&&t.state!=smash_wire::ST_PAUSED&&t.state!=smash_wire::ST_FAULT){st.sel.stage=RESULTS;st.sel.since=now;sendMenu(smash_wire::MA_NONE);}
 if(st.master&&(st.sel.stage==PLAYING||st.sel.stage==INTRO||st.sel.stage==RESULTS)&&uint32_t(now-st.lastSync)>=100)sendRules(smash_wire::RR_SYNC,0);   // 5c : horloge et score
}
static void compare(const smash_wire::Telemetry&t,uint32_t now){
 char d[90];int n=0;
#define SH_CMP(name,esp,skr) if(int(esp)!=int(skr)&&n<70)n+=snprintf(d+n,sizeof(d)-n," %s=%d/%d",name,int(esp),int(skr));
 SH_CMP("ETAPE",st.sel.stage,t.menu)SH_CMP("JEU",st.sel.active,t.game)SH_CMP("CHOIX",st.sel.selected,t.selGame)
 SH_CMP("JOUEURS",st.sel.players,t.players)SH_CMP("SERVICE_MENU",st.sel.service,t.menuService)
 // Menu : l'ESP32 est maitre -> en cas d'ecart durable, il renvoie son etat (la SKR ne decide plus du menu).
 if(st.master){
  if(!n)st.menuDiffSince=0;
  else if(!st.menuDiffSince)st.menuDiffSince=now|1;
  else if(uint32_t(now-st.menuDiffSince)>=500){
   ++st.resends;st.menuDiffSince=now|1;sendMenu(smash_wire::MA_NONE);
   char msg[smash_wire::ESP_TEXT_MAX];snprintf(msg,sizeof(msg),"MENU RENVOYE (ESP/SKR)%s",d);linkSendText(msg);
  }
  n=0;d[0]=0;
 }
 if(st.sel.stage==PLAYING||st.sel.stage==RESULTS||st.sel.stage==INTRO){
  SH_CMP("J1",st.match.points[0]>255?255:st.match.points[0],t.score1)SH_CMP("J2",st.match.points[1]>255?255:st.match.points[1],t.score2)
  SH_CMP("SETS_J1",st.match.sets[0],t.sets1)SH_CMP("SETS_J2",st.match.sets[1],t.sets2)SH_CMP("AU_SERVICE",st.server,t.server)
  SH_CMP("FIN",st.match.over,(t.flags&smash_wire::TF_MATCH_OVER)!=0)
  if(st.sel.active==HOCKEY){const int a=secondsLeft(),b=t.secondsLeft;if(abs(a-b)>2&&n<70)n+=snprintf(d+n,sizeof(d)-n," CHRONO=%d/%d",a,b);}
 }
#undef SH_CMP
 ++st.compares;
 if(!n){if(st.diffSince){st.diffSince=0;}return;}
 if(!st.diffSince){st.diffSince=now|1;strncpy(st.lastDiff,d,sizeof(st.lastDiff)-1);return;}
 if(uint32_t(now-st.diffSince)<800)return;
 ++st.mismatches;
 char msg[smash_wire::ESP_TEXT_MAX];snprintf(msg,sizeof(msg),st.master?"ECART (ESP/SKR)%s -> score renvoye":"ECART (ESP/SKR)%s -> recale",d);linkSendText(msg);st.diffSince=0;
 if(st.master)sendRules(smash_wire::RR_SYNC,0);else adopt(t,now);   // 5c : l'ESP32 est maitre du score -> il le renvoie
}
static void onTelemetry(const smash_wire::Telemetry&t){
 const uint32_t now=millis();
 if(!st.synced){adopt(t,now);
  st.master=t.aiFilm==0;
  if(st.master){sendMenu(smash_wire::MA_NONE);linkSendText("MENU ET REGLES : ESP32 MAITRE");}
  else linkSendText("OMBRE REGLES ACTIVE (FILM : menu sur la SKR)");
  return;}
 {const bool ref=(t.flags&smash_wire::TF_REFERENCED)!=0;   // 5d : origine terminee -> menu CHOIX_JEU (hors FILM)
  if(ref&&!st.prevRef&&st.master)resetToMenu(now);
  st.prevRef=ref;}
 tick(t,now);compare(t,now);
#ifdef DEBUG_UART_LINK   // bilan "OMBRE OK" toutes les 10 s (desactive par defaut)
 if(uint32_t(now-st.lastReport)>=10000){st.lastReport=now;
  char msg[smash_wire::ESP_TEXT_MAX];snprintf(msg,sizeof(msg),"OMBRE OK comparaisons=%lu ecarts=%lu menu_renvois=%lu demandes=%lu arm=%lu arm_tardifs=%lu",(unsigned long)st.compares,(unsigned long)st.mismatches,(unsigned long)st.resends,(unsigned long)st.requests,(unsigned long)armSent,(unsigned long)armLate);linkSendText(msg);}
#endif
}
}  // namespace shadow
static void linkTask(void*){
 static smash_wire::Frame f;
 for(;;){
  ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(2));
  const int64_t t0=esp_timer_get_time();
  static uint8_t rx[256];int budget=8;size_t got=0,k=0;
  for(;;){
   if(k>=got){if(budget--<=0)break;const int av=skr.available();if(av<=0)break;got=skr.read(rx,size_t(av)>sizeof(rx)?sizeof(rx):size_t(av));k=0;if(!got)break;}   // lecture par blocs
   if(!linkParser.push(rx[k++],f))continue;
   switch(f.type){
    case smash_wire::LEGACY_STATE:
     if(xStreamBufferSend(linkRx,f.data,f.len,0)!=f.len)++linkDropped;
     break;
    case smash_wire::TELEMETRY:{
     smash_wire::Telemetry t;
     if(smash_wire::unpack(f.data,f.len,t)){portENTER_CRITICAL(&linkMux);linkShared.tel=t;linkShared.telAtMs=millis();++linkShared.telCount;portEXIT_CRITICAL(&linkMux);aiStep(t);shadow::onTelemetry(t);}   // etape 4 : IA ; etape 5a : ombre des regles
     else{portENTER_CRITICAL(&linkMux);++linkShared.badPayload;portEXIT_CRITICAL(&linkMux);}
     break;}
    case smash_wire::BALL_EVENT:case smash_wire::INPUT_EVENT:case smash_wire::FAULT_EVENT:case smash_wire::HELLO:{
     if(f.type==smash_wire::HELLO){smash_wire::Hello h;if(smash_wire::unpack(f.data,f.len,h)){aiGeo=h;aiGeoOk=true;shadow::onHello(h);}}   // geometrie de l'IA, regles
     if(f.type==smash_wire::BALL_EVENT){smash_wire::BallEvent b;if(smash_wire::unpack(f.data,f.len,b)){if(b.kind==smash_wire::BE_POINT)shadow::onPoint(b.side,millis());if(aiGeoOk)shadow::onBallLed(b,aiGeo);}}   // 5d : LED
     if(f.type==smash_wire::INPUT_EVENT){smash_wire::InputEvent i;if(smash_wire::unpack(f.data,f.len,i)){
      if(i.kind==smash_wire::IN_MENU)shadow::onMenuInput(i.button,i.heldMs,millis());
      else if(i.kind==smash_wire::IN_MATCH_START)shadow::onMatchStart(i.button,uint8_t(i.heldMs),millis());
      else if(i.kind==smash_wire::IN_TEST_REQUEST)shadow::onTestRequest(i.button);}}
     LinkEvt e;e.type=f.type;e.len=f.len>sizeof(e.data)?uint8_t(sizeof(e.data)):f.len;memcpy(e.data,f.data,e.len);
     if(!linkEvents||xQueueSend(linkEvents,&e,0)!=pdTRUE)++linkDropped;
     portENTER_CRITICAL(&linkMux);++linkShared.evtCount;portEXIT_CRITICAL(&linkMux);
     break;}
    default:break;
   }
  }
  linkFrames=linkParser.stats.frames;linkCrc=linkParser.stats.crcErrors;
  // Etape 3 : HEARTBEAT si rien d'autre n'est parti vers la SKR depuis 20 ms (watchdog SKR a 80 ms).
  // Envoye d'ici (coeur 1, reveil toutes les 2 ms au plus tard) : une boucle d'affichage lente ne le retarde pas.
  {const uint32_t ms=millis();
   if(uint32_t(ms-linkLastTxMs)>=20){uint8_t hb[smash_wire::OVERHEAD];const size_t m=smash_wire::encode(smash_wire::HEARTBEAT,linkNextSeq(),nullptr,0,hb);
    if(skr.availableForWrite()>=int(m)&&skr.write(hb,m)==m){linkLastTxMs=ms;++linkHeartbeats;}}}
  const uint32_t us=uint32_t(esp_timer_get_time()-t0);if(us>linkTaskMaxUs)linkTaskMaxUs=us;
 }
}
// Charge processeur : un temporisateur materiel (2 kHz) regarde quelle tache tourne sur chaque coeur.
// Tache "IDLE" = coeur libre. Pourcentage = echantillons occupes / echantillons, sur la fenetre du journal (2 s).
static hw_timer_t*loadTimer=nullptr;
static TaskHandle_t loadIdle[2]={nullptr,nullptr};
static volatile uint32_t loadBusy[2]={0,0},loadTicks=0;
static portMUX_TYPE loadMux=portMUX_INITIALIZER_UNLOCKED;
static void IRAM_ATTR loadSample(){
 portENTER_CRITICAL_ISR(&loadMux);
 for(int c=0;c<2;++c)if(xTaskGetCurrentTaskHandleForCPU(c)!=loadIdle[c])++loadBusy[c];
 ++loadTicks;
 portEXIT_CRITICAL_ISR(&loadMux);
}
static void loadMonitorBegin(){
 loadIdle[0]=xTaskGetIdleTaskHandleForCPU(0);loadIdle[1]=xTaskGetIdleTaskHandleForCPU(1);
 loadTimer=timerBegin(3,80,true);            // 1 MHz
 timerAttachInterrupt(loadTimer,&loadSample,true);
 timerAlarmWrite(loadTimer,500,true);        // 2 kHz
 timerAlarmEnable(loadTimer);
}
static uint32_t loopGapMaxUs=0;
static const char*linkButtonName(uint8_t b){return b==smash_wire::BTN_1P?"1P":b==smash_wire::BTN_2P?"2P":b==smash_wire::BTN_MODE?"MODE":b==smash_wire::BTN_SELECT?"SELECT":"?";}
static void linkEventsLog(){
 if(!linkEvents)return;
 LinkEvt e;
 for(int n=0;n<16&&xQueueReceive(linkEvents,&e,0)==pdTRUE;++n){
  using namespace smash_wire;
  if(e.type==BALL_EVENT){BallEvent b;if(!unpack(e.data,e.len,b))continue;
   static const char*const K[]={"?","LIGNE","FRAPPE","POTEAU","SORTIE","SORTIE_FINIE","POINT","MUR","REFUSE"};
   Serial.printf("SKR> BALLE %s cote=%u Y=%ld Z=%ld J1=%ld J2=%ld echange=%u t=%lu\n",K[b.kind<=8?b.kind:0],b.side,(long)b.ballY,(long)b.ballZ,(long)b.padJ1,(long)b.padJ2,b.rally,(unsigned long)b.skrMs);}
  else if(e.type==INPUT_EVENT){InputEvent i;if(!unpack(e.data,e.len,i)||i.kind>IN_LONG)continue;
   Serial.printf("SKR> BOUTON %s %s (%u ms)\n",linkButtonName(i.button),i.kind==IN_PRESS?"APPUI":i.kind==IN_RELEASE?"RELACHE":"APPUI LONG",unsigned(i.heldMs));}
  else if(e.type==FAULT_EVENT){FaultEvent d;if(!unpack(e.data,e.len,d))continue;
   Serial.printf("SKR> DEFAUT %s\n",d.text);}
  else if(e.type==smash_wire::HELLO){Hello h;if(!unpack(e.data,e.len,h))continue;
   static uint32_t helloLogged=0;if(helloLogged&&millis()-helloLogged<60000)continue;helloLogged=millis()|1;   // une fois par minute
   Serial.printf("SKR> HELLO protocole=%u compile=%s table=%ux%u mm raquette=%u mm LED=%u courses J1=%ld..%ld Y=%ld..%ld Z=%ld..%ld J2=%ld..%ld\n",h.protocol,h.build,h.tableWidthMm,h.tableHeightMm,h.paddleMm,h.stripLeds,
    (long)h.lower[0],(long)h.upper[0],(long)h.lower[1],(long)h.upper[1],(long)h.lower[2],(long)h.upper[2],(long)h.lower[3],(long)h.upper[3]);}
 }
}
static void linkDiagLog(uint32_t local){
 static uint32_t last=0,lastTel=0;
 if(local-last<2000)return;
 const uint32_t span=local-last;last=local;
 LinkShared s;portENTER_CRITICAL(&linkMux);s=linkShared;portEXIT_CRITICAL(&linkMux);
 const uint32_t hz=(s.telCount-lastTel)*1000/(span?span:1);lastTel=s.telCount;
 uint32_t b0,b1,tk;portENTER_CRITICAL(&loadMux);b0=loadBusy[0];b1=loadBusy[1];tk=loadTicks;loadBusy[0]=loadBusy[1]=0;loadTicks=0;portEXIT_CRITICAL(&loadMux);
 const uint32_t c0=tk?b0*100/tk:0,c1=tk?b1*100/tk:0;
 const uint32_t taskUs=linkTaskMaxUs;linkTaskMaxUs=0;
 static const char*const ST[]={"DEMARRAGE","ORIGINE","PRET","JEU","PAUSE","SERVICE","DEFAUT"};
 Serial.printf("LIEN ESP32 TRAMES=%lu CRC=%lu PERDUES=%lu TELEM_HZ=%lu TELEM_AGE_MS=%lu EVT=%lu ETAT_SKR=%s BOUCLE_SKR_MAX_MS=%u | CHARGE_C0=%lu%% CHARGE_C1=%lu%% BOUCLE_MAX_MS=%lu LIEN_TACHE_MAX_US=%lu COEUR_AFFICHAGE=%d\n",
  (unsigned long)linkFrames,(unsigned long)linkCrc,(unsigned long)linkDropped,(unsigned long)hz,(unsigned long)(s.telCount?local-s.telAtMs:0),(unsigned long)s.evtCount,
  ST[s.tel.state<=6?s.tel.state:0],unsigned(s.tel.loopMaxUs/1000),(unsigned long)c0,(unsigned long)c1,(unsigned long)(loopGapMaxUs/1000),(unsigned long)taskUs,xPortGetCoreID());
 {smash_wire::EspDiag d;d.loadC0=uint8_t(c0);d.loadC1=uint8_t(c1);d.telemHz=uint16_t(hz);d.loopMaxMs=uint16_t(loopGapMaxUs/1000);
  d.linkTaskMaxUs=uint16_t(taskUs>65535?65535:taskUs);d.frames=linkFrames;d.crcErrors=linkCrc;d.dropped=linkDropped;
  uint8_t p[smash_wire::ESP_DIAG_SIZE],fr[smash_wire::OVERHEAD+smash_wire::ESP_DIAG_SIZE];
  const size_t m=smash_wire::encode(smash_wire::ESP_DIAG,linkNextSeq(),p,smash_wire::pack(d,p),fr);
  if(skr.availableForWrite()>=int(m)&&skr.write(fr,m)==m)linkLastTxMs=millis();}   // vers la SKR : visible dans VIVANT sans brancher l'ESP32 en USB
 loopGapMaxUs=0;
}
static bool audioReady=false;static bool radiosOff=false;static bool panelReady=false;static bool presentationStarted=false;static uint8_t presentedPhase=SYNC;static uint32_t presentedSession=0;
static const uint16_t WHITE=0xFFFF,RED=0xE061,YELLOW=0xFDA1,BLUE=0x05BF,AMBER=0xFBE0;
static bool frame(const Animation&a,uint32_t elapsed){
 const Frame&f=a.frames[(elapsed/a.duration_ms)%a.count];
 if(f.offset>sizeof(animationData)||f.byte_length>sizeof(animationData)-f.offset)return false;
 return drawFrame(animationData+f.offset,f.byte_length,[](uint16_t x,uint16_t y,uint16_t c){panel->drawPixel(x,y,c);});
}
static bool pinFrame(const smash_pinball::Animation&a,uint32_t elapsed,int player=0,bool once=false){
 uint16_t n=once?min(uint32_t(a.count-1),elapsed*uint32_t(a.count)/960):(elapsed/a.frame_ms)%a.count;
 // The source gallery alternates players; a live celebration stays with its winner.
 if(player)n=uint16_t((player==2?32:0)+(elapsed/a.frame_ms)%32);
 const smash_pinball::Frame&f=a.frames[n];
 if(f.offset>sizeof(pinballData)||f.bytes>sizeof(pinballData)-f.offset)return false;
 return drawFrame(pinballData+f.offset,f.bytes,[](uint16_t x,uint16_t y,uint16_t c){panel->drawPixel(x,y,c);});
}
static void label(const char*s,int y,uint16_t color,uint8_t scale=1,int left=0,int right=128){
 panel->setTextWrap(false);panel->setTextSize(scale);panel->setTextColor(color);
 int x=left+(right-left-int(strlen(s))*6*scale)/2;if(x<left)x=left;
 panel->setCursor(x,y);panel->print(s);
}
static void message(const char*a,const char*b,uint16_t c){panel->fillScreen(0);label(a,3,c);label(b,19,WHITE);}
static void footer(const State&s,int left=29,int right=99){
 char text[24];snprintf(text,sizeof(text),"%u:%u M%u:%u",s.score1,s.score2,s.sets1,s.sets2);
 if(int(strlen(text))*6>right-left)snprintf(text,sizeof(text),"%u:%u",s.score1,s.score2);
 panel->fillRect(left,25,right-left,7,0);label(text,25,WHITE,1,left,right);
}
static void scores(const State&s,uint32_t now,bool bumper=false){
 frame(score,now);panel->fillRect(27,0,75,32,0);
 if(bumper){panel->drawCircle(33,17,5,RED);panel->drawCircle(64,17,5,AMBER);panel->drawCircle(95,17,5,BLUE);}
 char a[6],b[6];snprintf(a,sizeof(a),"%u",s.score1);snprintf(b,sizeof(b),"%u",s.score2);
 uint8_t scale=s.score1<100&&s.score2<100?2:1;
 panel->setTextSize(scale);panel->setTextColor(WHITE);panel->setCursor(59-strlen(a)*6*scale,9);panel->print(a);
 panel->setTextSize(1);panel->setCursor(61,10);panel->print(':');
 panel->setTextSize(scale);panel->setCursor(70,9);panel->print(b);
 panel->setTextSize(1);panel->setTextColor(RED);panel->setCursor(31,0);panel->print(s.mode==3?"IA":"J1");
 panel->setTextColor(YELLOW);panel->setCursor(83,0);panel->print(s.mode==1?"IA":"J2");
 char status[16];snprintf(status,sizeof(status),"M%u:%u S%u",s.sets1,s.sets2,s.server);label(status,25,WHITE,1,29,99);
 // Top middle shows placement / next server or a set/match point warning.
 if((s.flags&(MATCH_POINT|SET_POINT))&&!(s.flags&REPOSITION))label(s.flags&MATCH_POINT?"MATCH":"SET",0,AMBER,1,44,82);
 else if(s.flags&WAIT_SERVE)label(s.flags&REPOSITION?"PLACE":"PRET",0,BLUE,1,44,82);
}
static void celebration(const State&s,uint32_t elapsed,bool champion){
 int player=s.winner==2?2:1,left=player==1?28:0,right=player==1?128:101;
 pinFrame(champion?smash_pinball::champion:smash_pinball::jackpot,elapsed,player);
 // Keep the approved ghost, border and particles; fit live text above the footer.
 panel->fillRect(left+2,1,right-left-4,30,0);
 label(player==1?(champion?"J1 MATCH":"J1 MANCHE"):(champion?"J2 MATCH":"J2 MANCHE"),1,player==1?RED:YELLOW,1,left,right);
 label(champion?"CHAMPION":"JACKPOT",10,champion?WHITE:YELLOW,2,left,right);
 footer(s,left+2,right-2);
}
static void bonus(const State&s,uint32_t elapsed){
 pinFrame(smash_pinball::bonus,elapsed);
 // No multiplier: the bonus rewards the rally visually, never adds extra points.
 panel->fillRect(29,9,70,23,0);char n[8];snprintf(n,sizeof(n),"%u",s.rally);label(n,9,YELLOW,2,29,99);footer(s);
}
static void selection(const State&s,uint32_t elapsed){
  frame(score,elapsed);panel->fillRect(27,0,75,32,0);
  label(s.selectedMode==1?"SOLO J1":s.selectedMode==3?"SOLO J2":"2 JOUEURS",1,s.selectedMode==3?YELLOW:s.selectedMode==1?RED:WHITE,1,29,99);
  label("MODE = CHOIX",12,BLUE);
  label(s.selectedMode==1?"J1 DEMARRER":s.selectedMode==3?"J2 DEMARRER":"J1/J2 START",23,WHITE);
}
static void gallery(uint32_t elapsed){
 const uint32_t sceneMs=3200;uint8_t scene=(elapsed/sceneMs)%10;uint32_t t=elapsed%sceneMs;
 State sample;sample.score1=10;sample.score2=10;sample.sets1=1;sample.sets2=1;sample.rally=8;sample.flags=WAIT_SERVE;sample.mode=2;
 switch(scene){
 case 0:frame(accueil,t);break;
 case 1:scores(sample,t);break;
 case 2:pinFrame(smash_pinball::skill_shot,t);footer(sample);break;
 case 3:scores(sample,t,true);break;
 case 4:bonus(sample,t);break;
 case 5:sample.score1=12;sample.sets1=1;sample.sets2=0;sample.winner=1;celebration(sample,t,false);break;
 case 6:sample.score2=12;sample.winner=2;celebration(sample,t,false);break;
 case 7:sample.score1=12;sample.sets1=2;sample.winner=1;celebration(sample,t,true);break;
 case 8:sample.score2=12;sample.sets2=2;sample.winner=2;celebration(sample,t,true);break;
 default:frame(securite,t);break;
 }
}
#include "strange_display.h"
#include "strange_intro_display.h"
#include "hockey_display.h"
#if SMASH_HOCKEY_TEST
#include "hockey_standalone.h"
#endif
#include "multi_game_display.h"
#include "strange_runtime.h"
#include "hockey_runtime.h"
#if SMASH_TEST
#include "standalone_test.h"
#endif
static void sdProgress(const char*status,unsigned percent){
 if(!panelReady)return;
 char line[20];snprintf(line,sizeof(line),"%s %u%%",status,percent);
 message("SMASH MAKERS",line,YELLOW);panel->flipDMABuffer();
}
#include "sd_update.h"
void setup(){
 Serial.begin(115200);radiosOff=disableRadios();
 if(!radiosOff)Serial.println("ERROR: radio stop failed");
 if(!SMASH_HOCKEY_TEST&&!SMASH_TEST&&!SMASH_STRANGE_TEST&&!SMASH_STRANGE_CHECK){skr.setRxBufferSize(2048);skr.begin(smash_wire::LINK_BAUDRATE,SERIAL_8N1,SKR_RX_PIN,SKR_TX_PIN);transport.begin();
  linkRx=xStreamBufferCreate(2048,1);linkEvents=xQueueCreate(32,sizeof(LinkEvt));xTaskCreatePinnedToCore(linkTask,"smash-link",4096,nullptr,5,&linkHandle,1);skr.onReceive(linkRxNotify);loadMonitorBegin();}
 Serial.println("ETAPE 1: MATRICE");
 HUB75_I2S_CFG cfg(64,32,2);cfg.gpio={R1_PIN,G1_PIN,B1_PIN,R2_PIN,G2_PIN,B2_PIN,A_PIN,B_PIN,C_PIN,D_PIN,E_PIN,LAT_PIN,OE_PIN,CLK_PIN};
 cfg.double_buff=true;cfg.clkphase=CLOCK_PHASE;cfg.driver=PANEL_DRIVER;cfg.i2sspeed=HUB75_I2S_CFG::HZ_10M;cfg.setPixelColorDepthBits(6);
 panel=new MatrixPanel_I2S_DMA(cfg);panelReady=panel->begin();
 if(panelReady){panel->setBrightness8(DISPLAY_BRIGHTNESS);panel->clearScreen();panel->flipDMABuffer();}
 if(panelReady){message("SMASH MAKERS","DEMARRAGE",WHITE);panel->flipDMABuffer();delay(700);}
#ifdef SD_FW_UPDATE
 sdupdate::run(sdProgress);
#endif
 if(!radiosOff){if(panelReady){message("ERREUR","RADIOS",RED);panel->flipDMABuffer();}return;}
 Serial.println("ETAPE 2: CARTE SD");
 if(SMASH_HOCKEY_TEST)hockeyAssets.begin(sdProgress);
 else if(!SMASH_STRANGE_CHECK){
  strangeAssets.begin(sdProgress);
  if(!SMASH_STRANGE_TEST&&!SMASH_TEST)hockeyAssets.begin(sdProgress);
 }
 if(panelReady){message("SMASH MAKERS","INIT AUDIO",WHITE);panel->flipDMABuffer();}
 Serial.println("ETAPE 3: AUDIO");
 audioReady=audio.begin(&strangeAssets.view(),&hockeyAssets.view());
 if(audioReady){audio.beep(660,200,0);delay(250);}
 if(SMASH_STRANGE_TEST)audio.setGame(makers::STRANGE);
 if(!panelReady||!audioReady)Serial.println("ERROR: matrix/audio initialization; game remains locked");
 Serial.printf("MAKERS V15 JEU SKR / INTRO COMPLETE / SD / AUDIO REDUIT; MATRICE=%d AUDIO=%d SD=%d; WIFI=OFF BT=OFF; core=%d; protocol=9\n",panelReady,audioReady,strangeAssets.view().ready,xPortGetCoreID());
#if SMASH_TEST
 testBegin(millis());
#endif
#if SMASH_HOCKEY_TEST
 hockeyTestBegin(millis());
#endif
}
void loop(){
 if(!radiosOff){delay(10);return;}
#if SMASH_HOCKEY_TEST
 hockeyTestLoop(millis());return;
#endif
 if(SMASH_STRANGE_CHECK){
  static uint32_t last=0;uint32_t t=millis();
  if(t-last>=1000){last=t;if(audioReady)audio.beep(440+220*((t/1000)%3),250,0);}
  if(panelReady){panel->fillScreen(0);panel->fillRect(0,0,42,7,RED);panel->fillRect(43,0,42,7,0x07E0);panel->fillRect(86,0,42,7,BLUE);label("TEST SANS SD",10,WHITE);label(audioReady&&audio.healthy()?"AUDIO OK":"ERREUR AUDIO",23,YELLOW);panel->flipDMABuffer();}
  delay(40);return;
 }
 if(SMASH_STRANGE_TEST){strangeStandalone(millis());return;}
#if SMASH_TEST
 testLoop(millis());return;
#endif
 {static int64_t prev=0;const int64_t n=esp_timer_get_time();if(prev&&uint32_t(n-prev)>loopGapMaxUs)loopGapMaxUs=uint32_t(n-prev);prev=n;}   // temps de boucle max
 gameUsbVolume();
 using namespace smash_link;
 const uint32_t local=millis();transport.poll(linkPort,model,local);
 linkEventsLog();linkDiagLog(local);   // etape 2 : evenements SKR et charge des 2 coeurs
 const uint32_t now=transport.clock.now(local);
 const State &s=transport.state;
 bool needMedia=s.menu==makers::CHOOSE_PLAYERS?s.selectedGame==makers::STRANGE:s.game==makers::STRANGE&&(s.menu==makers::INTRO||s.menu==makers::PLAYING||s.menu==makers::RESULTS);
 bool needHockey=s.menu==makers::CHOOSE_PLAYERS?s.selectedGame==makers::HOCKEY:s.game==makers::HOCKEY&&(s.menu==makers::INTRO||s.menu==makers::PLAYING||s.menu==makers::RESULTS);
 bool mediaReady=(!needMedia||strangeAssets.view().ready)&&(!needHockey||(hockeyAssets.view().ready&&!hockeyPresentationFailed));
 uint8_t resources=(panelReady?MATRIX_READY:0)|(audioReady&&audio.healthy()&&mediaReady?AUDIO_READY:0);
 bool live=transport.online(local);
 bool both=resources==9;
 bool welcomed=live&&transport.clock.locked&&s.phase==WELCOME&&int32_t(now-(s.epoch+WELCOME_MS))>=0;
 bool running=live&&s.phase==RUN;
 // Mute custom media even when a readiness failure returns before drawing.
 audioSync.control(s,live&&both,transport.clock.locked,now,audio);
 strangeAudioControl(s,live&&both,transport.clock.locked,now);
 hockeyAudioControl(s,live&&both,transport.clock.locked,now);
 transport.reply(linkPort,local,resources,both&&presentationStarted&&presentedPhase==s.phase&&presentedSession==s.session&&(welcomed||running));
 if(!both){
  if(panelReady){if(needMedia&&!strangeAssets.view().ready)message("SD STRANGE", "ABSENTE/INVALIDE",RED);else if(needHockey&&(!hockeyAssets.view().ready||hockeyPresentationFailed))message("SD HOCKEY",hockeyPresentationFailed?"ANIMATION INVALIDE":hockeyAssets.error(),RED);else message("ERREUR SORTIE",audio.healthy()?"MATRICE":"AUDIO",RED);panel->flipDMABuffer();}
  delay(10);return;
 }
 static uint32_t rendered=0;
 static uint8_t appliedGame=255;
 static uint8_t appliedVolume=0;   // volume du jeu envoye par la SKR (1..101 = 0..100, 0 = inchange)
 if(live&&s.volume&&s.volume!=appliedVolume){audio.setMasterVolume(s.volume-1);appliedVolume=s.volume;}
 uint8_t wantedGame=(s.menu==makers::CHOOSE_GAME||s.menu==makers::CHOOSE_PLAYERS)?s.selectedGame:s.game;
 if(live&&wantedGame!=appliedGame&&audio.setGame(wantedGame))appliedGame=wantedGame;
 if(uint32_t(local-rendered)<40){delay(1);return;}
 rendered=local;
 auto plan=presentation(s,model,live,transport.clock.locked,now);
 Scene scene=plan.scene;bool syncing=plan.syncing;uint32_t elapsed=plan.age;
 if(SMASH_DEMO&&!transport.sawAny){scene=DEMO;elapsed=local;syncing=false;}
 if(live)panel->setBrightness8(s.matrixBrightness);
 State demo;const State *visualState=&s;
 if(scene==DEMO){demoPlan(elapsed,demo,scene,elapsed);visualState=&demo;}
 const State &v=*visualState;
 if(!multiGameDisplay(s,scene,now))switch(scene){
 case BOOT:frame(accueil,elapsed);break;
 case READY:selection(s,elapsed);break;
 case SCORE:scores(v,now);break;
 case BOUNCE:scores(v,now,true);break;
 case POINT1:frame(point_j1,960+elapsed);footer(v);break;
 case POINT2:frame(point_j2,960+elapsed);footer(v);break;
 case JACKPOT1:case JACKPOT2:celebration(v,elapsed,false);break;
 case CHAMPION1:case CHAMPION2:celebration(v,elapsed,true);break;
 case BONUS:bonus(v,elapsed);break;
 case GO:pinFrame(smash_pinball::skill_shot,elapsed,0,true);footer(v);break;
 case HEAT:frame(securite,elapsed);break;
 case SECURITY:message("SECU ARRET",s.text[0]?s.text:s.flags&HOT?"CHAUFFE":s.flags&TMC_FAULT?"TMC UART":"DEFAUT SKR",RED);break;   // cause precise envoyee par la SKR (ex. ORIGINE Y)
 case PAUSE:message("PAUSE","SMASH MAKERS",YELLOW);break;
 case REFERENCE:if(syncing)message("SYNCHRO","SKR + ESP32",YELLOW);else message("REFERENCE",s.text[0]?s.text:"ZERO / ARM",YELLOW);break;
 case SERVICE_SCREEN:message(s.app==6?"TEST LED":"SERVICE",s.text[0]?s.text:"SKR",BLUE);break;
 case DEMO:gallery(elapsed);break;
 default:message("LIEN SKR",transport.seen?"PERDU":"EN ATTENTE",RED);break;
 }
 panel->flipDMABuffer();
 presentationStarted=true;presentedPhase=s.phase;presentedSession=s.session;
 if((SMASH_DEMO&&!transport.sawAny)||(live&&s.app==3&&s.phase==RUN))audioSync.demo(scene,audio);
 else if(wantedGame==makers::HOCKEY&&hockeyAssets.view().ready){} // Dedicated PCM event stream; no duplicate generic sounds.
 else if(!(s.game==makers::STRANGE&&strangeAssets.view().ready))audioSync.present(s,scene,elapsed,live,transport.clock.locked,now,audio);
 else strangeShortEffects(s,live,transport.clock.locked,now);
}
