#pragma once
#include <math.h>
namespace SafePlay {
// Largeur des raquettes (mm), reglable depuis le Studio (detection des frappes, limites de course, securites).
#ifndef PADDLE_MM
#define PADDLE_MM 60
#endif
static_assert(PADDLE_MM>=30&&PADDLE_MM<=100,"Largeur raquette : 30..100 mm");
constexpr float stepsPerMm=80, paddleMm=PADDLE_MM,ballMm=20,clearanceMm=5,paddleFaceMm=30;
// Vitesse de trajectoire de la balle = combinaison des deux maxima par axe (sqrt(22000^2+14000^2)).
// Calculee par le Studio a partir des vitesses Y et Z ; valeur par defaut = valeur validee.
#ifndef BALL_SPEED_STEPS
#define BALL_SPEED_STEPS 67882.25f  // sqrt(48000^2+48000^2)
#endif
constexpr float trajectoryStepsPerSecond=BALL_SPEED_STEPS;
constexpr float startSpeedMm=trajectoryStepsPerSecond/stepsPerMm,maxSpeedMm=startSpeedMm;
#ifndef PADDLE_SPEED_STEPS
#define PADDLE_SPEED_STEPS 48000
#endif
constexpr float paddleSpeedSteps=PADDLE_SPEED_STEPS;
static_assert(PADDLE_SPEED_STEPS>=1000&&PADDLE_SPEED_STEPS<=55000,"Vitesse raquettes : 1000..55000 pas/s (limite exacte selon PADDLE_MICROSTEPS dans mechanical_profile.h)");
constexpr int paddleInsetSteps=int((paddleMm*.5f+clearanceMm)*stepsPerMm);
#ifndef REBOUND_INSET_MM
#define REBOUND_INSET_MM 10
#endif
inline float reboundInset(){return REBOUND_INSET_MM;} // marge balle/butee au service, reglable depuis Studio (build flag)
// Recul de la ligne de frappe de chaque cote (dixiemes de mm, Studio) : la balle s'arrete plus tot devant la
// raquette J1 (Y bas) ou J2 (Y haut), au service et en jeu. Sert si la balle touche une raquette.
#ifndef REBOUND_EXTRA_J1_TENTHS
#define REBOUND_EXTRA_J1_TENTHS 0
#endif
#ifndef REBOUND_EXTRA_J2_TENTHS
#define REBOUND_EXTRA_J2_TENTHS 0
#endif
static_assert(REBOUND_EXTRA_J1_TENTHS>=0&&REBOUND_EXTRA_J1_TENTHS<=300&&REBOUND_EXTRA_J2_TENTHS>=0&&REBOUND_EXTRA_J2_TENTHS<=300,"Recul ligne de frappe : 0..30 mm");
// Valeurs de depart = Studio (build flags) ; modifiables en direct par la commande serie RECUL (reglage du
// placement depuis le Studio), non sauvegardees dans la carte : le Studio les recopie dans ses reglages.
inline int16_t* reboundExtraTenths(){static int16_t t[2]={REBOUND_EXTRA_J1_TENTHS,REBOUND_EXTRA_J2_TENTHS};return t;}
inline int32_t reboundInsetSteps(uint8_t player){return int32_t(REBOUND_INSET_MM*80)+int32_t(reboundExtraTenths()[player==2?1:0])*8;}
#ifndef EDGE_INSET_MM
#define EDGE_INSET_MM 0
#endif
inline float xInset(){return EDGE_INSET_MM;} // marge balle/butee en jeu normal (axe X balle), reglable depuis Studio (build flag), 0=comportement d'origine
inline float yInset(){return ballMm*.5f+clearanceMm;}
inline float fold(float value,float low,float high){float span=high-low;float t=fmodf(value-low,2*span);if(t<0)t+=2*span;return low+(t<=span?t:2*span-t);}
struct Bounce{float x,y;bool heavy;};
inline Bounce rebound(float vx,float vy,float relative,bool left,unsigned rally,float widthMm,float heightMm,float width,float height){
 float speed=maxSpeedMm;relative=fmaxf(-1,fminf(1,relative));float angle=relative*1.04f;
 if(fabsf(angle)<.22f)angle=(vy>=0?1.f:-1.f)*.22f;
 return {(left?1.f:-1.f)*speed*cosf(angle)*width/widthMm*.015f,speed*sinf(angle)*height/heightMm*.015f,rally>=4&&speed>100&&!(rally&1)};
}
}
