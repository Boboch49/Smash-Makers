#pragma once
#include <stdint.h>
// Validated bench21Nov2026: Y53099steps, Ymax22000, Z13000..14000.
// General game integration retains these measured limits and requested currents.
#ifndef TRAVEL_X_STEPS
#define TRAVEL_X_STEPS 44000   // course X (raquette J1) en micro-pas (80 pas/mm : 44000 = 550 mm), reglable depuis Studio (mesure dediee)
#endif
#ifndef TRAVEL_Y_STEPS
#define TRAVEL_Y_STEPS 53099   // course Y (balle, axe long) en micro-pas (663,7 mm), reglable depuis Studio (mesure dediee)
#endif
#ifndef TRAVEL_Z_STEPS
#define TRAVEL_Z_STEPS 44000   // course Z/PONT_DOUBLE (balle, axe largeur) en micro-pas, reglable depuis Studio (mesure dediee)
#endif
#ifndef TRAVEL_E0_STEPS
#define TRAVEL_E0_STEPS 44000  // course E0 (raquette J2) en micro-pas, reglable depuis Studio (mesure dediee)
#endif
// Vitesses max de la balle par axe en jeu (pas/s), validees au banc : Y 22000, Z 14000.
// Reglables depuis le Studio (onglet Reglages SKR) apres un test de vitesse reussi.
#ifndef BALL_Y_MAX_STEPS
#define BALL_Y_MAX_STEPS 48000   // 60 cm/s, valide le 11/12/2026 (1/8 SpreadCycle, comptage direct 26 kHz, 7,5 m/s2, tests vitesse + IA contre IA), 1000 mA
#endif
#ifndef BALL_Z_MAX_STEPS
#define BALL_Z_MAX_STEPS 48000   // 60 cm/s, valide le 11/12/2026 (1/8 SpreadCycle, comptage direct 26 kHz, 7,5 m/s2, tests vitesse + IA contre IA), 1991 mA
#endif
// Vitesse max des raquettes (pas/s), reglable depuis le Studio. Definie ici pour que la limite
// appliquee aux moteurs soit la MEME que celle du calcul du mouvement : avant, le calcul visait
// jusqu'a 15000/22000 pas/s mais les moteurs restaient plafonnes a 10000 -> le calcul se trompait sur
// la vitesse reelle, freinait au mauvais moment et la raquette traversait la table en va-et-vient.
#ifndef PADDLE_SPEED_STEPS
#define PADDLE_SPEED_STEPS 48000  // 60 cm/s, valide le 11/12/2026 (1/8 SpreadCycle, comptage direct 26 kHz, 7,5 m/s2, tests vitesse + IA contre IA), 1000 mA
#endif
// Raquettes en jeu : micro-pas reel des pilotes X/E0 (8 ou 16). TOUT le firmware continue de compter en
// pas 1/16 (80 pas/mm) ; en 1/8, le moteur de pas n'envoie une impulsion qu'un pas 1/16 sur deux.
// Valide au banc (10/12/2026) : 1/8 + SpreadCycle tient 47,5 cm/s (X) et ~57-61 cm/s (E0) ; en 1/16
// StealthChop, X decrochait a 37,5 cm/s. Prise d'origine et tests restent en 1/16.
#ifndef PADDLE_MICROSTEPS
#define PADDLE_MICROSTEPS 8
#endif
static_assert(PADDLE_MICROSTEPS==8||PADDLE_MICROSTEPS==16,"PADDLE_MICROSTEPS : 8 ou 16");
// Balle (Y et Z) : meme principe. Valide au banc (10/12/2026) en SpreadCycle : Y 50 cm/s (1800 mA),
// Z 60 cm/s (2000 mA) ; en 1/16 StealthChop la balle etait limitee a Y 27,5 / Z 17,5 cm/s.
#ifndef BALL_MICROSTEPS
#define BALL_MICROSTEPS 8
#endif
static_assert(BALL_MICROSTEPS==8||BALL_MICROSTEPS==16,"BALL_MICROSTEPS : 8 ou 16");
#ifndef BALL_SPREADCYCLE_STEPS
#define BALL_SPREADCYCLE_STEPS 16000
#endif
// Z (pont, 2 moteurs sur un pilote) : en 1/8 avec bascule auto StealthChop/SpreadCycle a 20 cm/s il vibrait
// et partait en butee (sa vitesse de croisiere tombait pile sur le seuil -> bascule permanente). Desormais :
// 1/8 + SpreadCycle PERMANENT en jeu (aucune bascule), comme Y. BALL_Z_MICROSTEPS=16 + SPREADCYCLE_ALWAYS=0
// redonne le reglage d'origine (1/16 StealthChop, 24000 pas/s max).
#ifndef BALL_Z_MICROSTEPS
#define BALL_Z_MICROSTEPS 8
#endif
#ifndef BALL_Z_SPREADCYCLE_ALWAYS
#define BALL_Z_SPREADCYCLE_ALWAYS 1
#endif
static_assert(BALL_Z_MICROSTEPS==8||BALL_Z_MICROSTEPS==16,"BALL_Z_MICROSTEPS : 8 ou 16");
#ifndef BALL_Z_SPREADCYCLE_STEPS
#define BALL_Z_SPREADCYCLE_STEPS 0
#endif
// Au-dessus de cette vitesse (pas 1/16 par s), les pilotes des raquettes passent seuls en SpreadCycle
// (couple a haute vitesse) ; en dessous ils restent en StealthChop (silencieux). 0 = jamais SpreadCycle.
#ifndef PADDLE_SPREADCYCLE_STEPS
#define PADDLE_SPREADCYCLE_STEPS 16000
#endif
// Acceleration et jerk des raquettes en jeu (pas 1/16 par s2 / s3). 60000 = 0,75 m/s2, valide au banc sur X/E0.
#ifndef PADDLE_ACCEL
#define PADDLE_ACCEL 60000
#endif
// Reactivite des raquettes (gain du suivi x10) : 60 = d'origine. Plus haut = la raquette colle plus au codeur
// (retard = vitesse / gain). Simule sans depassement jusqu'a 150 avec jerk = 100 x acceleration.
#ifndef PADDLE_GAIN_X10
#define PADDLE_GAIN_X10 60
#endif
static_assert(PADDLE_ACCEL>=40000&&PADDLE_ACCEL<=600000&&PADDLE_GAIN_X10>=60&&PADDLE_GAIN_X10<=150,"Raquettes : 0,5..7,5 m/s2, reactivite 6..15");
// Recentrage des deux raquettes apres un point (1 = oui, 0 = elles restent ou elles se sont arretees).
#ifndef POINT_RECENTER
#define POINT_RECENTER 1
#endif
// Retour de la balle devant la raquette apres un point (et au centre) : plus rapide qu'avant (22000 pas/s a
// 0,3 m/s2, ~2 s pour 10 cm), sous les valeurs validees au test de vitesse (60 cm/s, 7,5 m/s2).
#ifndef BALL_RETURN_SPEED
#define BALL_RETURN_SPEED 40000   // 50 cm/s
#endif
#ifndef BALL_RETURN_ACCEL
#define BALL_RETURN_ACCEL 480000  // 6 m/s2
#endif
static_assert(BALL_RETURN_SPEED>=8000&&BALL_RETURN_SPEED<=48000&&BALL_RETURN_ACCEL>=80000&&BALL_RETURN_ACCEL<=600000,"Retour de balle : 10..60 cm/s, 1..7,5 m/s2");
#ifndef BALL_RETURN_JERK
#define BALL_RETURN_JERK 20000000
#endif
#ifndef PADDLE_JERK
#define PADDLE_JERK 800000
#endif
// Acceleration de la balle en jeu, la meme sur Y et Z (pas 1/16 par s2). 400000 = 5 m/s2 : valide au banc le
// 10/12/2026 (firmware skr_rebond, 2 essais + reperes au centre) a 50 cm/s, Y 1200 mA, Z 2000 mA. Chaque rebond
// s'arrondit sur v^2/(2a) = 25 mm. Reglable depuis le Studio.
#ifndef BALL_ACCEL
#define BALL_ACCEL 600000   // 7,5 m/s2 valide le 11/12/2026 (rebonds arrondis sur 17 mm)
#endif
static_assert(BALL_ACCEL>=20000&&BALL_ACCEL<=800000,"Acceleration balle : 20000..800000 pas/s2 (0,25..10 m/s2)");
// Moteur de pas (interruption TIM2) en COMPTAGE DIRECT 1/8 (par defaut, valide en jeu le 11/12/2026) : les axes en
// 1/8 avancent de 2 pas 1/16 a chaque impulsion (une impulsion possible a chaque passage) -> interruption a 24 kHz au
// lieu de 48 (26 kHz depuis le 11/12 pour 60 cm/s : jusqu a 51000 pas/s). Mesure en jeu : ISR_CPU% 66 -> 32 %, boucle principale
// ~6 fois plus rapide, plus aucun debordement de l'interruption. Positions, butees et cibles restent en pas 1/16.
// STEP_NATIVE_8=0 : ancien fonctionnement a 48 kHz.
#ifndef STEP_NATIVE_8
#define STEP_NATIVE_8 1
#endif
#ifndef STEP_ISR_HZ
#define STEP_ISR_HZ (STEP_NATIVE_8?26000:48000)   // 26 kHz : jusqu'a 51000 pas/s (60 cm/s valide le 11/12/2026)
#endif
static_assert(STEP_ISR_HZ==24000||STEP_ISR_HZ==26000||STEP_ISR_HZ==48000||STEP_ISR_HZ==56000,"STEP_ISR_HZ : 24000, 26000, 48000 ou 56000");
namespace Mechanical {
// 1/8 : plafond = une impulsion par passage en comptage direct (2 pas comptes), sinon un pas compte par passage.
constexpr uint32_t SPEED_LIMIT_1_8=STEP_NATIVE_8?2u*STEP_ISR_HZ-1000u:STEP_ISR_HZ-1000u;
constexpr uint32_t PADDLE_SPEED_LIMIT=PADDLE_MICROSTEPS==8?SPEED_LIMIT_1_8:STEP_ISR_HZ/2;
static_assert(PADDLE_SPEED_STEPS>=1000&&PADDLE_SPEED_STEPS<=PADDLE_SPEED_LIMIT,"Vitesse raquettes : 1000..24000 pas/s en 1/16, 1000..SPEED_LIMIT_1_8 en 1/8 (51000 a 26 kHz)");
constexpr uint16_t MAX_SPEED=30000,ACCELERATION=24000;
constexpr uint16_t AXIS_MAX_SPEED[4]={PADDLE_SPEED_STEPS,BALL_Y_MAX_STEPS,BALL_Z_MAX_STEPS,PADDLE_SPEED_STEPS};
constexpr uint32_t BALL_SPEED_LIMIT=BALL_MICROSTEPS==8?SPEED_LIMIT_1_8:STEP_ISR_HZ/2;
constexpr uint32_t BALL_Z_SPEED_LIMIT=BALL_Z_MICROSTEPS==8?SPEED_LIMIT_1_8:STEP_ISR_HZ/2;
static_assert(BALL_Y_MAX_STEPS>=1000&&BALL_Y_MAX_STEPS<=BALL_SPEED_LIMIT,"Vitesse balle Y : 1000..24000 pas/s en 1/16, 1000..SPEED_LIMIT_1_8 en 1/8 (51000 a 26 kHz)");
static_assert(BALL_Z_MAX_STEPS>=1000&&BALL_Z_MAX_STEPS<=BALL_Z_SPEED_LIMIT,"Vitesse balle Z : 1000..24000 pas/s en 1/16, 1000..SPEED_LIMIT_1_8 en 1/8 (51000 a 26 kHz)");
constexpr int32_t MIN_POSITION=800,TRAVEL=TRAVEL_X_STEPS,CENTER=TRAVEL_X_STEPS/2,SEEK_LIMIT=65000;
// Zone de jeu commune (raquettes X / E0 et pont Z) : tout part des butees MIN (origines du HOME) et le MAX est
// lisse a la plus petite des trois courses mesurees. Raquettes et balle ont exactement la meme plage et le meme
// milieu : une raquette a N pas de son MIN met la balle a N pas du MIN de Z, sans correction calculee.
constexpr int32_t min3(int32_t a,int32_t b,int32_t c){return a<b?(a<c?a:c):(b<c?b:c);}
constexpr int32_t COMMON_TRAVEL=(min3(TRAVEL_X_STEPS,TRAVEL_Z_STEPS,TRAVEL_E0_STEPS)/160)*160; // arrondi au mm pair inferieur : course et milieu en mm entiers
constexpr int32_t AXIS_TRAVEL[4]={COMMON_TRAVEL,TRAVEL_Y_STEPS,COMMON_TRAVEL,COMMON_TRAVEL}; // X/Y/Z/E0
// Centre reel de Y (balle) = milieu des deux lignes de frappe, pas le milieu de la course : la marge commune
// s'annule, il reste la moitie de la difference des reculs J1 / J2 (dixiemes de mm -> 8 pas, /2 = 4 pas).
#ifndef REBOUND_EXTRA_J1_TENTHS
#define REBOUND_EXTRA_J1_TENTHS 0
#endif
#ifndef REBOUND_EXTRA_J2_TENTHS
#define REBOUND_EXTRA_J2_TENTHS 0
#endif
constexpr int32_t BALL_Y_REAL_CENTER=TRAVEL_Y_STEPS/2+(int32_t(REBOUND_EXTRA_J1_TENTHS)-int32_t(REBOUND_EXTRA_J2_TENTHS))*4;
constexpr int32_t AXIS_CENTER[4]={COMMON_TRAVEL/2,BALL_Y_REAL_CENTER,COMMON_TRAVEL/2,COMMON_TRAVEL/2}; // milieu commun
static_assert(BALL_Y_REAL_CENTER>8000&&BALL_Y_REAL_CENTER<TRAVEL_Y_STEPS-8000,"Centre reel Y hors course");
constexpr uint16_t DETECTION_CURRENT[4]={50,50,100,50}; // X / Y / Z / E0
constexpr uint16_t HOME_PERIOD_US=500,BACKOFF_PERIOD_US=2000;
inline float ballPosition(float coordinate,float extent,int32_t travel){
 float position=coordinate/extent*travel;
 return position<0?0:position>travel?travel:position;
}
}
