#pragma once
#include <stdint.h>
// Couleurs et effets de la bande LED par jeu (0 = Smash Makers, 1 = Smash Hockey, 2 = Strange Makers).
// Reglables dans le Studio, onglet "Couleurs LED". Valeurs par defaut = aspect d'origine.
//  BG_MODE  : fond  0 = theme d'origine, 1 = couleur fixe, 2 = respiration, 3 = vague qui defile, 4 = arc-en-ciel,
//             5 = Nano Banana (degrade cyan/saphir/magenta/or + double comete tournante)
//  HIT_MODE : effet a chaque frappe / rebond  0 = aucun, 1 = vague, 2 = flash de toute la bande, 3 = eclat local
//  HIT_MS   : duree de l'effet (ms) ; WIDTH : largeur de la vague / de l'eclat (LED)
//  POINT_MODE : 0 = effet d'origine, 1 = vague aux couleurs J1 / J2, 2 = flash blanc de tout le contour
//  Couleurs en 0xRRGGBB : BG = fond, J1 / J2 = frappe de chaque joueur, WALL = rebond sur un bord.
#ifndef LED_G0_BG_MODE
#define LED_G0_BG_MODE 0
#endif
#ifndef LED_G0_BG
#define LED_G0_BG 0x100A01
#endif
#ifndef LED_G0_J1
#define LED_G0_J1 0xFF1A00
#endif
#ifndef LED_G0_J2
#define LED_G0_J2 0xFFA000
#endif
#ifndef LED_G0_WALL
#define LED_G0_WALL 0xFFA020
#endif
#ifndef LED_G0_HIT_MODE
#define LED_G0_HIT_MODE 1
#endif
#ifndef LED_G0_HIT_MS
#define LED_G0_HIT_MS 200
#endif
#ifndef LED_G0_WIDTH
#define LED_G0_WIDTH 5
#endif
#ifndef LED_G0_POINT_MODE
#define LED_G0_POINT_MODE 0
#endif
#ifndef LED_G1_BG_MODE
#define LED_G1_BG_MODE 0
#endif
#ifndef LED_G1_BG
#define LED_G1_BG 0x041014
#endif
#ifndef LED_G1_J1
#define LED_G1_J1 0x80E0FF
#endif
#ifndef LED_G1_J2
#define LED_G1_J2 0x80E0FF
#endif
#ifndef LED_G1_WALL
#define LED_G1_WALL 0xFFFFFF
#endif
#ifndef LED_G1_HIT_MODE
#define LED_G1_HIT_MODE 1
#endif
#ifndef LED_G1_HIT_MS
#define LED_G1_HIT_MS 200
#endif
#ifndef LED_G1_WIDTH
#define LED_G1_WIDTH 5
#endif
#ifndef LED_G1_POINT_MODE
#define LED_G1_POINT_MODE 0
#endif
#ifndef LED_G2_BG_MODE
#define LED_G2_BG_MODE 0
#endif
#ifndef LED_G2_BG
#define LED_G2_BG 0x140008
#endif
#ifndef LED_G2_J1
#define LED_G2_J1 0xFF0040
#endif
#ifndef LED_G2_J2
#define LED_G2_J2 0xFF0040
#endif
#ifndef LED_G2_WALL
#define LED_G2_WALL 0xB000FF
#endif
#ifndef LED_G2_HIT_MODE
#define LED_G2_HIT_MODE 1
#endif
#ifndef LED_G2_HIT_MS
#define LED_G2_HIT_MS 250
#endif
#ifndef LED_G2_WIDTH
#define LED_G2_WIDTH 6
#endif
#ifndef LED_G2_POINT_MODE
#define LED_G2_POINT_MODE 0
#endif
// LEVEL : intensite de la bande pendant la partie de ce jeu, en % (5..100), en plus de la luminosite generale.
#ifndef LED_G0_LEVEL
#define LED_G0_LEVEL 100
#endif
#ifndef LED_G1_LEVEL
#define LED_G1_LEVEL 100
#endif
#ifndef LED_G2_LEVEL
#define LED_G2_LEVEL 100
#endif
namespace smash_lights {
struct Theme {uint8_t bgMode;uint32_t bg,j1,j2,wall;uint8_t hitMode;uint16_t hitMs;uint8_t width,pointMode,level;};
static constexpr Theme THEMES[3]={
 {LED_G0_BG_MODE,LED_G0_BG,LED_G0_J1,LED_G0_J2,LED_G0_WALL,LED_G0_HIT_MODE,LED_G0_HIT_MS,LED_G0_WIDTH,LED_G0_POINT_MODE,LED_G0_LEVEL},
 {LED_G1_BG_MODE,LED_G1_BG,LED_G1_J1,LED_G1_J2,LED_G1_WALL,LED_G1_HIT_MODE,LED_G1_HIT_MS,LED_G1_WIDTH,LED_G1_POINT_MODE,LED_G1_LEVEL},
 {LED_G2_BG_MODE,LED_G2_BG,LED_G2_J1,LED_G2_J2,LED_G2_WALL,LED_G2_HIT_MODE,LED_G2_HIT_MS,LED_G2_WIDTH,LED_G2_POINT_MODE,LED_G2_LEVEL}};
static_assert(LED_G0_BG_MODE<=5&&LED_G1_BG_MODE<=5&&LED_G2_BG_MODE<=5,"LED : fond 0..5");
static_assert(LED_G0_POINT_MODE<=2&&LED_G1_POINT_MODE<=2&&LED_G2_POINT_MODE<=2,"LED : effet point 0..2");
static_assert(LED_G0_HIT_MODE<=3&&LED_G1_HIT_MODE<=3&&LED_G2_HIT_MODE<=3,"LED : effet frappe 0..3");
static_assert(LED_G0_HIT_MS>=50&&LED_G0_HIT_MS<=2000&&LED_G1_HIT_MS>=50&&LED_G1_HIT_MS<=2000&&LED_G2_HIT_MS>=50&&LED_G2_HIT_MS<=2000,"LED : duree effet 50..2000 ms");
static_assert(LED_G0_LEVEL>=5&&LED_G0_LEVEL<=100&&LED_G1_LEVEL>=5&&LED_G1_LEVEL<=100&&LED_G2_LEVEL>=5&&LED_G2_LEVEL<=100,"LED : intensite 5..100 %");
static_assert(LED_G0_WIDTH>=1&&LED_G0_WIDTH<=60&&LED_G1_WIDTH>=1&&LED_G1_WIDTH<=60&&LED_G2_WIDTH>=1&&LED_G2_WIDTH<=60,"LED : largeur 1..60");
// Derniere frappe / dernier rebond, note par le jeu (astraEvent) avec la vraie position de la balle sur la bande.
// kind : 1 = frappe J1, 2 = frappe J2, 3 = rebond sur un bord.
// Reglages communs aux 3 jeux (Studio, onglet LED et son) : valeurs compilees, modifiables en direct par SET LBG/LFL/LFW.
//  LED_BG_PCT : luminosite du fond en jeu 0..100 % ; LED_BG_SPEED : vitesse des fonds animes 25..400 % (100 = normale) ; LED_FLASH_PCT : puissance des flashs d'impact 10..100 %
//  LED_FLASH_W : distance parcourue par la vague de chaque cote du point d'impact, 1..150 LED
#ifndef LED_BG_PCT
#define LED_BG_PCT 12
#endif
#ifndef LED_BG_SPEED
#define LED_BG_SPEED 100
#endif
#ifndef LED_FLASH_PCT
#define LED_FLASH_PCT 100
#endif
#ifndef LED_FLASH_W
#define LED_FLASH_W 40
#endif
static_assert(LED_BG_PCT>=0&&LED_BG_PCT<=100,"LED : fond 0..100 %");
static_assert(LED_BG_SPEED>=25&&LED_BG_SPEED<=400,"LED : vitesse du fond 25..400 %");
static_assert(LED_FLASH_PCT>=10&&LED_FLASH_PCT<=100,"LED : flash 10..100 %");
static_assert(LED_FLASH_W>=1&&LED_FLASH_W<=150,"LED : portee de la vague 1..150");
// hitMode : effet d'impact choisi en direct dans le Studio (0..3), 255 = celui compile pour le jeu.
// bgMode : fond choisi en direct pour les essais LED du Studio (0..5), 255 = celui compile pour le jeu.
struct LiveFx {volatile uint8_t bgPct=LED_BG_PCT,flashPct=LED_FLASH_PCT,width=LED_FLASH_W,hitMode=255,bgMode=255;volatile uint16_t bgSpeed=LED_BG_SPEED;};
inline LiveFx&liveFx(){static LiveFx f;return f;}
struct Hit {volatile uint8_t kind=0;volatile int16_t origin=-1;volatile uint32_t at=0;};
inline Hit&lastHit(){static Hit h;return h;}
inline void noteHit(uint8_t kind,int origin,uint32_t now){Hit&h=lastHit();h.kind=0;h.origin=int16_t(origin);h.at=now;h.kind=kind;}
}
