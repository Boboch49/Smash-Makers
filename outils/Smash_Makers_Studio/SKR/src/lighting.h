#pragma once
#include <stdint.h>
#include "display_model.h"
#include "led_theme.h"
#ifndef SMASH_STRIP_LEDS
#define SMASH_STRIP_LEDS 60
#endif
namespace smash_lights {
static constexpr unsigned COUNT=SMASH_STRIP_LEDS;
static_assert(COUNT>0&&COUNT<=300,"Supported strip length: 1..300");
struct RGB {uint8_t r,g,b;};
inline int high(int a,int b){return a>b?a:b;}
inline int pulse(int i,int pos,int width){int d=i-pos;if(d<0)d=-d;int v=255-d*255/width;return v>0?v:0;}
inline void render(const smash_link::State&s,smash_display::Scene scene,uint32_t age,uint32_t now,RGB*out){
 using namespace smash_display;using namespace smash_link;
 for(unsigned i=0;i<COUNT;++i){
  int r=i<COUNT/2?14:16,g=i<COUNT/2?1:10,b=1;
  switch(scene){
  case LOST:r=18;g=7;b=0;break;
  case SECURITY:case HEAT:{int p=int((age+800)%3200);int v=40+(p<1600?p:3200-p)*80/1600;r=v;g=0;b=0;break;}
  case PAUSE:r=2;g=6;b=30;break;
  case REFERENCE:case SERVICE_SCREEN:r=18;g=8;b=0;if(s.app==6){unsigned c=(now/1000)%3;r=c==0?100:0;g=c==1?100:0;b=c==2?100:0;}break;
  case BOOT:{int v=pulse(i,int((age/18)%(COUNT+12))-6,8);r=v;g=v*180/255;b=0;break;}
  case READY:r=i<COUNT/2?20:24;g=i<COUNT/2?1:18;b=2;break;
  case GO:{int pos=int(age*(COUNT+12)/960)-6;int v=pulse(i,pos,8);r=0;g=high(5,v*205/255);b=high(6,v*245/255);break;}
  // BOUNCE : dessine plus bas par l effet de frappe (couleurs reglables par jeu).
  case POINT1:case POINT2:{int origin=scene==POINT1?0:COUNT-1;int dist=int(i)-origin;if(dist<0)dist=-dist;int v=high(8,pulse(dist,int(age*COUNT/700),8));r=v;g=scene==POINT2?v*205/255:v/20;b=0;break;}
  case BONUS:r=i<=age*COUNT/700?150:8;g=r*180/255;b=0;break;
  case JACKPOT1:case JACKPOT2:case CHAMPION1:case CHAMPION2:{int dist=int(2*i)-(int(COUNT)-1);if(dist<0)dist=-dist;int v=high(12,pulse(dist,int((age%1800)*(COUNT+10)/1800),9));r=v;g=v*205/255;b=0;break;}
  default:if((s.flags&WAIT_SERVE)&&((s.server==1&&i<COUNT/2)||(s.server==2&&i>=COUNT/2))){r+=10;g+=s.server==2?8:0;}break;
  }
  // Safety/status colours keep priority over all game themes.
  bool themed=s.app==0&&s.phase==RUN&&scene!=SECURITY&&scene!=HEAT&&scene!=PAUSE&&scene!=REFERENCE&&scene!=LOST&&scene!=SERVICE_SCREEN;
  uint8_t game=(s.menu==makers::CHOOSE_GAME||s.menu==makers::CHOOSE_PLAYERS)?s.selectedGame:s.game;
  if(themed&&game==makers::HOCKEY){
    int glow=12+pulse(i,int((now/40)%(COUNT+12))-6,9)/3;
    r=glow/3;g=glow*3/4;b=high(20,glow);
    if(scene==POINT1||scene==POINT2){r=120;g=20;b=10;}
    if(scene==CHAMPION1||scene==CHAMPION2){r=90;g=130;b=160;}
  }else if(themed&&game==makers::STRANGE){
    int p=int((now+s.menuAt)%3600),wave=14+(p<1800?p:3600-p)*30/1800;
    r=wave;g=0;b=s.gameEvent?wave/2:wave/4;
    if(s.gameEvent==2){int v=pulse(i,int((now/25)%(COUNT+12))-6,6);r=high(r,v/2);b=high(b,v/2);}
    if(scene==POINT1||scene==POINT2||s.gameEvent==1){r=high(r,pulse(i,int((now/20)%(COUNT+12))-6,8));b=r/2;}
  }
  // Reglages du Studio (onglet Couleurs LED) : fond, points et effet de frappe / rebond pour chaque jeu.
  const bool playScene=themed&&game<3;
  if(playScene){
    const Theme&t=THEMES[game];
    const bool bgScene=(t.pointMode==2||(scene!=POINT1&&scene!=POINT2))&&scene!=CHAMPION1&&scene!=CHAMPION2&&scene!=JACKPOT1&&scene!=JACKPOT2&&scene!=GO&&scene!=BONUS&&!(game==makers::STRANGE&&s.gameEvent);
    if(t.bgMode==4&&bgScene){
      // Arc-en-ciel qui fait le tour du contour en 4 s (comme la table de la video)
      const uint32_t h=(uint32_t(i)*1536u/COUNT+1536u-(now%4000u)*1536u/4000u)%1536u;const int f=int(h&255);
      switch(h>>8){case 0:r=255;g=f;b=0;break;case 1:r=255-f;g=255;b=0;break;case 2:r=0;g=255;b=f;break;
                   case 3:r=0;g=255-f;b=255;break;case 4:r=f;g=0;b=255;break;default:r=255;g=0;b=255-f;break;}
    }else if(t.bgMode&&bgScene){
      int k=255;
      if(t.bgMode==2){int p=int(now%3200);k=64+(p<1600?p:3200-p)*191/1600;}
      else if(t.bgMode==3){k=high(50,pulse(i,int((now/30)%(COUNT+12))-6,8));}
      r=int((t.bg>>16)&255)*k/255;g=int((t.bg>>8)&255)*k/255;b=int(t.bg&255)*k/255;
    }
    // Luminosite du fond (0..50 %) : la valeur la plus forte du fond vaut ce pourcentage de l'eclat maximal.
    // Fond d'origine (mode 0) pris a ~12 % : 12 % garde son aspect.
    const LiveFx&fx=liveFx();
    if(bgScene&&scene!=POINT1&&scene!=POINT2){
      const int m=t.bgMode==4?255:t.bgMode?high(high(int((t.bg>>16)&255),int((t.bg>>8)&255)),int(t.bg&255)):31;
      if(m>0){const int tgt=int(fx.bgPct)*255/100;r=r*tgt/m;g=g*tgt/m;b=b*tgt/m;}
    }
    if(t.pointMode==2&&(scene==POINT1||scene==POINT2)){
      // Flash blanc de tout le contour, 4 eclairs sur ~1 s (comme la table Atari quand un point est marque)
      const bool on=age<960&&((age/120)%2==0);
      if(on){r=255;g=255;b=255;}else if(age<960){r=g=b=4;}   // entre deux eclairs : contour presque eteint
    }else if(t.pointMode&&(scene==POINT1||scene==POINT2)){
      const uint32_t c=scene==POINT1?t.j1:t.j2;int origin=scene==POINT1?0:COUNT-1;int dist=int(i)-origin;if(dist<0)dist=-dist;
      int v=high(8,pulse(dist,int(age*COUNT/700),8));r=int((c>>16)&255)*v/255;g=int((c>>8)&255)*v/255;b=int(c&255)*v/255;
    }
    const Hit&h=lastHit();const uint8_t kind=h.kind;const uint32_t hitAge=now-h.at;
    if(t.hitMode&&kind&&hitAge<t.hitMs&&!(s.flags&WAIT_SERVE)){
      const uint32_t c=kind==1?t.j1:kind==2?t.j2:t.wall;
      int origin=h.origin>=0&&h.origin<int(COUNT)?h.origin:(kind==1?0:kind==2?int(COUNT)-1:int(COUNT)/2);
      int dist=int(i)-origin;if(dist<0)dist=-dist;
      const int fade=255-int(hitAge*255/t.hitMs);int v=0;
      if(t.hitMode==1)v=pulse(dist,int(hitAge*COUNT/(2u*t.hitMs)),int(fx.width));   // vague qui part du point d impact
      else if(t.hitMode==2)v=fade;                                              // flash de toute la bande
      else{                                                                     // eclat autour du point d impact :
        const int core=pulse(dist,0,int(fx.width))*2;                                 // coeur plein sur la moitie de la largeur
        const uint32_t half=t.hitMs/2;                                          // plein eclat pendant la 1re moitie, puis s eteint
        const int hold=hitAge<half?255:255-int((hitAge-half)*255/(t.hitMs-half));
        v=(core>255?255:core)*hold/255;}
      v=v*int(fx.flashPct)/100;                                                 // puissance des flashs (10..100 %)
      // melange vers la couleur de l effet (bien visible meme sur l arc-en-ciel)
      r+=(int((c>>16)&255)-r)*v/255;g+=(int((c>>8)&255)-g)*v/255;b+=(int(c&255)-b)*v/255;
    }
    if(t.level<100){r=r*t.level/100;g=g*t.level/100;b=b*t.level/100;} // intensite reglee pour ce jeu
  }
  out[i]={uint8_t(r>255?255:r),uint8_t(g>255?255:g),uint8_t(b>255?255:b)};
 }
}
}
