#include "minimum_ball_rates.h"
// ============================================================================
//  SMASH MAKERS - table de jeu motorisée - BTT SKR mini E3 V3.0 (STM32G0B1RET6) - projet PlatformIO
// ============================================================================
#include <Arduino.h>
#include <string.h>
#include <TMCStepper.h>
#include "controls.h"
#include "quadrature_decoder.h"
#include "game_modes.h"
#include "serve_placement.h"
static uint8_t servicePlayer=1;
static bool paddleServeAttached=false;
#include "game_catalog.h"
#include "hockey_events.h"
static uint8_t hockeyCue=hockey_event::NONE;static uint32_t hockeyCueAt=0;
static void hockeyNote(hockey_event::Cue c){hockeyCue=c;hockeyCueAt=millis();}
static makers::Selector gameMenu;
static makers::Session gameSession;
static uint8_t gameServer();
static void multiGameTick();
static bool strangeClockHold(){return gameMenu.active==makers::STRANGE&&gameMenu.stage==makers::PLAYING&&gameSession.event()==2;}
static int strangeControlSign(){return gameMenu.active==makers::STRANGE&&gameMenu.stage==makers::PLAYING&&gameSession.event()==1?-1:1;}
#include "astra_audio.h"
#include "astra_rules.h"
#include "match_rules.h"
static SmashRules::Match match;
#include "motion_ramp.h"
#include <stdlib.h>
#include <stdio.h>
#include "display_protocol.h"
#include "led_theme.h"
static void remoteBegin();
static void remoteTick();
static bool remotePeerReady();
static bool gamePeerReady();
#ifdef SMASH_AI_BENCH
static bool aiBenchStarted=false;
static void aiBenchStart();
static void enableGameDrivers();
static void aiBenchTick();
#endif
static uint32_t visualPhaseAt=0;
static void remoteEvent(Sfx e);
static bool remoteMenu=false;
static char remoteText[16]={};
static void remoteMessage(const char* s){strncpy(remoteText,s,15);remoteText[15]=0;}
// Message de defaut precis (ex. "ORIGINE Y") : garde pour l'ecran ESP32 au lieu d'un simple "ERR".
static char faultText[16]="";
static const char *const AXIS_SHORT[4]={"J1","Y","Z","J2"};   // X/J1, Y/BALLE, Z/PONT, E0/J2
static void faultStore(const char*text);   // sauvegarde flash (definie apres service_store.h)
#include "link_protocol.h"
// Etape 2 : evenements envoyes a l'ESP32 (definis dans link_telemetry.h)
static void linkBallEvent(uint8_t kind,uint8_t side,int32_t y,int32_t z);
static void linkFaultEvent(const char*text,unsigned axis);
static void freezePaddles();   // utilisee par le watchdog de liaison (link_telemetry.h)
// Etape 4 : IA sur l'ESP32 (definies pres de updateAI)
static void linkAiCommand(const uint8_t*d,uint8_t len,uint16_t seq,uint32_t now);
static void linkAiInfo(smash_wire::Telemetry&t);
static void linkAiGeometry(smash_wire::Hello&h);
static void linkStateRequest(const uint8_t*d,uint8_t len,uint16_t seq);   // etape 5b
// Etape 5c : regles sur l'ESP32
static bool linkRulesMaster=false,linkPointPending=false;static uint32_t linkPointPendingAt=0;static uint8_t linkPointPlayer=0;
static void linkRulesApply(const smash_wire::Rules&r);
static bool linkLedMaster=false;   // 5d : effets LED de frappe / rebond envoyes par l'ESP32
static void linkLedCommand(const uint8_t*d,uint8_t len);
static void linkArmCommand(const uint8_t*d,uint8_t len);   // etape 6
// Defaut : texte court + axe (axis>=4 = sans axe). Le premier defaut d'un demarrage est garde en flash
// (ligne DERN ERREUR du menu CFG) ; les suivants ne remplacent pas la cause d'origine a l'ecran.
static void setFaultText(const char*what,unsigned axis){
  if(faultText[0])return;
  if(axis<4)snprintf(faultText,sizeof(faultText),"%s %s",what,AXIS_SHORT[axis]);else{strncpy(faultText,what,15);faultText[15]=0;}
  remoteMessage(faultText);faultStore(faultText);linkFaultEvent(faultText,axis);
}
static const char*faultOr(const char*fallback){return faultText[0]?faultText:fallback;}

// ---------------------------------------------------------------------------
//  Interrupteurs de compilation (build_flags dans platformio.ini)
// ---------------------------------------------------------------------------
#ifndef ENABLE_LEDS
  #define ENABLE_LEDS 1        // bandeau NeoPixel
#endif
#ifndef ENABLE_DISPLAY
  #define ENABLE_DISPLAY 1     // matrice LED WS2812B 8x32 (scores, messages, diagnostic)
#endif
#ifndef ENABLE_BUZZER
  #define ENABLE_BUZZER 1      // buzzer piézo passif (sons de jeu + bip de démarrage)
#endif

#if ENABLE_DISPLAY
#error V9 HUB75 display belongs to the Waveshare ESP32-S3: keep ENABLE_DISPLAY=0
#endif

// ---------------------------------------------------------------------------
//  MODES : choisis au démarrage avec le bouton de service (voir section 4b)
//    - sans appui au démarrage       -> SMASH (jeu complet)
//    - bouton maintenu au démarrage  -> menu service : appui court = mode suivant, appui long = valider
//    - appui long (1,5 s) pendant un mode -> redémarrage (maintiens le bouton jusqu'au menu)
//  FORCE_APP (build_flags) impose un mode sans menu : 0 = SMASH, 1 = TEST, 2 = HOMING, 3 = DISPLAY, 4 = ENCODER
//  Le mode DISP teste la matrice LED (orientation, ordre des LED, score, texte défilant) sans toucher aux moteurs.
// ---------------------------------------------------------------------------
enum AppMode : uint8_t { APP_SMASH = 0, APP_TEST = 1, APP_HOMING = 2, APP_DISPLAY = 3, APP_ENCODER = 4, APP_DIAG = 5, APP_LIGHTS = 6, APP_SETTINGS = 7, APP_ZERO = 8, APP_COUNT = 9 };
AppMode appMode = APP_SMASH;
static RuntimeSettings settings;
static volatile bool paused = false;
static bool referenceValid = false, faultLatched = false;
static volatile bool aiStopRequested=false;
static volatile bool stopIsArmed=false;
static void aiStopISR(){if(!stopIsArmed)return;aiStopRequested=true;GPIOB->BSRR=(1UL<<14)|(1UL<<11)|(1UL<<1)|(((1UL<<13)|(1UL<<10)|1UL|(1UL<<3))<<16);GPIOD->BSRR=1UL<<1;}
static bool thermalOwnsDisplay=false, thermalDrawing=false;
static bool awaitingArm = false;
static volatile uint32_t encoderCount[2] = {0, 0};
static volatile uint32_t encoderIrq[2] = {0, 0}; // diagnostic : nombre d'interruptions codeurs (VIVANT)
// Filtre anti-parasites des codeurs : un pas arrivant moins de ENC_MIN_EDGE_US apres le precedent
// est ignore (vibrations, parasites). 150 us laissent passer plus de 3 tours/s de molette en 600 imp/tour.
#ifndef ENC_MIN_EDGE_US
#define ENC_MIN_EDGE_US 150
#endif
static volatile uint32_t encoderRejected[2] = {0, 0}, encoderLastStepUs[2] = {0, 0};
static uint32_t loopCount = 0;
static uint32_t loopMaxGapUs = 0;   // plus long tour de boucle (VIVANT et telemetrie ESP32)
static volatile int8_t encoderDirection[2] = {0, 0};
static bool button1Edge = false, button2Edge = false, selectModeEdge = false;
// Menu par encodeurs : crans cumules (1 cran = 1 periode A/B) ; MENU_ENC_STEPS crans = un changement de choix.
#ifndef MENU_ENC_STEPS
#define MENU_ENC_STEPS 40
#endif
#ifndef MENU_ENC_INVERT
#define MENU_ENC_INVERT 0   // 0 = sens horaire -> choix suivant ; 1 = inverse
#endif
static volatile int16_t menuTurn = 0; // menuTurn > 0 = sens HORAIRE = choix suivant
static inline bool encoderMenuActive();
static MotionRamp ramps[4];
static void togglePause();
static void serialTick();
static void controlsTick();
static void diagnosticsTick();
static void lightsTestTick();
static bool settingsMenu();
static uint8_t volumePreviewGame=255;   // CFG : jeu dont on regle le volume (255 = jeu du menu / en cours)
#include "service_store.h"
static char lastErrorText[16]="";   // derniere erreur lue en flash au demarrage
static void faultStore(const char*text){service_store::saveError(text);strncpy(lastErrorText,text,15);lastErrorText[15]=0;}
static void stopAllDrivers();
static void (*homingStopHook)() = nullptr;
static void ledPump();
static bool homingSucceeded = false;
static bool serialReady = false;
static void astraEvent(Sfx, int center = -1);
static void astraTick();
static void astraDisplayDemo();
static bool waitingServe = true, matchOver = false;
static uint16_t rallyHits = 0;
static uint32_t pointHoldUntil = 0, matchAlertAt = 0;
// Effet de point (style table d'arcade motorisee) : raquette ratee -> la balle file jusqu'au fond du terrain (sortie),
// reste posee un instant, puis revient devant la raquette qui sert.
static bool ballRunout=false;static uint8_t ballRunoutPlayer=0;static uint32_t ballRunoutSince=0,ballRestUntil=0;
static bool pointRecenterArmed=false; // retour au centre des raquettes en attente de la fin de la pause balle
static bool ballRunoutFrozen=false;   // raquettes figees (balle passee derriere la ligne de frappe)
static bool earlyMissChecked=false;   // rate anticipe deja evalue pour cette approche
#ifndef POINT_REST_MS
#define POINT_REST_MS 450
#endif
// Apres un point : codeurs coupes et service bloque tant que les raquettes ne sont pas au centre et la balle a sa place.
static volatile bool pointRecentering = false; static uint32_t pointRecenterSince = 0;
static int pendingWinner = 0;
static bool astraPreviewScore = false;
static void invalidateBallReturn();
static bool applyGameCurrents();
static void resetGameUart();
static void motionStartFromCurrent();
static void motionStopAndSync();
static void motionPollFault();
static void motionControlTick(bool encoderMode);
static bool allDriversReadyForMotion();



// Options du mode SMASH (anciens ENABLE_HOMING / ENABLE_MOTOR_TEST / ENABLE_STALL_GUARD)
#ifndef SMASH_HOMING
  #define SMASH_HOMING 1        // MIN physique puis centre ; course fixe, sans recherche MAX.
#endif
#ifndef SMASH_STALL_GUARD
  #define SMASH_STALL_GUARD 0   // 1 = surveillance des blocages moteur pendant le jeu (expérimental) + re-homing auto
#endif

static inline bool homingEnabled()    { return appMode == APP_HOMING || (appMode == APP_SMASH && SMASH_HOMING); }
static inline bool stallGuardEnabled(){ return appMode == APP_SMASH && SMASH_STALL_GUARD; }
static inline bool sgNeeded()         { return homingEnabled() || stallGuardEnabled(); }   // StallGuard lu => StealthChop requis
static inline bool sgDebug()          { return appMode == APP_HOMING; }                    // mode calibration : mesures affichées

#ifndef SERIAL_WAIT_MS
  #define SERIAL_WAIT_MS 3000  // attente max du moniteur série au démarrage (0 = aucune)
#endif

// ============================================================================
//  RÉGLAGES À ADAPTER À TA MÉCANIQUE  (modifiables ici ou via build_flags)
// ============================================================================
// Inversion du sens de rotation, par moteur (0 = normal, 1 = inversé)
#ifndef INVERT_X_DIR
  #define INVERT_X_DIR   1   // Joueur 1
#endif
#ifndef INVERT_Y_DIR
  #define INVERT_Y_DIR   0   // Balle X
#endif
#ifndef INVERT_Z_DIR
  #define INVERT_Z_DIR   1   // Balle Y
#endif
#ifndef INVERT_E0_DIR
  #define INVERT_E0_DIR  0   // Joueur 2
#endif

// Courant des moteurs (mA, valeur RMS)
#ifndef X_CURRENT_MA
  #define X_CURRENT_MA   600
#endif
#ifndef Y_CURRENT_MA
  #define Y_CURRENT_MA   600
#endif
#ifndef Z_CURRENT_MA
  #define Z_CURRENT_MA   1200
#endif
#ifndef E0_CURRENT_MA
  #define E0_CURRENT_MA  600
#endif

// --- Protection des axes SANS fins de course (logiciel uniquement) -----------
// Le homing cherche la butée "zéro" à courant réduit, vitesse lente, avec détection de blocage
// (StallGuard). Les limites logicielles empêchent ensuite de commander hors course.
#ifndef HOMING_CURRENT_PERCENT
  #define HOMING_CURRENT_PERCENT 50   // courant pendant le homing, en % du courant normal
#endif
#ifndef HOMING_BACKOFF_STEPS
  #define HOMING_BACKOFF_STEPS 800    // degagement 10 mm ; MIN physique reste origine 0
#endif
#ifndef HOMING_MAX_STEPS
  #define HOMING_MAX_STEPS 65000      // abandon du homing si aucune butée après tant de pas
#endif
#ifndef HOMING_STEP_DELAY_US
  #define HOMING_STEP_DELAY_US 400    // demi-période d'impulsion (µs) : 400 ~ 1250 pas/s ; 250 ~ 2000 pas/s (plus rapide)
#endif
// Seuil StallGuard par axe : blocage détecté quand SG_RESULT <= 2 x seuil. À calibrer (env. skr_homing).
#ifndef X_SGTHRS
  #define X_SGTHRS  25
#endif
#ifndef Y_SGTHRS
  #define Y_SGTHRS  25
#endif
#ifndef Z_SGTHRS
  #define Z_SGTHRS  25
#endif
// Courant moteur Z pendant le jeu (mA) : axe Z/PONT_DOUBLE, deux moteurs sur un seul driver, reglable depuis Studio.
#ifndef GAME_CURRENT_Z_MA
  #define GAME_CURRENT_Z_MA 2000   // valide a 60 cm/s le 11/12/2026 (le pilote donne 1991 mA reels)
#endif
// Courants des autres axes pendant le jeu (mA), reglables depuis Studio. Valeurs par defaut = valeurs
// validees : X et E0 (raquettes) 600, Y (balle) 1200. Le homing garde ses propres courants (StallGuard).
#ifndef GAME_CURRENT_X_MA
  #define GAME_CURRENT_X_MA 1000   // valide a 60 cm/s le 11/12/2026
#endif
#ifndef GAME_CURRENT_Y_MA
  #define GAME_CURRENT_Y_MA 1000
#endif
#ifndef GAME_CURRENT_E0_MA
  #define GAME_CURRENT_E0_MA 1000
#endif
static_assert(GAME_CURRENT_X_MA>=200&&GAME_CURRENT_X_MA<=2000&&GAME_CURRENT_Y_MA>=200&&GAME_CURRENT_Y_MA<=2000&&GAME_CURRENT_E0_MA>=200&&GAME_CURRENT_E0_MA<=2000&&GAME_CURRENT_Z_MA<=2000,"Courant TMC2209 : 200..2000 mA");
#ifndef E0_SGTHRS
  #define E0_SGTHRS 25
#endif
// Surveillance pendant le jeu (SMASH_STALL_GUARD=1) : blocage si SG_RESULT <= ce seuil
#ifndef STALL_RUN_THRESHOLD
  #define STALL_RUN_THRESHOLD 30
#endif

// Encodeurs LPD3806 600 P/R : le code compte ~600 impulsions par tour.
// Pas moteur ajoutés par impulsion : 6 -> un tour de molette traverse la table
// (course raquette = 3600 pas) ; 12 -> un demi-tour ; 3 -> deux tours.
#ifndef ENCODER_SENSITIVITY_J1
  #define ENCODER_SENSITIVITY_J1 ENCODER_SENSITIVITY
#endif
#ifndef ENCODER_SENSITIVITY_J2
  #define ENCODER_SENSITIVITY_J2 ENCODER_SENSITIVITY
#endif
#ifndef ENCODER_SENSITIVITY
  #define ENCODER_SENSITIVITY 16
#endif

// Course utile (en pas, 16 microsteps) des axes de la balle
long BALL_RANGE_X_STEPS = Mechanical::TRAVEL;
long BALL_RANGE_Y_STEPS = Mechanical::TRAVEL;
static long paddleTravel[2] = {Mechanical::TRAVEL, Mechanical::TRAVEL};
#include "safe_playfield.h"
static long paddleMaximum(uint8_t player) { return paddleTravel[player == 2 ? 1 : 0]-SafePlay::paddleInsetSteps; }
// Correspondance raquette -> balle sur Z : meme echelle (80 pas/mm sur tous les axes), donc ballZ = raquette + ecart.
// Ecart de base = difference des centres mesures (axes supposes centres sur la table), plus un reglage fin par
// joueur depuis le Studio (dixiemes de mm, + = balle vers le Z max). Avant : mise a l'echelle par le rapport
// des courses (577 / 573 mm...) et 1:1 au service -> balle decalee par rapport a la raquette.
#ifndef PADDLE_Z_OFFSET_J1_TENTHS
#define PADDLE_Z_OFFSET_J1_TENTHS 0
#endif
#ifndef PADDLE_Z_OFFSET_J2_TENTHS
#define PADDLE_Z_OFFSET_J2_TENTHS 0
#endif
static_assert(PADDLE_Z_OFFSET_J1_TENTHS>=-500&&PADDLE_Z_OFFSET_J1_TENTHS<=500&&PADDLE_Z_OFFSET_J2_TENTHS>=-500&&PADDLE_Z_OFFSET_J2_TENTHS<=500,"Ecart balle/raquette : -50..+50 mm");
// Alignement balle / raquette sur Z : raquettes et pont partent de leurs butees MIN et partagent la meme zone
// (Mechanical::COMMON_TRAVEL) -> aucune correction : la balle est en face de la raquette par construction.
static int32_t paddleZOffset(uint8_t player){(void)player;return Mechanical::AXIS_CENTER[2]-Mechanical::AXIS_CENTER[player==2?3:0];}
static int32_t paddleToBallZ(uint8_t player,int32_t paddle){return paddle+paddleZOffset(player);}
static bool calibrationLoaded = false, calibrationRunning = false;
static uint16_t sgThresholds[4] = {X_SGTHRS, Y_SGTHRS, Z_SGTHRS, E0_SGTHRS};

#if ENABLE_DISPLAY || ENABLE_LEDS
  #include <Adafruit_NeoPixel.h>
#endif

// ============================================================================
//  1. BROCHES BTT SKR MINI E3 V3.0  (source : fichier de brochage officiel de la carte)
// ============================================================================
#define X_STEP_PIN     PB13  // Joueur 1
#define X_DIR_PIN      PB12
#define X_ENABLE_PIN   PB14

#define Y_STEP_PIN     PB10  // Balle X
#define Y_DIR_PIN      PB2
#define Y_ENABLE_PIN   PB11

#define Z_STEP_PIN     PB0   // Balle Y
#define Z_DIR_PIN      PC5
#define Z_ENABLE_PIN   PB1

#define E0_STEP_PIN    PB3   // Joueur 2
#define E0_DIR_PIN     PB4
#define E0_ENABLE_PIN  PD1

// UART des TMC2209 : bus unique partagé, adresses du brochage officiel de la carte
//   X = 0, Z = 1, Y = 2, E0 = 3   (Y et Z sont "inversés")
#define TMC_RX_PIN     PC11
#define TMC_TX_PIN     PC10
#define TMC_BAUD       115200
#define R_SENSE        0.11f

// Cœur STM32 >= 3.0.0 : la classe s'appelle "Uart" ; cœur 2.x : "HardwareSerial"
#if defined(STM32_CORE_VERSION_MAJOR) && (STM32_CORE_VERSION_MAJOR >= 3)
  Uart TMC_SERIAL(TMC_RX_PIN, TMC_TX_PIN);
#else
  HardwareSerial TMC_SERIAL(TMC_RX_PIN, TMC_TX_PIN);
#endif

TMC2209Stepper driverX (&TMC_SERIAL, R_SENSE, 0);
TMC2209Stepper driverY (&TMC_SERIAL, R_SENSE, 2);
TMC2209Stepper driverZ (&TMC_SERIAL, R_SENSE, 1);
TMC2209Stepper driverE0(&TMC_SERIAL, R_SENSE, 3);

bool driverOK[4] = { false, false, false, false };  // X, Y, Z, E0

#define BTN_1P_PIN     PC0    // X-STOP (ne pas poser le cavalier DIAG X)
#define BTN_2P_PIN     PC1    // Y-STOP (ne pas poser le cavalier DIAG Y)
#define J1_ENC_A       PB5
#define J1_ENC_B       PA15
#define J2_ENC_A       PB9
#define J2_ENC_B       PD6

// Matrice LED WS2812B 8x32 : une seule broche de données, alimentation 5 V séparée (GND commun avec la carte)
#define MATRIX_PIN     PA9    // EXP1-3 : entrée de données (DIN) de la matrice
#ifndef MATRIX_W
  #define MATRIX_W 32
#endif
#ifndef MATRIX_H
  #define MATRIX_H 8
#endif
#ifndef MATRIX_BRIGHTNESS
  #define MATRIX_BRIGHTNESS 10       // 0-255 : luminosité réduite par défaut pour les essais
#endif
// Câblage des LED de la matrice (à régler avec le mode DISP si le texte est à l'envers, miroir ou brouillé)
#ifndef MATRIX_COLUMN_MAJOR
  #define MATRIX_COLUMN_MAJOR 1      // 1 = les LED se suivent colonne par colonne (cas courant), 0 = ligne par ligne
#endif
#ifndef MATRIX_SERPENTINE
  #define MATRIX_SERPENTINE 1        // 1 = zigzag (une colonne/ligne sur deux est inversée), 0 = toutes dans le même sens
#endif
#ifndef MATRIX_FLIP_X
  #define MATRIX_FLIP_X 0            // 1 = miroir gauche/droite
#endif
#ifndef MATRIX_FLIP_Y
  #define MATRIX_FLIP_Y 0            // 1 = miroir haut/bas
#endif
#define DEMO_TEXT "SMASH MAKERS   1P OU 2P   "

#define LED_PIN        PA8
#ifndef NUM_STRIP_LEDS
#define NUM_STRIP_LEDS 60      // 60 LED/m -> 1 m de ruban ; adapter si ton ruban est plus long/court

#endif // NUM_STRIP_LEDS
// Ruban en 4 bandeaux sur une seule ligne de donnees (bandeau 1 = le plus proche de la sortie PA8).
// Studio : LEDs par bandeau ; sinon 4 parts egales de NUM_STRIP_LEDS.
#ifndef LED_SEC1
#define LED_SEC1 (NUM_STRIP_LEDS/4)
#endif
#ifndef LED_SEC2
#define LED_SEC2 (NUM_STRIP_LEDS/4)
#endif
#ifndef LED_SEC3
#define LED_SEC3 (NUM_STRIP_LEDS/4)
#endif
#ifndef LED_SEC4
#define LED_SEC4 (NUM_STRIP_LEDS-LED_SEC1-LED_SEC2-LED_SEC3)
#endif
static_assert(LED_SEC1+LED_SEC2+LED_SEC3+LED_SEC4==NUM_STRIP_LEDS,"LED : la somme des 4 bandeaux doit valoir NUM_STRIP_LEDS");
// Studio : cote de chaque bandeau (0 = bout J1, 1 = mur A, 2 = bout J2, 3 = mur B) et sens inverse.
#ifndef LED_SIDE1
#define LED_SIDE1 0
#endif
#ifndef LED_SIDE2
#define LED_SIDE2 1
#endif
#ifndef LED_SIDE3
#define LED_SIDE3 2
#endif
#ifndef LED_SIDE4
#define LED_SIDE4 3
#endif
#ifndef LED_REV1
#define LED_REV1 0
#endif
#ifndef LED_REV2
#define LED_REV2 0
#endif
#ifndef LED_REV3
#define LED_REV3 0
#endif
#ifndef LED_REV4
#define LED_REV4 0
#endif
static_assert(LED_SIDE1<=3&&LED_SIDE2<=3&&LED_SIDE3<=3&&LED_SIDE4<=3,"LED : cote de bandeau 0..3");
// LED du contour pour un cote et une position u (0..1) dans le sens du tour :
// bout J1 (du mur B vers le mur A) -> mur A (de J1 vers J2) -> bout J2 (du mur A vers le mur B) -> mur B (de J2 vers J1).
// -1 si aucun bandeau n'est pose sur ce cote.
static int ledAt(uint8_t side,float u){
  static const uint8_t sides[4]={LED_SIDE1,LED_SIDE2,LED_SIDE3,LED_SIDE4},revs[4]={LED_REV1,LED_REV2,LED_REV3,LED_REV4};
  static const uint16_t n[4]={LED_SEC1,LED_SEC2,LED_SEC3,LED_SEC4};
  if(u<0)u=0;if(u>1)u=1;int base=0;
  for(int b=0;b<4;++b){if(sides[b]==side){const float k=revs[b]?1.f-u:u;return base+int(k*(n[b]-1)+.5f);}base+=n[b];}
  return -1;
}

#define BUZZER_PIN     PA10   // EXP1-5 : buzzer piézo passif (+) ; (-) sur GND

#define SELECT_MODE_PIN PC15  // E0-STOP signal, button to GND; remove E0-DIAG jumper
#define MODE_BTN_PIN   PC2    // Z-STOP : bouton de service entre le signal et GND (ne pas poser le cavalier DIAG Z)

#include "step_engine.h"
static StepEngine stepEngine;
static Motion::Tracker followers[4];
static bool allDriversReadyForMotion() { return driverOK[0] && driverOK[1] && driverOK[2] && driverOK[3]; }
// Pilotes en jeu : raquettes (X/E0) en PADDLE_MICROSTEPS, balle (Y/Z) en BALL_MICROSTEPS, chacun passant
// seul en SpreadCycle au-dessus de son seuil. Hors jeu (prise d'origine, mesures, tests) = 1/16 StealthChop
// pur, car les seuils StallGuard et les impulsions des prises d'origine sont prevus pour ce reglage.
// TPWMTHRS compare TSTEP (temps entre deux 1/256 de pas, horloge 12 MHz) : 1/16 a v pas/s -> TSTEP=750000/v.
static uint32_t chopperThreshold(uint32_t steps){return steps?(750000UL+steps/2)/steps:0;}
static bool setGameDrivers(bool game){
 stepEngine.halfStepMask=0;
 TMC2209Stepper* drivers[4]={&driverX,&driverY,&driverZ,&driverE0};const char* names[4]={"X","Y","Z","E0"};
 const uint16_t gameMs[4]={PADDLE_MICROSTEPS,BALL_MICROSTEPS,BALL_Z_MICROSTEPS,PADDLE_MICROSTEPS};
 #ifndef FORCE_Z_SPREADCYCLE
 #define FORCE_Z_SPREADCYCLE 0
 #endif
 #ifndef BALL_Y_SPREADCYCLE_ALWAYS
 #define BALL_Y_SPREADCYCLE_ALWAYS 1
 #endif
 #ifndef PADDLE_SPREADCYCLE_ALWAYS
 #define PADDLE_SPREADCYCLE_ALWAYS 1   // raquettes X/E0 : SpreadCycle permanent en jeu (plus de bascule a 20 cm/s)
 #endif
 const uint32_t gameThr[4]={chopperThreshold(PADDLE_SPREADCYCLE_STEPS),chopperThreshold(BALL_SPREADCYCLE_STEPS),
                            chopperThreshold(BALL_Z_SPREADCYCLE_STEPS),chopperThreshold(PADDLE_SPREADCYCLE_STEPS)};
 uint8_t mask=0;
 for(unsigned k=0;k<4;++k){
  TMC2209Stepper&d=*drivers[k];
  const uint16_t ms=game?gameMs[k]:16;
  d.microsteps(ms);d.TPWMTHRS(game?gameThr[k]:0);
  // Y en jeu : SpreadCycle PERMANENT. Sa vitesse en jeu depend de l'angle de la balle et tombe souvent pres
  // du seuil StealthChop/SpreadCycle : avec la gigue des impulsions, le pilote basculait sans arret entre les
  // deux modes (meme cause que Z) -> pas perdus. Hors jeu : StealthChop (StallGuard des prises d'origine).
  if((k==0||k==3)&&PADDLE_SPREADCYCLE_ALWAYS)d.en_spreadCycle(game);
  if(k==1&&BALL_Y_SPREADCYCLE_ALWAYS)d.en_spreadCycle(game);
  if(k==2&&BALL_Z_SPREADCYCLE_ALWAYS)d.en_spreadCycle(game||FORCE_Z_SPREADCYCLE);
  const uint16_t back=d.microsteps();
  if(d.CRCerror||back!=ms){
   Serial.print("ARRET MICROPAS AXE ");Serial.print(names[k]);Serial.print(" DEMANDE=");Serial.print(ms);Serial.print(" LU=");Serial.println(back);
   return false;
  }
  if(ms==8)mask|=1U<<k;
 }
 stepEngine.halfStepMask=mask;
 if(game){
  Serial.print("PILOTES JEU RAQUETTES=1/");Serial.print(PADDLE_MICROSTEPS);Serial.print(" (");Serial.print(PADDLE_SPEED_STEPS/800.0f,1);
  Serial.print(" cm/s) BALLE Y=1/");Serial.print(BALL_MICROSTEPS);Serial.print(" (");Serial.print(BALL_Y_MAX_STEPS/800.0f,1);Serial.print(" cm/s) Z=1/");Serial.print(BALL_Z_MICROSTEPS);Serial.print(" (");Serial.print(BALL_Z_MAX_STEPS/800.0f,1);
  Serial.print(" cm/s) SPREADCYCLE RAQUETTES=");if(PADDLE_SPREADCYCLE_ALWAYS)Serial.print("TOUJOURS");else{Serial.print(PADDLE_SPREADCYCLE_STEPS/800.0f,1);Serial.print(" cm/s");}Serial.print(" BALLE_Y=");if(BALL_Y_SPREADCYCLE_ALWAYS)Serial.print("TOUJOURS");else{Serial.print(BALL_SPREADCYCLE_STEPS/800.0f,1);Serial.print(" cm/s");}Serial.print(" Z=");if(BALL_Z_SPREADCYCLE_ALWAYS)Serial.println("TOUJOURS");else if(BALL_Z_SPREADCYCLE_STEPS)Serial.println(BALL_Z_SPREADCYCLE_STEPS/800.0f,1);else Serial.println("JAMAIS");

  Serial.print("BALLE REBONDS ARRONDIS ACCEL=");Serial.print(BALL_ACCEL/80000.0f,2);Serial.print(" m/s2 ARRONDI=");Serial.print(float(BALL_Y_MAX_STEPS)*BALL_Y_MAX_STEPS/(2.f*BALL_ACCEL)/80.f,1);Serial.println(" mm");
 }
 return true;
}

#ifndef SMASH_LED_DMA
  #define SMASH_LED_DMA 1
#endif
#if ENABLE_DISPLAY || ENABLE_LEDS
  #include "led_dma.h"
  static LedDma ledBus;
  static void ledShow(Adafruit_NeoPixel &pixels) {
    if (pixels.getPin() == PA9) {
      ledBus.matrix = pixels.getPixels(); ledBus.matrixBytes = pixels.numPixels() * 3;
    } else if (pixels.getPin() == PA8) {
      ledBus.strip = pixels.getPixels(); ledBus.stripBytes = pixels.numPixels() * 3;
    }
#if SMASH_LED_DMA
    ledBus.request();
#else
    pixels.show(); // secours bloquant, sans régulation dynamique de courant
#endif
  }
#endif
static void ledPump() {
#if (ENABLE_DISPLAY || ENABLE_LEDS) && SMASH_LED_DMA
  ledBus.budgetMa = settings.ledBudgetMa; ledBus.otherMa = settings.otherLoadsMa;
  ledBus.poll();
  if (ledBus.errors && !faultLatched) {
    faultLatched = true; referenceValid = false; stopAllDrivers(); setFaultText("LED DMA", 9);
    if (serialReady) Serial.println(F("DEFAUT DMA LED : moteurs desactives."));
  }
#endif
}
static void stopAllDrivers() {
  if(homingStopHook)homingStopHook();
  referenceValid=false;
  astraAudio.stop();
  motionStopAndSync();
  digitalWrite(X_ENABLE_PIN, HIGH); digitalWrite(Y_ENABLE_PIN, HIGH);
  digitalWrite(Z_ENABLE_PIN, HIGH); digitalWrite(E0_ENABLE_PIN, HIGH);
  for (auto &r : ramps) r.reset();
}

// ============================================================================
//  2. AFFICHEUR ET LEDS (avec versions "vides" si désactivés)
// ============================================================================
#if ENABLE_DISPLAY
  #include "font5x7.h"
  #include "font_arcade.h"
  Adafruit_NeoPixel matrix = Adafruit_NeoPixel(MATRIX_W * MATRIX_H, MATRIX_PIN, NEO_GRB + NEO_KHZ800);

  static uint32_t fb[MATRIX_W * MATRIX_H];       // image à afficher : couleur de chaque pixel (x, y)
  static uint32_t dispColor32 = 0xFFFFFF;        // couleur du texte
  static bool     mxRainbow = false;             // true : les pixels dessinés prennent une couleur d'arc-en-ciel
  static uint16_t mxPhase = 0;
  static bool     scrolling = false;             // texte défilant en cours
  static const char *scrollText = "";
  static int      scrollX = 0;
  static unsigned long scrollLast = 0;
  static unsigned long flashUntil = 0, flashLast = 0;   // arc-en-ciel sur le score après un point
  static int      lastScoreA = 0, lastScoreB = 0;

  // Position (x, y) -> numéro de la LED sur le ruban de la matrice
  static int mxIndex(int x, int y) {
    if (MATRIX_FLIP_X) x = MATRIX_W - 1 - x;
    if (MATRIX_FLIP_Y) y = MATRIX_H - 1 - y;
    if (MATRIX_COLUMN_MAJOR) return x * MATRIX_H + ((MATRIX_SERPENTINE && (x & 1)) ? (MATRIX_H - 1 - y) : y);
    return y * MATRIX_W + ((MATRIX_SERPENTINE && (y & 1)) ? (MATRIX_W - 1 - x) : x);
  }
  static void mxClear() { memset(fb, 0, sizeof(fb)); }
  static void mxPut(int x, int y, uint32_t c) {
    if (x < 0 || x >= MATRIX_W || y < 0 || y >= MATRIX_H) return;
    if (mxRainbow) c = matrix.ColorHSV(mxPhase + (uint16_t)(x * 2000));
    fb[y * MATRIX_W + x] = c;
  }
  // Met en file la dernière image ; le DMA la transmet pendant que le programme continue.
  static void mxPush() {
    if(thermalOwnsDisplay && !thermalDrawing)return;
    for (int y = 0; y < MATRIX_H; y++)
      for (int x = 0; x < MATRIX_W; x++) matrix.setPixelColor(mxIndex(x, y), fb[y * MATRIX_W + x]);
    ledShow(matrix);
  }
  static int glyphIndex(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    const char *p = c ? strchr(FONT_CHARS, c) : nullptr;
    return p ? (int)(p - FONT_CHARS) : 0;        // caractère inconnu = espace
  }
  static void mxChar(char c, int x, uint32_t col) {
    const uint8_t *g = FONT5X7[glyphIndex(c)];
    for (int cx = 0; cx < 5; cx++)
      for (int ry = 0; ry < 7; ry++)
        if (g[cx] & (1 << ry)) mxPut(x + cx, ry, col);
  }
  static int mxTextWidth(const char *s) { int n = (int)strlen(s); return n ? n * 6 - 1 : 0; }
  static void mxText(const char *s, int x, uint32_t col) { for (; *s; s++, x += 6) mxChar(*s, x, col); }

  // Score : J1 à gauche (vert), J2 à droite (bleu), filet pointillé au milieu
  static void renderScore(int a, int b) {
    const bool rb = mxRainbow;
    mxClear();
    mxRainbow = false;
    for (int y = 0; y < MATRIX_H; y += 2) mxPut(MATRIX_W / 2 - 1, y, matrix.Color(60, 60, 60));
    mxRainbow = rb;
    char s[8];
    snprintf(s, sizeof(s), "%d", a % 100);
    mxText(s, (MATRIX_W / 2 - 1 - mxTextWidth(s)) / 2, matrix.Color(78, 248, 255));
    snprintf(s, sizeof(s), "%d", b % 100);
    mxText(s, MATRIX_W / 2 + (MATRIX_W / 2 - mxTextWidth(s)) / 2, matrix.Color(251, 98, 255));
  }

  static void dispBegin()  { matrix.begin(); matrix.setBrightness(settings.matrixBrightness); mxClear(); mxPush(); }
  static void dispSetColor(uint8_t r, uint8_t g, uint8_t b) { dispColor32 = matrix.Color(r, g, b); }
  // Texte fixe centré (les erreurs s'affichent en rouge)
  static void dispPrint(const char *t) {
    scrolling = false; flashUntil = 0; mxRainbow = false;
    uint32_t col = (strcmp(t, "ERR") == 0 || strcmp(t, "STAL") == 0) ? matrix.Color(255, 0, 0) : dispColor32;
    mxClear();
    mxText(t, (MATRIX_W - mxTextWidth(t)) / 2, col);
    mxPush();
  }
  static void dispClear()  { scrolling = false; flashUntil = 0; mxRainbow = false; mxClear(); mxPush(); }
  static void dispScore(int a, int b) {
    scrolling = false; mxRainbow = false;
    lastScoreA = a; lastScoreB = b;
    renderScore(a, b);
    mxPush();
  }
  static void dispScoreFlash() { flashUntil = millis() + 1500; flashLast = 0; }   // arc-en-ciel sur le score
  static void dispScroll(const char *t) { scrollText = t; scrollX = MATRIX_W; scrolling = true; flashUntil = 0; scrollLast = 0; }
  // Allume UNE seule LED, par son numéro sur le ruban (sans correspondance) : montre l'ordre réel du câblage
  static void dispRawPixel(int i) {
    if(thermalOwnsDisplay)return;
    for (int j = 0; j < MATRIX_W * MATRIX_H; j++) matrix.setPixelColor(j, j == i ? 0xFFFFFF : 0);
    ledShow(matrix);
  }
  // À appeler souvent : fait avancer le texte défilant ou l'arc-en-ciel du score (images espacées pour ménager les encodeurs)
  static void dispAnimate() {
    unsigned long now = millis();
    if (scrolling) {
      if (now - scrollLast < 60) return;
      scrollLast = now;
      mxClear(); mxRainbow = true; mxPhase += 3000;
      mxText(scrollText, scrollX, 0);
      mxRainbow = false;
      mxPush();
      if (--scrollX < -(int)strlen(scrollText) * 6) scrollX = MATRIX_W;
      return;
    }
    if (flashUntil) {
      if ((int32_t)(now - flashUntil) >= 0) { flashUntil = 0; mxRainbow = false; renderScore(lastScoreA, lastScoreB); mxPush(); return; }
      if (now - flashLast < 90) return;
      flashLast = now;
      mxPhase += 4000; mxRainbow = true;
      renderScore(lastScoreA, lastScoreB);
      mxRainbow = false;
      mxPush();
    }
  }
#else
  static void dispBegin()  {}
  static void dispSetColor(uint8_t, uint8_t, uint8_t) {}
  static void dispPrint(const char *s) {remoteMessage(s);}
  static void dispClear()  {}
  static void dispScore(int, int) {}
  static void dispScoreFlash() {}
  static void dispScroll(const char *s) {remoteMessage(s);}
  static void dispRawPixel(int) {}
  static void dispAnimate(){}
#endif

#if ENABLE_LEDS
  Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_STRIP_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

#if ENABLE_BUZZER
  static void buzzerBegin() { astraAudio.begin(); }
  static void beep(unsigned int freqHz, unsigned long ms) { astraAudio.beep(freqHz, ms); }  // non bloquant
#else
  static void buzzerBegin() {}
  static void beep(unsigned int, unsigned long) {}
#endif

// Petite mélodie jouée sans bloquer le jeu (une note à la fois, avancée par updateMelody() dans loop())
struct Note { uint16_t hz; uint16_t ms; };
static const Note *melody = nullptr;
static uint8_t melodyLen = 0, melodyIdx = 0;
static unsigned long melodyNext = 0;

static void playMelody(const Note *m, uint8_t n) { melody = m; melodyLen = n; melodyIdx = 0; melodyNext = millis(); }
static void updateMelody() {
  if (!melody) return;
  if ((long)(millis() - melodyNext) < 0) return;
  if (melodyIdx >= melodyLen) { melody = nullptr; return; }
  beep(melody[melodyIdx].hz, melody[melodyIdx].ms);
  melodyNext = millis() + melody[melodyIdx].ms + 15;      // 15 ms de silence entre deux notes
  melodyIdx++;
}

// ============================================================================
//  3. CONSTANTES ET VARIABLES DE JEU
// ============================================================================
GameMode currentMode = MODE_DEMO;
static GameMode selectedGameMode = MODE_1PLAYER;

const long MIN_LIMIT = SafePlay::paddleInsetSteps;
const long MAX_LIMIT = Mechanical::TRAVEL;
const int PADDLE_SIZE = int(SafePlay::paddleMm*SafePlay::stepsPerMm);
const float TABLE_WIDTH  = 1000.0f;   // coordonnees logiques du jeu (ne pas confondre avec les mm)
const float TABLE_HEIGHT = 600.0f;

// Limite validee : 550 mm depuis MIN. Les faces de raquette et marges de rebond
// ci-dessous restent a verifier sur le montage complet, notamment avec le nouveau Y.
const float TABLE_WIDTH_MM = Mechanical::AXIS_TRAVEL[1] / 80.0f;
const float TABLE_HEIGHT_MM = Mechanical::AXIS_TRAVEL[2] / 80.0f;
const float PADDLE_FACE_OFFSET_MM = 30.0f; // face de raquette depuis chaque bord utile
const float BALL_REBOUND_MARGIN_MM = 5.0f; // seuil de rebond avant la face de raquette
const float BALL_SCORE_MARGIN_MM = 5.0f;   // seuil de point derriere la face si la raquette est manquee

static inline float mmToGameX(float mm) {
  return (mm / TABLE_WIDTH_MM) * TABLE_WIDTH;
}
static inline float leftPaddleFaceX()  { return mmToGameX(PADDLE_FACE_OFFSET_MM); }
static inline float rightPaddleFaceX() { return TABLE_WIDTH - mmToGameX(PADDLE_FACE_OFFSET_MM); }
static inline float leftReboundX()    { return mmToGameX(SafePlay::reboundInset()); }
static inline float rightReboundX()   { return TABLE_WIDTH-mmToGameX(SafePlay::reboundInset()); }
static inline float leftScoreX()      { return 0.f; }
static inline float rightScoreX()     { return TABLE_WIDTH; }

static float topWallY(){return SafePlay::yInset()/TABLE_HEIGHT_MM*TABLE_HEIGHT;}
static float bottomWallY(){return TABLE_HEIGHT-topWallY();}


volatile long targetPosJ1 = 0;
volatile long targetPosJ2 = 0;
long currentPosJ1 = 0;
long currentPosJ2 = 0;
long currentBallXSteps = 0;
long currentBallYSteps = 0;

unsigned long lastStepTimeJ1 = 0;
unsigned long lastStepTimeJ2 = 0;
unsigned long lastStepTimeBX = 0;
unsigned long lastStepTimeBY = 0;

uint16_t &scoreJ1 = match.points[0];
uint16_t &scoreJ2 = match.points[1];
char scoreBuffer[16];
bool scoreNeedsUpdate = true;
bool demoTextShown = false;

float ballX = TABLE_WIDTH / 2.0f, ballY = TABLE_HEIGHT / 2.0f;
float ballSpeedX = 4.5f, ballSpeedY = 2.0f;
unsigned long lastBallUpdate = 0;
const unsigned long ballUpdateIntervalMs = 1;
static bool ballRepositioning = true;
static float ballActualVelocityX = 0, ballActualVelocityY = 0;
static uint32_t ballLastTurnWaitMs=0,ballMaxTurnWaitMs=0;
static float ballTimeScale = 0;

// Sons du jeu (fréquence en Hz, durée en ms) : à ajuster ici
#define SND_WALL_HZ      440   // rebond sur le haut / bas de la table
#define SND_WALL_MS      25
#define SND_PADDLE1_HZ   880   // balle renvoyée par le joueur 1
#define SND_PADDLE1_MS   40
#define SND_PADDLE2_HZ   660   // balle renvoyée par le joueur 2
#define SND_PADDLE2_MS   40
// Point marqué : petite montée, jouée en même temps que l'arc-en-ciel des LED
static const Note JINGLE_SCORE[] = {
  {523, 100}, {659, 100}, {784, 100}, {1047, 100}, {784, 80}, {1047, 300}
};

// Son de jeu : silencieux pendant la démo
static void gameBeep(unsigned int, unsigned long) {} // game uses sampled Astra sounds

// ============================================================================
//  4. LEDS : FOND BLANC, FLASH D'IMPACT, ARC-EN-CIEL SUR UN POINT MARQUÉ
// ============================================================================
//  - pendant la partie : le ruban reste allumé en blanc (PLAY_WHITE_LEVEL)
//  - à chaque impact de la balle : un flash lumineux apparaît à l'endroit du choc puis s'étale et s'estompe
//  - quand un point est marqué : arc-en-ciel animé sur tout le ruban, puis fondu vers le blanc
//  - mode démo : arc-en-ciel continu (comme avant)
static void synchronizedStripTick(const smash_link::State& state, uint32_t now);
static void ledsBegin() {
#if ENABLE_LEDS
  strip.begin();
  strip.setBrightness(settings.stripBrightness);
  strip.clear();
  ledShow(strip);
#endif
}
void triggerFlash(int, byte, byte, byte) {}
void triggerRainbow() {}
void updateLeds() {} // The common presentation timeline renders the strip in remoteTick().
static void astraEvent(Sfx event, int center) {
  if (faultLatched || paused || (appMode == APP_SMASH && currentMode == MODE_DEMO)) return;
  // Bande LED : effet de frappe / rebond parti de la vraie position de la balle (reglages par jeu dans le Studio).
  {const uint8_t kind=(event==Sfx::PADDLE_LEFT||event==Sfx::PADDLE_LEFT_HARD)?1:(event==Sfx::PADDLE_RIGHT||event==Sfx::PADDLE_RIGHT_HARD)?2:(event==Sfx::WALL||event==Sfx::WALL_ALT)?3:0;
   if(kind&&!linkLedMaster)smash_lights::noteHit(kind,center,millis());}   // 5d : sinon trame LED de l'ESP32
  if(gameMenu.active==makers::HOCKEY){
    if(event==Sfx::PADDLE_LEFT_HARD)hockeyNote(hockey_event::SHOT_J1);
    else if(event==Sfx::PADDLE_RIGHT_HARD)hockeyNote(hockey_event::SHOT_J2);
    else if(event==Sfx::PADDLE_LEFT)hockeyNote(hockey_event::SAVE_J1);
    else if(event==Sfx::PADDLE_RIGHT)hockeyNote(hockey_event::SAVE_J2);
    else if(event==Sfx::WALL||event==Sfx::WALL_ALT)hockeyNote(hockey_event::BOARD);
  }
  remoteEvent(event);
}

// ============================================================================
//  4b. MODE SERVICE : BOUTON, MENU ET RESPIRATION DES LEDS
// ============================================================================
const uint16_t LONG_PRESS_MS      = 800;    // menu : appui long = valider
const uint16_t BACK_TO_SERVICE_MS = 1500;   // pendant un mode : appui long = redémarrage
const uint16_t BREATH_PERIOD_MS   = 3200;   // durée d'une respiration complète
const uint16_t HOMING_CONFIRM_MS  = 5000;   // délai pour confirmer le mode HOMING

static const char *const APP_NAMES[APP_COUNT] = { "SMASH", "TEST", "HOME", "DISP", "ENC", "DIAG", "LED", "CFG", "ZERO" };
struct Rgb { uint8_t r, g, b; };
static const Rgb APP_COLORS[APP_COUNT] = { {0, 255, 80}, {0, 90, 255}, {255, 70, 0}, {170, 0, 255}, {0, 220, 220}, {255, 190, 0}, {255, 0, 100}, {100, 160, 255}, {255, 50, 0} };  // SMASH vert, TEST bleu, HOME orange, DISP violet

static inline bool modeBtn() { return digitalRead(MODE_BTN_PIN) == LOW; }

#if ENABLE_LEDS
static void ledsOff() { for (int i = 0; i < NUM_STRIP_LEDS; i++) strip.setPixelColor(i, 0); ledShow(strip); }

// Respiration : luminosité sinusoïdale (au carré = courbe plus douce), couleur selon le mode affiché.
// Transmission matérielle sur TIM1/DMA ; rendu du menu à 25 images/s.
static void serviceBreathe(AppMode m) {
  static uint32_t last = 0;
  uint32_t now = millis();
  ledPump();
  remoteTick();
  if (now - last < 40) return;
  last = now;
  float ph = (float)(now % BREATH_PERIOD_MS) * (6.2831853f / (float)BREATH_PERIOD_MS);
  float k = (sinf(ph - 1.5707963f) + 1.0f) * 0.5f;     // 0 -> 1 -> 0
  k = 0.03f + 0.97f * k * k;                            // jamais complètement éteint
  const Rgb &c = APP_COLORS[m];
  uint32_t col = strip.Color((uint8_t)(c.r * k), (uint8_t)(c.g * k), (uint8_t)(c.b * k));
  for (int i = 0; i < NUM_STRIP_LEDS; i++) strip.setPixelColor(i, col);
  ledShow(strip);
}
#else
static void ledsOff() {}
static void serviceBreathe(AppMode) {remoteTick();}
#endif

enum Press : uint8_t { PRESS_NONE, PRESS_SHORT, PRESS_LONG, PRESS_NEXT, PRESS_PREV, PRESS_OK };

// ---- Menu service au codeur J1 ----
// Lecture par scrutation : dans le menu service les interruptions des codeurs ne sont pas encore branchees.
// SERVICE_ENC_STEP fronts par cran de menu (600 imp/tour x 4 fronts = 2400 fronts/tour -> 600 = un quart de tour).
#ifndef SERVICE_ENC_STEP
#define SERVICE_ENC_STEP 600
#endif
// Lecture par interruptions (A et B, chaque front) : une scrutation ratait des fronts avec un codeur 600 imp/tour.
// Ces interruptions ne servent qu'au menu service ; elles sont retirees avant de brancher celles du jeu.
static volatile int32_t svcEncCount = 0; static volatile uint8_t svcEncState = 0;
static bool svcBtnPrev = false; static uint32_t svcBtnAt = 0;
static inline uint8_t svcEncRead() { return uint8_t(((digitalRead(J1_ENC_A) == HIGH) << 1) | (digitalRead(J1_ENC_B) == HIGH)); }
static void svcEncIsr() {
  static const int8_t T[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  const uint8_t s = svcEncRead();
  svcEncCount += T[(svcEncState << 2) | s]; svcEncState = s;
}
static void svcInputBegin() {
  pinMode(J1_ENC_A, INPUT_PULLUP); pinMode(J1_ENC_B, INPUT_PULLUP);
  pinMode(BTN_1P_PIN, INPUT_PULLUP); pinMode(BTN_2P_PIN, INPUT_PULLUP);
  noInterrupts(); svcEncState = svcEncRead(); svcEncCount = 0; interrupts();
  attachInterrupt(digitalPinToInterrupt(J1_ENC_A), svcEncIsr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(J1_ENC_B), svcEncIsr, CHANGE);
  svcBtnPrev = digitalRead(BTN_1P_PIN) == LOW; svcBtnAt = millis();
}
static void svcInputEnd() {
  detachInterrupt(digitalPinToInterrupt(J1_ENC_A)); detachInterrupt(digitalPinToInterrupt(J1_ENC_B));
}
static int8_t svcEncPoll() {               // +1 / -1 quand un cran de menu est atteint
  noInterrupts(); const int32_t c = svcEncCount; interrupts();
  const int8_t sign = settings.reverse[0] ? -1 : 1;
  if (c >= SERVICE_ENC_STEP) { noInterrupts(); svcEncCount -= SERVICE_ENC_STEP; interrupts(); return sign; }
  if (c <= -SERVICE_ENC_STEP) { noInterrupts(); svcEncCount += SERVICE_ENC_STEP; interrupts(); return int8_t(-sign); }
  return 0;
}
static bool svcOkPoll() {                  // front d'appui du bouton J1 (anti-rebond 30 ms)
  const bool down = digitalRead(BTN_1P_PIN) == LOW; const uint32_t now = millis();
  if (down == svcBtnPrev || now - svcBtnAt < 30) return false;
  svcBtnPrev = down; svcBtnAt = now; return down;
}

// Entree SERVICE du choix des jeux : on note la demande dans un registre de sauvegarde (TAMP, garde au reset)
// puis on redemarre : la carte repart moteurs coupes directement dans le menu service.
#define SERVICE_BOOT_MAGIC 0x5E7C1CE5UL
static void backupAccess() { __HAL_RCC_PWR_CLK_ENABLE(); HAL_PWR_EnableBkUpAccess(); __HAL_RCC_RTCAPB_CLK_ENABLE(); }
static bool serviceBootRequested() { backupAccess(); const bool r = TAMP->BKP0R == SERVICE_BOOT_MAGIC; if (r) TAMP->BKP0R = 0; return r; }

// Attend un appui (timeoutMs écoulé -> PRESS_NONE). Appui long validé dès qu'il atteint LONG_PRESS_MS,
// puis on attend le relâchement pour ne pas re-déclencher.
static Press readPress(AppMode shown, uint32_t timeoutMs) {
  uint32_t t0 = millis();
  while (!modeBtn()) {
    serviceBreathe(shown);
    const int8_t turn = svcEncPoll();
    if (turn) return turn > 0 ? PRESS_NEXT : PRESS_PREV;
    if (svcOkPoll()) return PRESS_OK;
    if (timeoutMs && millis() - t0 >= timeoutMs) return PRESS_NONE;
  }
  delay(20);                                   // anti-rebond
  if (!modeBtn()) return PRESS_NONE;
  t0 = millis();
  Press p = PRESS_SHORT;
  while (modeBtn()) {
    serviceBreathe(shown);
    if (p == PRESS_SHORT && millis() - t0 >= LONG_PRESS_MS) { p = PRESS_LONG; beep(1800, 120); }
  }
  delay(40);                                   // anti-rebond au relâchement
  return p;
}

// Le mode HOMING pousse les axes vers leurs butées mécaniques : confirmation par un 2e appui long.
static void showMode(AppMode m) {
  dispSetColor(APP_COLORS[m].r, APP_COLORS[m].g, APP_COLORS[m].b);
  dispPrint(APP_NAMES[m]);
}

static bool confirmHoming() {
  dispSetColor(255, 70, 0);
  dispPrint("OK?");
  beep(500, 150);
  Press p;
  do p = readPress(APP_HOMING, HOMING_CONFIRM_MS); while (p == PRESS_NEXT || p == PRESS_PREV);
  return p == PRESS_LONG || p == PRESS_OK;   // appui long service ou bouton J1
}

static AppMode serviceMenu() {
  remoteMenu=true;
  svcInputBegin();
  AppMode sel = APP_SMASH;
  dispSetColor(255, 255, 255);
  dispPrint("SERV");
  beep(900, 60);
  uint32_t t0 = millis();
  while (millis() - t0 < 900) serviceBreathe(sel);   // laisse lire "SERV" en respirant
  showMode(sel);
  while (true) {
    Press p = readPress(sel, 0);
    if (p == PRESS_SHORT || p == PRESS_NEXT || p == PRESS_PREV) {   // codeur J1 dans les 2 sens, bouton service = suivant
      sel = (AppMode)(p == PRESS_PREV ? (sel + APP_COUNT - 1) % APP_COUNT : (sel + 1) % APP_COUNT);
      showMode(sel);
      beep(1000, 25);
    } else if (p == PRESS_LONG || p == PRESS_OK) {                 // appui long service ou bouton J1 = entrer
      if (sel == APP_HOMING && !confirmHoming()) { showMode(sel); continue; }
      remoteMenu=false;
      return sel;
    }
  }
}

// Appelée en permanence pendant un mode : appui long = redémarrage (retour au menu si le bouton reste maintenu).
// Sert aussi d'arrêt rapide pendant un homing / test moteur (appelée depuis pulseStepPin).
#include "thermal_runtime.h"
// Essai LED du Studio : si un essai tourne, il remplace le rendu du jeu sur le ruban (voir synchronized_strip.h).
static int8_t ledTestSection = -1;   // -1 = pas d'essai, 0 = les 4 bandeaux, 1..4 = un seul
static void ledTestRun();
#include "display_link.h"
static void modeButtonTick() {
  if(aiStopRequested){bool report=!faultLatched;faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();if(report)setFaultText("STOP BOUTON",9);if(report&&serialReady)Serial.println("ARRET STOP PHYSIQUE PC2 - moteurs desactives.");return;}
  if (stepEngine.begun && !paused && !faultLatched) {
    if (appMode == APP_ENCODER) motionControlTick(true);
    else if (appMode == APP_SMASH && referenceValid) motionControlTick(false);
  }
  astraAudio.poll();
  if (astraAudio.failed() && !faultLatched) {faultLatched=true;paused=true;stopAllDrivers();setFaultText("AUDIO ESP32",9);if(serialReady)Serial.println(F("ARRET: ECHEC AUDIO (CODEC/ESP32) - moteurs desactives."));}
  if(stallGuardEnabled())thermalExclusive=true;
  thermalPoll();
  thermalDisplayTick();
  ledPump();
  motionPollFault();
  if (serialReady) serialTick();
  if (faultLatched) astraAudio.stop();
  remoteTick();
  static bool down = false;
  static uint32_t t0 = 0;
  // Duree d'appui = du premier au DERNIER echantillon vu enfonce, avec des echantillons rapproches
  // (< 100 ms). Avant : du premier echantillon jusqu'au relachement ; un seul parasite suivi d'un
  // blocage de la boucle de 0,5 s comptait comme un appui de 0,5 s -> pause (ou redemarrage) intempestif.
  static uint32_t lastSeen = 0;
  const bool pressed = modeBtn();
  const uint32_t nowMs = millis();
  if (!pressed) {
    if (down) { const uint32_t held = lastSeen - t0;
      if (held >= 40 && held < BACK_TO_SERVICE_MS)
        if (appMode == APP_SMASH || appMode == APP_ENCODER) togglePause(); }
    down = false; return;
  }
  if (!down || nowMs - lastSeen > 100) { down = true; t0 = lastSeen = nowMs; return; }
  lastSeen = nowMs;
  if (lastSeen - t0 >= BACK_TO_SERVICE_MS) {
    stopAllDrivers(); NVIC_SystemReset();
  }
}

// Pause qui reste à l'écoute du bouton
static void idleMs(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { modeButtonTick(); delay(10); }
}

// Mode DISP : teste la matrice LED sans toucher aux moteurs
//  1) "SMASH" fixe : texte à l'endroit ? sinon règle MATRIX_FLIP_X / MATRIX_FLIP_Y / MATRIX_COLUMN_MAJOR / MATRIX_SERPENTINE
//  2) balayage : UNE LED allumée à la fois, dans l'ordre réel du câblage (0, 1, 2, ...) : montre comment le ruban serpente
//  3) score 3 - 7 avec l'arc-en-ciel du point marqué
//  4) mini-jeu animé (simulation visuelle uniquement)
//  5) texte défilant de l'écran d'attente
static void displaySmashAnimation() {
#if ENABLE_DISPLAY
  dispClear();
  // Les coordonnées sont en pixels ; aucun appel aux moteurs ou à la logique du jeu.
  const int left = 1, right = MATRIX_W - 3;
  const int paddleH = MATRIX_H < 4 ? MATRIX_H : 4;
  if (right - left < 6 || MATRIX_H < 4) return;
  int x = MATRIX_W / 2, y = MATRIX_H / 2;
  int dx = 1, dy = 1;
  int trailX[3] = {-1, -1, -1}, trailY[3] = {-1, -1, -1};
  uint32_t lastFrame = millis();
  const uint32_t started = lastFrame;
  uint16_t hue = 32768;
  while (millis() - started < 10000UL) {
    modeButtonTick();
    if(faultLatched) break;
    updateLeds();
    if (millis() - lastFrame < 120) { delay(1); continue; }
    lastFrame = millis();
    // hue follows the last paddle; // transition continue des couleurs, avec bouclage naturel
    for (int i = 2; i > 0; --i) { trailX[i] = trailX[i-1]; trailY[i] = trailY[i-1]; }
    trailX[0] = x; trailY[0] = y;
    if (x + dx < left + 2 || x + dx > right - 2) {
      const bool leftHit=dx<0; dx=-dx; hue=leftHit?32768:54613;
      astraEvent(leftHit?Sfx::PADDLE_LEFT:Sfx::PADDLE_RIGHT,leftHit?0:NUM_STRIP_LEDS-1);
    }
    if (y + dy < 0 || y + dy > MATRIX_H - 2) {
      dy=-dy; astraEvent(Sfx::WALL,x*(NUM_STRIP_LEDS-1)/MATRIX_W);
    }
    x += dx; y += dy;
    mxClear();
    for (int row = 0; row < MATRIX_H; row += 2)
      mxPut(MATRIX_W / 2, row, matrix.Color(12, 12, 12));
    // Les deux raquettes suivent la balle avec une légère différence de position.
    const int p1 = constrain(y - paddleH / 2, 0, MATRIX_H - paddleH);
    const int p2 = constrain(y - paddleH / 2 + dy, 0, MATRIX_H - paddleH);
    for (int row = 0; row < paddleH; ++row) {
      for (int col = 0; col < 2; ++col) {
        mxPut(left + col, p1 + row, matrix.Color(78,248,255));
        mxPut(right + col, p2 + row, matrix.Color(251,98,255));
      }
    }
    for (int i = 2; i >= 0; --i)
      for (int row = 0; row < 2; ++row)
        for (int col = 0; col < 2; ++col)
          if (trailX[i] >= 0 && trailY[i] >= 0)
            mxPut(trailX[i] + col, trailY[i] + row,
                  matrix.ColorHSV((uint16_t)(hue - (i+1)*1400), 255, 60 / (i+1)));
    for (int row = 0; row < 2; ++row)
      for (int col = 0; col < 2; ++col)
        mxPut(x + col, y + row, matrix.ColorHSV(hue));
    mxPush();
  }
  dispClear();
#endif
}

// Un seul mot à la fois : sortie complète de SMASH, puis entrée de MAKERS.
static void displayTitleUp() {
#if ENABLE_DISPLAY
  dispClear();
  const char *lines[2] = {"SMASH", "MAKERS"};
  for (int line = 0; line < 2; ++line) {
    for (int top = MATRIX_H; top >= -7; --top) {
      mxClear();
      int width = -1;
      for (const char *c = lines[line]; *c; ++c)
        width += ARCADE_WIDTH[strchr(ARCADE_CHARS, *c) - ARCADE_CHARS] + 1;
      int startX = (MATRIX_W - width) / 2;
      for (int letter = 0; lines[line][letter]; ++letter) {
        const int index = strchr(ARCADE_CHARS, lines[line][letter]) - ARCADE_CHARS;
        const int glyphW = ARCADE_WIDTH[index];
        for (int row = 0; row < 7; ++row)
          for (int col = 0; col < glyphW; ++col)
            if (ARCADE_ROWS[index][row] & (1 << (glyphW - 1 - col)))
              mxPut(startX + col, top + row, matrix.Color(255, 255, 255));
        startX += glyphW + 1;
      }
      mxPush();
      // Courte pause quand le mot est entièrement visible.
      idleMs(top == 0 ? 800 : 120);
    }
    dispClear();
    idleMs(300); // séparation visible entre les deux mots et avant l'animation
  }
  dispClear();
#endif
}

static void displayTest() {
  Serial.println(F("Test matrice : 1) SMASH  2) balayage des LED  3) score + arc-en-ciel  4) titre montant  5) mini-SMASH anime  6) texte defilant"));
  dispSetColor(255, 255, 255);
  dispPrint("SMASH");
  idleMs(2500);
  for (int i = 0; i < MATRIX_W * MATRIX_H; i++) { dispRawPixel(i); idleMs(30); }
  dispScore(3, 7);
  dispScoreFlash();
  uint32_t t0 = millis();
  while (millis() - t0 < 3000) { dispAnimate(); modeButtonTick(); }
  displayTitleUp();
  displaySmashAnimation();
  dispScroll(DEMO_TEXT);
  t0 = millis();
  while (millis() - t0 < 12000) { dispAnimate(); modeButtonTick(); }
  dispClear();
}

// ============================================================================
//  5. TMC2209 : CONFIGURATION PAR UART
// ============================================================================
void initSingleDriver(TMC2209Stepper &driver, uint16_t currentmA, bool useSpreadCycle) {
  driver.begin();
  driver.senddelay(2); // TMC2209 multi-node UART: minimum SENDDELAY2 (datasheet4.1.2).
  driver.pdn_disable(true);        // OBLIGATOIRE : libère la broche PDN pour l'UART
  driver.I_scale_analog(false);    // courant réglé par UART, pas par le potentiomètre
  driver.mstep_reg_select(true);   // microsteps pris dans le registre (UART)
  driver.toff(4);                  // active l'étage de puissance
  driver.blank_time(24);
  driver.rms_current(currentmA);
  driver.microsteps(16);
  driver.TPOWERDOWN(20); driver.pwm_autograd(true); driver.TPWMTHRS(0);
  driver.intpol(true);            // interpolation interne 256, sans changer les pas/mm côté SKR
  if (useSpreadCycle) {
    driver.en_spreadCycle(true);   // couple maximum
  } else {
    driver.en_spreadCycle(false);  // StealthChop (requis pour StallGuard)
    driver.pwm_autoscale(true);
  }
  if (sgNeeded()) driver.TCOOLTHRS(0xFFFFF);   // nécessaire pour lire StallGuard
}

void setupTMC2209() {
  TMC_SERIAL.begin(TMC_BAUD);
  delay(10);

  initSingleDriver(driverX,  X_CURRENT_MA,  false);
  initSingleDriver(driverY,  Y_CURRENT_MA,  false);
  // StallGuard ne marche qu'en StealthChop : Z en SpreadCycle seulement si on ne l'utilise pas.
  // FORCE_Z_SPREADCYCLE=1 force le SpreadCycle meme si StallGuard est utilise : DIAGNOSTIC UNIQUEMENT,
  // desactive la detection de blocage (BLOCAGE SUSPECT) et la mesure sans capteur sur l'axe Z.
  #ifndef FORCE_Z_SPREADCYCLE
  #define FORCE_Z_SPREADCYCLE 0
  #endif
  initSingleDriver(driverZ, Z_CURRENT_MA,  FORCE_Z_SPREADCYCLE?true:!sgNeeded());
  initSingleDriver(driverE0, E0_CURRENT_MA, false);

  // test_connection() renvoie 0 si la communication UART fonctionne
  driverOK[0] = (driverX.test_connection()  == 0);
  driverOK[1] = (driverY.test_connection()  == 0);
  driverOK[2] = (driverZ.test_connection()  == 0);
  driverOK[3] = (driverE0.test_connection() == 0);

  Serial.println(F("=== Test UART TMC2209 ==="));
  Serial.print(F("X  (addr 0) : ")); Serial.println(driverOK[0] ? F("OK") : F("ECHEC"));
  Serial.print(F("Y  (addr 2) : ")); Serial.println(driverOK[1] ? F("OK") : F("ECHEC"));
  Serial.print(F("Z  (addr 1) : ")); Serial.println(driverOK[2] ? F("OK") : F("ECHEC"));
  Serial.print(F("E0 (addr 3) : ")); Serial.println(driverOK[3] ? F("OK") : F("ECHEC"));
  if (driverOK[0]) { Serial.print(F("Version puce X = 0x")); Serial.println(driverX.version(), HEX); } // 0x21 attendu

  // Même info sur l'afficheur : 4 chiffres X Y Z E0  (1 = OK, 0 = pas de réponse)
  char st[5] = { driverOK[0] ? '1' : '0', driverOK[1] ? '1' : '0',
                 driverOK[2] ? '1' : '0', driverOK[3] ? '1' : '0', 0 };
  dispPrint(st);
}

// ============================================================================
//  6. PILOTAGE DES MOTEURS
// ============================================================================
void pulseStepPin(uint8_t stepPin, uint16_t delayUs) {
  modeButtonTick();                // appui long = arrêt + redémarrage, même en plein homing / test
  if (faultLatched) return;
  digitalWrite(stepPin, HIGH);
  delayMicroseconds(delayUs);
  digitalWrite(stepPin, LOW);
  delayMicroseconds(delayUs);
}

// Chaque moteur fait un aller-retour (1 tour = 3200 pas en 16 microsteps)
void motorTest() {
  struct AxisInfo { uint8_t step; uint8_t dir; const char *name; };
  const AxisInfo axes[4] = {
    { X_STEP_PIN,  X_DIR_PIN,  "X (J1)"      },
    { Y_STEP_PIN,  Y_DIR_PIN,  "Y (balle X)" },
    { Z_STEP_PIN,  Z_DIR_PIN,  "Z (balle Y)" },
    { E0_STEP_PIN, E0_DIR_PIN, "E0 (J2)"     },
  };
  const uint8_t enables[4] = {X_ENABLE_PIN, Y_ENABLE_PIN, Z_ENABLE_PIN, E0_ENABLE_PIN};
  if (!setGameDrivers(false)) { faultLatched = true; stopAllDrivers(); setFaultText("CONFIG DRIVERS", 9); return; }
  for (int a = 0; a < 4; a++) {
    if (!driverOK[a] || faultLatched) continue;
    stopAllDrivers(); digitalWrite(enables[a], LOW);
    Serial.print(F("Test moteur ")); Serial.println(axes[a].name);
    const bool invert[4] = {INVERT_X_DIR, INVERT_Y_DIR, INVERT_Z_DIR, INVERT_E0_DIR};
    MotionRamp testRamp;
    long position = 0;
    for (int d = 0; d < 2 && !faultLatched; d++) {
      const long target = d == 0 ? 200 : 0;
      while (position != target && !faultLatched) {
        modeButtonTick();
        const int movement = testRamp.tick(position, target, 0, 200, micros(),
          settings.speed < 1000 ? settings.speed : 1000, settings.acceleration);
        if (!movement) continue;
        digitalWrite(axes[a].dir, ((movement > 0) != invert[a]) ? HIGH : LOW);
        delayMicroseconds(3);
        pulseStepPin(axes[a].step, 3);
        if (!faultLatched) position += movement;
      }
      idleMs(200);
    }
  }
  stopAllDrivers();
  Serial.println(F("Test moteurs termine."));
}

#include "calibration_runtime.h"

uint32_t stepCount[4] = { 0, 0, 0, 0 };   // pas effectués par axe (X, Y, Z, E0) : sert à la surveillance des blocages

// Les impulsions sont désormais générées par TIM2, hors de la boucle principale.
void updateMotors() { motionControlTick(false); }

// ---------------------------------------------------------------------------
//  Surveillance des blocages pendant le jeu (optionnelle, SMASH_STALL_GUARD=1)
// ---------------------------------------------------------------------------
const unsigned long STALL_CHECK_MS = 50;   // un axe contrôlé toutes les 50 ms, à tour de rôle
const uint32_t STALL_MIN_STEPS = 400;      // mouvement soutenu requis, sinon StallGuard n'est pas fiable
const uint8_t  STALL_HITS_NEEDED = 3;      // blocages consécutifs avant de réagir
uint8_t  stallHits[4] = { 0, 0, 0, 0 };
uint8_t  stallAxis = 0;
unsigned long lastStallCheck = 0;

// Un blocage suspect verrouille les moteurs ; pas de re-homing automatique sur un obstacle.
static void stallRecover(uint8_t axis) {
  Serial.print(F("BLOCAGE SUSPECT axe=")); Serial.println(axis);
  faultLatched = true; referenceValid = false; paused = true;
  stopAllDrivers(); setFaultText("BLOCAGE", axis); beep(300, 300);
  Serial.println(F("Redemarrer et referencer apres controle mecanique."));
}

#include "register_transaction.h"
static RegisterTransaction iaTransaction;
static uint32_t iaTransactionSteps=0;
static void resetGameUart(){iaTransaction=RegisterTransaction{};lastStallCheck=millis();for(auto &hits:stallHits)hits=0;}
static void iaUartFault(){
 thermal.missing(iaTransaction.axis,true);
 faultLatched=true;referenceValid=false;paused=true;stopAllDrivers();setFaultText("UART",iaTransaction.axis);
 Serial.print("ARRET UART AXE=");Serial.print(iaTransaction.axis);Serial.print(" REG=0x");Serial.print(iaTransaction.reg,HEX);
 Serial.print(iaTransaction.badCrc?" CRC_INVALIDE":" ABSENT/TRONQUE");Serial.print(" RX_HEX=");
 for(unsigned j=0;j<iaTransaction.count;++j){if(iaTransaction.rx[j]<16)Serial.print('0');Serial.print(iaTransaction.rx[j],HEX);Serial.print(' ');}Serial.println();
}
static void stallGuardTick() {
 if(!stallGuardEnabled()||faultLatched||paused)return;
 const uint32_t now=micros();
 if(iaTransaction.state==RegisterTransaction::Idle){
  if(millis()-lastStallCheck<STALL_CHECK_MS)return;
  lastStallCheck=millis();uint8_t a=stallAxis;stallAxis=(stallAxis+1)&3;
  iaTransactionSteps=stepCount[a];stepCount[a]=0;
  if(!driverOK[a])return;
  iaTransaction.begin(a,0x6F,now);
 }
 // At most 24 bytes per visit; the next loop always services the motors.
 if(iaTransaction.state==RegisterTransaction::Quiet){
  for(unsigned n=0;n<24&&TMC_SERIAL.available();++n){TMC_SERIAL.read();iaTransaction.stale(micros());}
  if(!TMC_SERIAL.available()&&iaTransaction.ready(micros())&&TMC_SERIAL.availableForWrite()>=4){
   const uint8_t addresses[4]={0,2,1,3};uint8_t request[4]={5,addresses[iaTransaction.axis],iaTransaction.reg,0};request[3]=SmashRegisterReply::crc(request,3);
   TMC_SERIAL.write(request,4);iaTransaction.sent(micros());
  }
 }
 if(iaTransaction.state==RegisterTransaction::Waiting){
  for(unsigned n=0;n<24&&TMC_SERIAL.available()&&iaTransaction.state==RegisterTransaction::Waiting;++n){int b=TMC_SERIAL.read();if(b>=0)iaTransaction.receive(uint8_t(b));}
 }
 iaTransaction.tick(micros());
 if(iaTransaction.state==RegisterTransaction::Failed){iaUartFault();return;}
 if(iaTransaction.state!=RegisterTransaction::Done)return;
 const uint8_t a=iaTransaction.axis;const uint32_t value=iaTransaction.value;
 if(iaTransaction.reg==0x6F){
  thermal.status(a,value,millis());
  if(value&bench::DRIVER_FAULT_MASK){faultLatched=true;referenceValid=false;paused=true;stopAllDrivers();setFaultText((value&3)?"CHAUFFE":"DRIVER",a);Serial.print("ARRET DRIVER AXE=");Serial.print(a);Serial.print(" STATUS=0x");Serial.println(value,HEX);return;}
  // StallGuard n'est valable qu'en StealthChop (bit 30 "stealth" de DRV_STATUS). Raquette passee en
  // SpreadCycle a haute vitesse : pas de lecture, sinon faux "BLOCAGE SUSPECT".
  if(iaTransactionSteps>=STALL_MIN_STEPS&&(value&(1UL<<30))){iaTransaction.begin(a,0x41,micros());return;}
  stallHits[a]=0;
 }else{
  if((value&1023)<=STALL_RUN_THRESHOLD){if(++stallHits[a]>=STALL_HITS_NEEDED){stallHits[a]=0;stallRecover(a);}}else stallHits[a]=0;
 }
 iaTransaction.state=RegisterTransaction::Idle;
}

// ============================================================================
//  7. LOGIQUE DE JEU
// ============================================================================
// ENC : petite excursion relative au point de mise sous tension, sans homing.
// Placer les raquettes au milieu de leur course AVANT de démarrer ce mode.
static const long ENC_TEST_RANGE = 32000; // micro-pas, de chaque côté du départ
static const long ENC_TEST_BACKLOG = 4000;  // micro-pas max d'avance de la consigne sur le moteur : évite un long mouvement après arrêt de la molette (32000 = toute la plage = aucun effet)
static volatile long encTestTarget[2] = {0, 0};
static volatile long encTestPosition[2] = {0, 0};

static void encoderTestInput(uint8_t player, int direction) {   // direction : +1 / -1, inversion déjà appliquée
  if (paused || faultLatched || (appMode==APP_SMASH&&gameMenu.stage!=makers::PLAYING)) return;
  long target = encTestTarget[player] + (long)direction * settings.sensitivity[player];
  const long position = encTestPosition[player];
  target = constrain(target, position - ENC_TEST_BACKLOG, position + ENC_TEST_BACKLOG);
  encTestTarget[player] = constrain(target, -ENC_TEST_RANGE, ENC_TEST_RANGE);
}

static void encoderTestTick() {
  const bool ready[2] = {driverOK[0], driverOK[3]};
  motionControlTick(true);
  // No automatic USB TX while moving; inspect positions with PAUSE then STATUS.
  static uint32_t lastDisplay = 0;
  if (!paused && millis() - lastDisplay >= 700) {
    lastDisplay = millis();
    if (!ready[0] || !ready[1]) { dispPrint("ERR"); return; }
    const uint8_t player = (millis() / 2800) % 2;
    char text[8];
    if ((millis() / 700) % 4 == 0) snprintf(text, sizeof(text), "J%d", player + 1);
    else snprintf(text, sizeof(text), "%ld", (long)((int32_t)encoderCount[player] % 10000));
    dispPrint(text);
  }
}

// Décodage en quadrature : appelé à chaque changement de A ou de B ; ne produit un cran que sur 4 transitions valides
// consécutives dans le même sens, donc un parasite sur une ligne (aller puis retour) s'annule.
#ifndef ENCODER_EDGES
#define ENCODER_EDGES 2
#endif
static_assert(ENCODER_EDGES==2||ENCODER_EDGES==4,"ENCODER_EDGES : 2 ou 4");
static makers::QuadDecoder quadDecoder[2];

static inline bool encoderMenuActive() {
#ifdef SMASH_J1_BENCH
  return false;
#else
  return appMode == APP_SMASH && !faultLatched && gameMenu.stage != makers::PLAYING && gameMenu.stage != makers::INTRO;
#endif
}

void handleEncoderJ1() {
  ++encoderIrq[0];
#if ENCODER_EDGES == 2
  const int8_t step = quadDecoder[0].updateA(digitalRead(J1_ENC_A) == HIGH, digitalRead(J1_ENC_B) == HIGH);
#else
  const int8_t step = quadDecoder[0].update(digitalRead(J1_ENC_A) == HIGH, digitalRead(J1_ENC_B) == HIGH);
#endif
  if (!step) return;
  { const uint32_t us = micros(); if (uint32_t(us - encoderLastStepUs[0]) < ENC_MIN_EDGE_US) { ++encoderRejected[0]; return; } encoderLastStepUs[0] = us; }
  const int direction = step * (settings.reverse[0] ? -1 : 1);
  encoderCount[0] += direction; encoderDirection[0] = direction;
  if (encoderMenuActive()) { menuTurn += MENU_ENC_INVERT ? direction : -direction; return; }
  if (paused || faultLatched || (appMode==APP_SMASH&&gameMenu.stage!=makers::PLAYING)) return;
  if (appMode != APP_SMASH && appMode != APP_ENCODER) return;
  if (appMode == APP_ENCODER) { encoderTestInput(0, direction); return; }
  if (!humanControls(currentMode, 1) || !referenceValid) return;
  if(strangeClockHold()||pointHoldUntil||pointRecentering||ballRunoutFrozen)return;
  targetPosJ1 += direction * strangeControlSign() * settings.sensitivity[0];
  targetPosJ1 = constrain((long)targetPosJ1, MIN_LIMIT, paddleMaximum(1));
}

void handleEncoderJ2() {
  ++encoderIrq[1];
#if ENCODER_EDGES == 2
  const int8_t step = quadDecoder[1].updateA(digitalRead(J2_ENC_A) == HIGH, digitalRead(J2_ENC_B) == HIGH);
#else
  const int8_t step = quadDecoder[1].update(digitalRead(J2_ENC_A) == HIGH, digitalRead(J2_ENC_B) == HIGH);
#endif
  if (!step) return;
  { const uint32_t us = micros(); if (uint32_t(us - encoderLastStepUs[1]) < ENC_MIN_EDGE_US) { ++encoderRejected[1]; return; } encoderLastStepUs[1] = us; }
  const int direction = step * (settings.reverse[1] ? -1 : 1);
  encoderCount[1] += direction; encoderDirection[1] = direction;
  if (encoderMenuActive()) { menuTurn += MENU_ENC_INVERT ? direction : -direction; return; }
  if (paused || faultLatched || (appMode==APP_SMASH&&gameMenu.stage!=makers::PLAYING)) return;
  if (appMode != APP_SMASH && appMode != APP_ENCODER) return;
  if (appMode == APP_ENCODER) { encoderTestInput(1, direction); return; }
  if (!humanControls(currentMode, 2) || !referenceValid) return;
  if(strangeClockHold()||pointHoldUntil||pointRecentering||ballRunoutFrozen)return;
  targetPosJ2 += direction * strangeControlSign() * settings.sensitivity[1];
  targetPosJ2 = constrain((long)targetPosJ2, MIN_LIMIT, paddleMaximum(2));
}

// Difficulte de l'IA (Studio : 1 = Easy, 2 = Medium, 3 = Hard). Par niveau : erreur de visee maxi tiree au
// hasard a chaque balle qui arrive (la raquette touche a +/-40 mm du centre), temps de reaction avant de
// partir vers la balle, et vitesse maxi de la raquette en % de la vitesse validee.
static_assert(AI_LEVEL>=1&&AI_LEVEL<=3,"AI_LEVEL : 1..3"); // defini dans game_catalog.h (niveau propose au menu)
static inline uint8_t aiLevelIndex(){const uint8_t l=gameMenu.level;return l>=1&&l<=3?uint8_t(l-1):uint8_t(AI_LEVEL-1);}
namespace ai_level{
constexpr int16_t ERROR_MM[3]={70,40,18};
constexpr uint16_t REACTION_MS[3]={260,140,60};
constexpr uint8_t SPEED_PCT[3]={45,70,95};
}
// Ancienne IA locale : gardee seulement pour le banc IA sans ESP32 (SMASH_AI_BENCH sans SMASH_FILM).
__attribute__((unused)) static void updateAILocal(){
 static uint32_t last=0;uint32_t elapsed=millis()-last;if(elapsed<10)return;last=millis();
 if(paused||faultLatched||!referenceValid||currentMode==MODE_DEMO||gameMenu.stage!=makers::PLAYING||strangeClockHold()||waitingServe||pointHoldUntil||ballRepositioning||ballRunoutFrozen)return;
#ifdef SMASH_FILM
 float seconds=fminf(.05f,elapsed*.001f);long increment=long(SafePlay::paddleSpeedSteps*seconds);
#else
 float seconds=fminf(.05f,elapsed*.001f);long increment=long(SafePlay::paddleSpeedSteps*seconds*ai_level::SPEED_PCT[aiLevelIndex()]/100.f);
#endif
 for(unsigned player=1;player<=2;++player){if(!aiControls(currentMode,player))continue;
  float aim=ballY;bool incoming=player==1?ballSpeedX<0:ballSpeedX>0;
  if(incoming&&fabsf(ballSpeedX)>.0001f){float plane=player==1?leftReboundX():rightReboundX();float travel=(plane-ballX)/ballSpeedX;aim=SafePlay::fold(ballY+fmaxf(0,travel)*ballSpeedY,topWallY(),bottomWallY());}
#ifdef SMASH_FILM
  // Film IA contre IA : chaque IA vise avec une erreur tiree au hasard a chaque balle qui arrive (jusqu'a
  // +/-55 mm, la raquette touche a +/-40 mm) -> elle rate de temps en temps et les points tombent.
  {static bool wasIncoming[3]={};static float errorMm[3]={};
   if(incoming&&!wasIncoming[player])errorMm[player]=float(random(-55,56));
   wasIncoming[player]=incoming;if(incoming)aim+=errorMm[player]/TABLE_HEIGHT_MM*TABLE_HEIGHT;}
#else
  {static bool wasIncoming[3]={};static float errorMm[3]={};static uint32_t incomingSince[3]={};
   const int16_t e=ai_level::ERROR_MM[aiLevelIndex()];
   if(incoming&&!wasIncoming[player]){errorMm[player]=e?float(random(-e,e+1)):0.f;incomingSince[player]=millis();}
   wasIncoming[player]=incoming;
   if(incoming){
     if(millis()-incomingSince[player]<ai_level::REACTION_MS[aiLevelIndex()])continue; // pas encore reagi : la raquette garde sa cible
     aim+=errorMm[player]/TABLE_HEIGHT_MM*TABLE_HEIGHT;
   }}
#endif
  long goal=long(aim/TABLE_HEIGHT*BALL_RANGE_Y_STEPS)-paddleZOffset(player);goal=constrain(goal,MIN_LIMIT,paddleMaximum(player));
  long old=player==1?targetPosJ1:targetPosJ2;long delta=goal-old;long next=old+constrain(delta,-increment,increment);
  if(player==1)targetPosJ1=next;else targetPosJ2=next;
 }
}


// ---------------------------------------------------------------------------------------------------------
// Etape 4 : l'IA est calculee par l'ESP32 (coeur 1) a partir de la telemetrie. La SKR recoit AI_PADDLE
// (cible + vitesse maxi) et l'applique ici avec la meme rampe qu'avant, dans ses propres limites
// (MIN_LIMIT / paddleMaximum / bornes du moteur de pas), jamais plus vite que la vitesse validee.
// Memes conditions d'arret qu'avant (pause, defaut, service, point, sortie : raquettes figees par freezePaddles).
// Raquettes humaines : inchangees, 100 % codeurs sur la SKR.
// Banc IA sans liaison (SMASH_AI_BENCH sans SMASH_FILM) : ancienne IA locale.
// ---------------------------------------------------------------------------------------------------------
#ifndef AI_CMD_MAX_AGE_MS
#define AI_CMD_MAX_AGE_MS 100   // consigne plus vieille : la raquette garde sa cible (le watchdog de liaison coupe a 150 ms)
#endif
static int32_t aiCmdGoal[3]={};static uint32_t aiCmdSpeed[3]={},aiCmdAt[3]={};static uint16_t aiCmdSeq[3]={};
static uint8_t aiCmdFlags[3]={};static bool aiCmdSeen[3]={};
static uint16_t aiAckSeq=0;static uint32_t aiCmdCount=0,aiCmdStale=0;
static void linkAiCommand(const uint8_t*d,uint8_t len,uint16_t seq,uint32_t now){
  smash_wire::AiPaddle c;if(!smash_wire::unpack(d,len,c)||c.player<1||c.player>2)return;
  const uint8_t p=c.player;
  if(aiCmdSeen[p]&&!smash_wire::seqNewer(seq,aiCmdSeq[p]))return;   // trame en double ou en retard : jamais rejouee
  aiCmdSeen[p]=true;aiCmdSeq[p]=seq;aiCmdGoal[p]=c.goal;aiCmdSpeed[p]=c.speed;aiCmdFlags[p]=c.flags;aiCmdAt[p]=now;
  aiAckSeq=seq;++aiCmdCount;
}
static bool aiGateOpen(){
  return !(paused||faultLatched||!referenceValid||currentMode==MODE_DEMO||gameMenu.stage!=makers::PLAYING||strangeClockHold()||
           waitingServe||pointHoldUntil||ballRepositioning||ballRunoutFrozen);
}
void updateAI(){
#if defined(SMASH_AI_BENCH) && !defined(SMASH_FILM)
 updateAILocal();
#else
 static uint32_t last=0;uint32_t elapsed=millis()-last;if(elapsed<10)return;last=millis();
 if(!aiGateOpen())return;
 const float seconds=fminf(.05f,elapsed*.001f);
 for(uint8_t player=1;player<=2;++player){if(!aiControls(currentMode,player))continue;
  if(!aiCmdSeen[player]||millis()-aiCmdAt[player]>AI_CMD_MAX_AGE_MS){++aiCmdStale;continue;}   // pas de consigne fraiche
  if(aiCmdFlags[player]&smash_wire::AI_HOLD)continue;                                           // l'IA n'a pas encore reagi
  const float speed=fminf(float(aiCmdSpeed[player]),SafePlay::paddleSpeedSteps);
  const long increment=long(speed*seconds);
  long goal=constrain((long)aiCmdGoal[player],MIN_LIMIT,paddleMaximum(player));
  {const unsigned axis=player==1?0:3;const long lo=stepEngine.lowerBound(axis),hi=stepEngine.upperBound(axis);if(hi>lo)goal=constrain(goal,lo,hi);}
  long old=player==1?targetPosJ1:targetPosJ2;long next=old+constrain(goal-old,-increment,increment);
  if(player==1)targetPosJ1=next;else targetPosJ2=next;
 }
#endif
}
// Telemetrie : ce dont l'IA de l'ESP32 a besoin a chaque trame.
static void linkAiInfo(smash_wire::Telemetry&t){
  t.ackSeq=aiAckSeq;
  t.cmdVy=int32_t(ballSpeedX/.015f/TABLE_WIDTH*BALL_RANGE_X_STEPS);
  t.cmdVz=int32_t(ballSpeedY/.015f/TABLE_HEIGHT*BALL_RANGE_Y_STEPS);
  t.aiMask=uint8_t((aiControls(currentMode,1)?1:0)|(aiControls(currentMode,2)?2:0));
  t.aiLevel=uint8_t(aiLevelIndex()+1);
#ifdef SMASH_FILM
  t.aiFilm=1;
#endif
  t.aiGate=aiGateOpen()?1:0;
}
// HELLO : geometrie de l'IA en pas, calculee avec les memes fonctions que l'ancien updateAI.
static void linkAiGeometry(smash_wire::Hello&h){
  h.planeLeft=int32_t(leftReboundX()/TABLE_WIDTH*BALL_RANGE_X_STEPS);
  h.planeRight=int32_t(rightReboundX()/TABLE_WIDTH*BALL_RANGE_X_STEPS);
  h.wallLow=int32_t(topWallY()/TABLE_HEIGHT*BALL_RANGE_Y_STEPS);
  h.wallHigh=int32_t(bottomWallY()/TABLE_HEIGHT*BALL_RANGE_Y_STEPS);
  h.zOffset[0]=paddleZOffset(1);h.zOffset[1]=paddleZOffset(2);
  h.paddleMin=int32_t(MIN_LIMIT);h.paddleMax[0]=int32_t(paddleMaximum(1));h.paddleMax[1]=int32_t(paddleMaximum(2));
  h.zStepsPerMmX1000=uint32_t(float(BALL_RANGE_Y_STEPS)/TABLE_HEIGHT_MM*1000.f);
  h.paddleSpeed=uint32_t(SafePlay::paddleSpeedSteps);
}

// ---------------------------------------------------------------------------------------------------------
// Etape 6 : loi de renvoi preparee par l'ESP32 (ARM_IMPACT), appliquee par la SKR au choc sans attente ni
// trigonometrie (interpolation dans la table cos/sin). Sans ARM_IMPACT recu : calcul local SafePlay::rebound
// (secours, compte dans ARM_MANQUANTS). La decision frappe / rate et toutes les securites restent sur la SKR.
// ---------------------------------------------------------------------------------------------------------
static smash_wire::ArmImpact armLut[3];static bool armValid[3]={};
static uint32_t armReceived=0,armUsed=0,armMissing=0;
static void linkArmCommand(const uint8_t*d,uint8_t len){
  smash_wire::ArmImpact a;if(!smash_wire::unpack(d,len,a)||a.side<1||a.side>2)return;
  armLut[a.side]=a;armValid[a.side]=true;++armReceived;
}
static SafePlay::Bounce linkArmRebound(float vx,float vy,float relative,bool left,unsigned rally){
  const uint8_t side=left?1:2;
  if(!armValid[side]){++armMissing;return SafePlay::rebound(vx,vy,relative,left,rally,TABLE_WIDTH_MM,TABLE_HEIGHT_MM,TABLE_WIDTH,TABLE_HEIGHT);}
  armValid[side]=false;++armUsed;
  const smash_wire::ArmImpact&a=armLut[side];
  relative=fmaxf(-1.f,fminf(1.f,relative));
  float c,s;
  if(fabsf(relative*1.04f)<.22f){c=a.dzCos*1e-4f;s=(vy>=0?1.f:-1.f)*a.dzSin*1e-4f;}   // zone morte : signe de la vitesse Z entrante
  else{const float x=(relative+1.f)*8.f;int i=int(x);if(i>15)i=15;if(i<0)i=0;const float f=x-float(i);
       c=(a.cosQ[i]+(a.cosQ[i+1]-a.cosQ[i])*f)*1e-4f;s=(a.sinQ[i]+(a.sinQ[i+1]-a.sinQ[i])*f)*1e-4f;}
  const float speed=SafePlay::maxSpeedMm*float(a.speedPct>=50&&a.speedPct<=100?a.speedPct:100)*.01f;   // palier de vitesse de l'echange
  return {(left?1.f:-1.f)*speed*c*TABLE_WIDTH/TABLE_WIDTH_MM*.015f,speed*s*TABLE_HEIGHT/TABLE_HEIGHT_MM*.015f,rally>=4&&speed>100&&!(rally&1)};
}

static ServePlacement::Target serveTarget(){
  uint8_t player=gameServer();int32_t paddle=player==2?currentPosJ2:currentPosJ1;
  return ServePlacement::target(player,paddleToBallZ(player,paddle),BALL_RANGE_X_STEPS,BALL_RANGE_Y_STEPS,SafePlay::reboundInsetSteps(player),int32_t(SafePlay::yInset()*80));
}
static void refreshServePlacement(){
  if(!paddleServeAttached||!waitingServe||matchOver||faultLatched||paused)return;
  const auto goal=serveTarget();
  if(stepEngine.serveFollowMode){ballX=float(currentBallXSteps)/BALL_RANGE_X_STEPS*TABLE_WIDTH;ballY=float(currentBallYSteps)/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;return;}
  if(!ballRepositioning&&ServePlacement::ready(goal,currentBallXSteps,currentBallYSteps,gameServer()==2?currentPosJ2:currentPosJ1,gameServer()==2?targetPosJ2:targetPosJ1,followers[gameServer()==2?3:0].velocity,followers[1].velocity,followers[2].velocity)){
    if(stepEngine.startServeFollow(gameServer(),paddleZOffset(gameServer())))return;
  }
  float x=float(goal.x)/BALL_RANGE_X_STEPS*TABLE_WIDTH,z=float(goal.z)/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;
  if(fabsf(Mechanical::ballPosition(ballX,TABLE_WIDTH,BALL_RANGE_X_STEPS)-goal.x)>1||fabsf(Mechanical::ballPosition(ballY,TABLE_HEIGHT,BALL_RANGE_Y_STEPS)-goal.z)>1){
    ballX=x;ballY=z;ballRepositioning=true;ballActualVelocityX=ballActualVelocityY=0;invalidateBallReturn();
  }
}
static bool servePlacementReady(){
  uint8_t player=gameServer();unsigned axis=player==2?3:0;
  if(paddleServeAttached&&stepEngine.serveFollowMode){const auto goal=serveTarget();return fabsf(float(goal.x-currentBallXSteps))<=2&&fabsf(float(goal.z-currentBallYSteps))<=2;}
  return !paddleServeAttached||ServePlacement::ready(serveTarget(),currentBallXSteps,currentBallYSteps,player==2?currentPosJ2:currentPosJ1,player==2?targetPosJ2:targetPosJ1,followers[axis].velocity,followers[1].velocity,followers[2].velocity);
}
// A chaque point marque : les deux raquettes repartent au centre et les compteurs des codeurs
// repartent de 0. Pendant la pause du point, les codeurs ne deplacent plus les raquettes.
// Raquettes figees net sur place (point marque) : la cible devient la position actuelle.
// Point marque : les raquettes freinent net a l'acceleration validee au test de vitesse (7,5 m/s2), en ligne
// droite jusqu'a l'arret, sans l'asservissement (qui freine doucement a 0,75 m/s2 : jusqu'a 30 cm de glisse).
#ifndef PADDLE_STOP_ACCEL
#define PADDLE_STOP_ACCEL 600000
#endif
static volatile bool paddleHardStop[2]={false,false};
static void freezePaddles(){
  ballRunoutFrozen=true;
  noInterrupts();targetPosJ1=currentPosJ1;targetPosJ2=currentPosJ2;paddleHardStop[0]=paddleHardStop[1]=true;interrupts();
}
static void recenterPaddlesForPoint(){
  noInterrupts();
  targetPosJ1=currentPosJ1;targetPosJ2=currentPosJ2; // figees pendant la pause, centrees ensuite (astraTick)
  paddleHardStop[0]=paddleHardStop[1]=true;
  encoderCount[0]=encoderCount[1]=0;
  pointRecentering=true;pointRecenterSince=0;pointRecenterArmed=true;
  interrupts();
}
void resetBall(int server) {
  stepEngine.cancelSegment();
  stepEngine.stopServeFollow();
  ballRepositioning = true;
  ballActualVelocityX = ballActualVelocityY = 0;
  ballTimeScale = 0;
  invalidateBallReturn();
  paddleServeAttached=currentMode!=MODE_DEMO&&!matchOver;
  if(paddleServeAttached){
    const auto goal=serveTarget();
    ballX=float(goal.x)/BALL_RANGE_X_STEPS*TABLE_WIDTH;ballY=float(goal.z)/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;
  }else{ballX=float(Mechanical::AXIS_CENTER[1])/BALL_RANGE_X_STEPS*TABLE_WIDTH;ballY=TABLE_HEIGHT*.5f;} // centre reel entre les lignes de frappe

  float angle=float(random(-35,36))*.01f;
  if(fabsf(angle)<.12f)angle=.22f;
  ballSpeedX=(server==1?1.f:-1.f)*SafePlay::startSpeedMm*cosf(angle)*TABLE_WIDTH/TABLE_WIDTH_MM*.015f;
  ballSpeedY=SafePlay::startSpeedMm*sinf(angle)*TABLE_HEIGHT/TABLE_HEIGHT_MM*.015f;
}

// ---------------------------------------------------------------------------------------------------------
// Etape 5b : l'ESP32 est maitre du menu. Il recoit les entrees (IN_MENU, envoyees plus bas dans checkButtons)
// et renvoie l'etat du menu + l'action (STATE_REQUEST / REQ_MENU), appliques par linkStateRequest().
// menuApplyAction() garde exactement les effets d'avant sur la SKR (remise a zero, depart de partie, service).
// Tant que l'ESP32 n'a rien envoye (demarrage, ancien firmware ESP32), et pour les bancs / FILM : menu local.
// ---------------------------------------------------------------------------------------------------------
static bool linkMenuMaster=false;
static uint32_t linkMenuWaitSince=0;   // entree de menu envoyee, reponse de l'ESP32 attendue
static bool menuApplyAction(makers::Action action){
  if(action==makers::SHOW_MENU){
    astraAudio.stop();
    currentMode=MODE_DEMO;match.reset(1);servicePlayer=1;matchOver=false;pendingWinner=0;
    pointHoldUntil=matchAlertAt=0;rallyHits=0;waitingServe=true;scoreNeedsUpdate=true;
    resetBall(1);return true;
  }
  if(action==makers::ENTER_SERVICE){
    stopAllDrivers();astraAudio.stop();
    if(serialReady)Serial.println(F("MENU SERVICE : redemarrage moteurs coupes."));
    backupAccess();TAMP->BKP0R=SERVICE_BOOT_MAGIC;delay(30);NVIC_SystemReset();
  }
  if(action==makers::SHOW_PLAYERS){currentMode=MODE_DEMO;scoreNeedsUpdate=true;return true;}
  if(action==makers::START_MATCH){
    currentMode=selectedGameMode;match.reset(1);servicePlayer=1;gameSession.begin(gameMenu.active,millis());hockeyCue=hockey_event::NONE;hockeyCueAt=0;
    scoreNeedsUpdate=true;demoTextShown=false;matchOver=false;
    pointHoldUntil=matchAlertAt=0;pendingWinner=0;rallyHits=0;waitingServe=true;
    visualPhaseAt=millis();resetBall(gameServer());astraEvent(Sfx::BOOT);return true;
  }
  return false;
}
void checkButtons() {
  refreshServePlacement();
#if defined(SMASH_AI_BENCH) && !defined(SMASH_J1_BENCH)
#ifdef SMASH_FILM
  // Film : appui sur 1P ou 2P = homing complet puis partie IA contre IA (pas besoin de la commande USB RUN).
  if(!aiBenchStarted&&(button1Edge||button2Edge))aiBenchStart();
  if(aiBenchStarted&&gameMenu.tick(millis()))scoreNeedsUpdate=true; // fin de l'intro -> partie
#endif
  return; // No buttons or encoders needed for the two bots.
#endif
  if(faultLatched||paused){
    // Etape 5b : un codeur tourne dans le menu alors que la table est en pause / en defaut -> le signaler
    static uint32_t warnAt=0;noInterrupts();const int16_t turn=menuTurn;interrupts();
    if(encoderMenuActive()&&(turn>=MENU_ENC_STEPS||turn<=-MENU_ENC_STEPS||button1Edge||button2Edge||selectModeEdge)&&uint32_t(millis()-warnAt)>2000){
      warnAt=millis();Serial.println(paused?F("MENU> IGNORE : table en PAUSE (bouton pause ou commande RESUME)"):F("MENU> IGNORE : table en DEFAUT"));}
    return;
  }
  if(matchOver&&gameMenu.stage!=makers::RESULTS)gameMenu.result(millis());
  // Menu navigation is allowed without changing any motor reference. Starting
  // a match still requires both physical origins and a synchronized ESP32.
  const bool ready=referenceValid&&gamePeerReady();
  const bool canStart=gameMenu.stage==makers::CHOOSE_PLAYERS||gameMenu.stage==makers::RESULTS;
#ifdef SMASH_J1_BENCH
  const bool menuEdge=false; // banc J1 contre IA : pas de menu, le bouton de sélection est ignoré
#else
  bool menuEdge=selectModeEdge;int8_t menuDir=1;
  {
    static uint32_t lastMenuTurn=0;
    if(!encoderMenuActive()||uint32_t(millis()-gameMenu.since)<1500){menuTurn=0;} // 1,5 s de garde apres chaque changement d'etape (raquettes encore tournees en fin de match)
    else{
      noInterrupts();int16_t t=menuTurn;interrupts();
      if(t>=MENU_ENC_STEPS||t<=-MENU_ENC_STEPS){
        noInterrupts();menuTurn=0;interrupts();
        if(uint32_t(millis()-lastMenuTurn)>=250){menuEdge=true;menuDir=t>0?1:-1;lastMenuTurn=millis();}
      }
    }
  }
#endif
  const bool menuJ1=button1Edge&&(!canStart||ready),menuJ2=button2Edge&&(!canStart||ready);
  if(menuEdge||menuJ1||menuJ2){
    linkInputEvent(uint8_t((menuEdge?1:0)|(menuJ1?2:0)|(menuJ2?4:0)),smash_wire::IN_MENU,menuDir<0?0xFFFFu:1u,millis());   // etape 5a/5b
    if(linkMenuMaster){if(gameMenu.stage!=makers::PLAYING)linkMenuWaitSince=millis()|1;   // 5d : pas d'attente en partie
#ifdef DEBUG_UART_LINK   // trace detaillee du menu (desactivee par defaut)
      Serial.print(F("MENU> entree envoyee a l'ESP32 :"));if(menuEdge)Serial.print(menuDir>0?F(" CRAN+"):F(" CRAN-"));
      if(menuJ1)Serial.print(F(" J1"));if(menuJ2)Serial.print(F(" J2"));Serial.println();
#endif
    }
  }
  if(linkMenuWaitSince&&uint32_t(millis()-linkMenuWaitSince)>400){linkMenuWaitSince=0;Serial.println(F("MENU> PAS DE REPONSE DE L'ESP32 (400 ms) : verifier que l'ESP32 est en etape 5b"));}
  if(!linkMenuMaster){   // etape 5b : sans ESP32 maitre (demarrage, ancien firmware), menu local comme avant
    auto action=gameMenu.input(menuEdge,menuJ1,menuJ2,millis(),menuDir);
    selectedGameMode=GameMode(gameMenu.players);
    if(menuApplyAction(action))return;
    if(gameMenu.tick(millis())){scoreNeedsUpdate=true;return;}
  }
  if(gameMenu.stage!=makers::PLAYING||!ready||(!button1Edge&&!button2Edge))return;
  if(!linkRulesMaster&&waitingServe&&!ballRepositioning&&!pointHoldUntil&&!pointRecentering&&!match.betweenSets){   // 5c : sinon service decide par l'ESP32
    if(!servePlacementReady()||!ServePlacement::pressed(soloPlayer(currentMode)?soloPlayer(currentMode):gameServer(),button1Edge,button2Edge))return;
    paddleServeAttached=false;stepEngine.stopServeFollow();
    waitingServe=false;rallyHits=0;lastBallUpdate=millis();astraEvent(Sfx::LAUNCH);
  }
}

#include "astra_game.h"
// Etape 5b : demandes de l'ESP32 (STATE_REQUEST). Chaque demande n'est executee qu'une fois (seq_id) et son
// numero revient a l'ESP32 dans ack_seq_id. HOME / ARM / PAUSE / RESUME / STOP passent par les memes commandes
// que l'USB (memes refus et memes securites). Le bouton d'arret PC2, StallGuard et les limites restent locaux.
static void executeCommand(char *line);
static uint16_t linkStateSeq=0;static bool linkStateSeen=false;static uint32_t linkStateCount=0;
static void linkStateRequest(const uint8_t*d,uint8_t len,uint16_t seq){
  if(len==smash_wire::RULES_SIZE){   // etape 5c : decision des regles par l'ESP32
    smash_wire::Rules r;if(!smash_wire::unpack(d,len,r))return;
    if(linkStateSeen&&!smash_wire::seqNewer(seq,linkStateSeq))return;
    linkStateSeen=true;linkStateSeq=seq;aiAckSeq=seq;++linkStateCount;
    linkRulesApply(r);return;
  }
  smash_wire::StateRequest q;if(!smash_wire::unpack(d,len,q))return;
  if(linkStateSeen&&!smash_wire::seqNewer(seq,linkStateSeq))return;   // jamais rejouee
  linkStateSeen=true;linkStateSeq=seq;aiAckSeq=seq;++linkStateCount;
  if(q.request==smash_wire::REQ_MENU){
#if defined(SMASH_AI_BENCH)
    return;   // bancs et FILM : pas de menu, la SKR garde le sien
#endif
    if(appMode!=APP_SMASH)return;
    linkMenuMaster=true;
    const makers::Menu oldStage=gameMenu.stage;
    gameMenu.selected=makers::Game(q.selected<makers::GAME_COUNT?q.selected:0);
    gameMenu.active=makers::Game(q.active<makers::GAME_COUNT?q.active:0);
    gameMenu.players=q.players>=1&&q.players<=3?q.players:1;
    gameMenu.level=q.level>=1&&q.level<=3?q.level:AI_LEVEL;
    gameMenu.choosingLevel=(q.flags&smash_wire::MF_CHOOSING_LEVEL)!=0;
    gameMenu.service=(q.flags&smash_wire::MF_SERVICE)!=0;
    if(q.stage<=makers::RESULTS&&q.stage!=oldStage){gameMenu.stage=makers::Menu(q.stage);scoreNeedsUpdate=true;}
    if(q.stage!=oldStage||q.action!=smash_wire::MA_NONE)gameMenu.since=millis();   // garde de 1,5 s du codeur, comme avant
    selectedGameMode=GameMode(gameMenu.players);
    linkMenuWaitSince=0;   // l'ESP32 a repondu
#ifdef DEBUG_UART_LINK
    if(q.stage!=oldStage||q.action!=smash_wire::MA_NONE){
      static const char*const ST[]={"CHOIX_JEU","CHOIX_JOUEURS","INTRO","JEU","RESULTATS"};
      Serial.print(F("MENU> ESP32 : etape="));Serial.print(ST[gameMenu.stage<=4?gameMenu.stage:0]);Serial.print(F(" jeu="));Serial.print(gameMenu.selected);
      Serial.print(F(" joueurs="));Serial.print(gameMenu.players);Serial.print(F(" niveau="));Serial.print(gameMenu.level);
      Serial.print(F(" service="));Serial.print(gameMenu.service);Serial.print(F(" action="));Serial.println(q.action);
    }
#endif
    const makers::Action act=makers::Action(q.action<=smash_wire::MA_ENTER_SERVICE?q.action:0);
    const bool starting=gameMenu.stage==makers::INTRO&&oldStage!=makers::INTRO&&oldStage!=makers::PLAYING;
    if(starting&&act!=makers::START_MATCH){Serial.println(F("MENU> depart de partie sans START_MATCH : depart applique"));menuApplyAction(makers::START_MATCH);}
    else menuApplyAction(act);
    // En intro / en partie, la SKR ne reste jamais en MODE_DEMO : mode de joueurs du menu (solo J1, duel, solo J2),
    // pour que humanControls() (codeurs) et aiControls() (IA) soient debloques.
    if((gameMenu.stage==makers::INTRO||gameMenu.stage==makers::PLAYING)&&currentMode!=selectedGameMode){
      currentMode=selectedGameMode;Serial.print(F("MENU> mode de jeu applique : "));Serial.println(int(currentMode));}
    return;
  }
  if(q.request==smash_wire::REQ_SERVICE){Serial.println(F("ESP32 DEMANDE SERVICE"));menuApplyAction(makers::ENTER_SERVICE);return;}
  static const char*const N[]={"","HOME","ARM","PAUSE","RESUME","STOP"};
  if(q.request>=smash_wire::REQ_HOME&&q.request<=smash_wire::REQ_STOP){
    char line[10];strncpy(line,N[q.request],sizeof(line)-1);line[sizeof(line)-1]=0;
    Serial.print(F("ESP32 DEMANDE "));Serial.println(line);
    executeCommand(line);
  }
}

#include "multi_game_runtime.h"

static void motionSyncPositions();
// Lignes d'arret de la balle (pas 1/16) : Y s'arrete sur la ligne de rebond de chaque raquette, Z rebondit
// entre les deux bords. Avec 5 m/s2 et 50 cm/s, chaque axe commence a freiner 25 mm avant sa ligne.
// Marge de 32 pas (0,4 mm) avec les limites du moteur de pas : l'arret peut deborder de 1 ou 2 pas.
static constexpr int32_t BALL_LINE_MARGIN=32;
static int32_t ballLineY(bool right){
  const int32_t inset=SafePlay::reboundInsetSteps(right?2:1); // J1 cote Y bas, J2 cote Y haut
  if(right){const int32_t line=int32_t(BALL_RANGE_X_STEPS)-inset,limit=stepEngine.upperBound(1)-BALL_LINE_MARGIN;return line<limit?line:limit;}
  const int32_t limit=stepEngine.lowerBound(1)+BALL_LINE_MARGIN;return inset>limit?inset:limit;
}
static int32_t ballWallZ(bool high){return high?stepEngine.upperBound(2)-BALL_LINE_MARGIN:stepEngine.lowerBound(2)+BALL_LINE_MARGIN;}
// Vitesses de croisiere par axe (pas/s) tirees de ballSpeedX/Y, bornees par les reglages du jeu.
static void ballAxisSpeeds(float&vy,float&vz){
  vy=ballSpeedX/.015f/TABLE_WIDTH*BALL_RANGE_X_STEPS;
  vz=ballSpeedY/.015f/TABLE_HEIGHT*BALL_RANGE_Y_STEPS;
  MinimumBallRates::constrainDirection(vy,vz);
  // Garder la prediction de l'IA coherente avec les vitesses reellement envoyees.
  ballSpeedX=vy*.015f*TABLE_WIDTH/BALL_RANGE_X_STEPS;
  ballSpeedY=vz*.015f*TABLE_HEIGHT/BALL_RANGE_Y_STEPS;
}
static void ballMotionFault(const char*reason){
  linkBallEvent(smash_wire::BE_REFUSED,0,currentBallXSteps,currentBallYSteps);
  faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();setFaultText("TRAJET BALLE",9);
  Serial.print("ARRET BALLE : ");Serial.print(reason);Serial.print(" Y=");Serial.print(currentBallXSteps);Serial.print(" Z=");Serial.println(currentBallYSteps);
}
// Lance la balle (service ou reprise apres une attente) depuis sa position actuelle.
static void ballLaunch(){
  float vy,vz;ballAxisSpeeds(vy,vz);
  const bool highZ=vz>0;
  earlyMissChecked=false;
  if(!stepEngine.ballStart(ballLineY(vy>0),fabsf(vy),ballWallZ(highZ),ballWallZ(false),ballWallZ(true),fabsf(vz),float(BALL_ACCEL)))
    ballMotionFault("DEPART REFUSE (ligne hors limites moteur)");
}
// Frappe de raquette (ou poteau au hockey) : Y repart vers l'autre camp, Z prend sa nouvelle vitesse et son
// nouveau sens. Le moteur de pas freine/re-accelere chaque axe : aucun demi-tour instantane.
static void ballRedirect(){
  float vy,vz;ballAxisSpeeds(vy,vz);
  earlyMissChecked=false;
  armValid[ballSpeedX>0?2:1]=false;   // etape 6 : nouvelle approche -> attendre un ARM_IMPACT neuf pour ce cote
  if(!stepEngine.ballRedirect(ballLineY(vy>0),fabsf(vy),ballWallZ(vz>0),fabsf(vz)))ballMotionFault("NOUVELLE TRAJECTOIRE REFUSEE");
}
// Raquette touchee ? impactZ = position Z de la balle quand Y s'est arrete sur la ligne de la raquette.
static bool paddleHit(bool left,int32_t impactZ,float&relative){
  const float impact=float(impactZ)/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;
  const float center=float(paddleToBallZ(left?1:2,left?currentPosJ1:currentPosJ2))/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;
  const float half=SafePlay::paddleMm*.5f/TABLE_HEIGHT_MM*TABLE_HEIGHT,ballHalf=SafePlay::ballMm*.5f/TABLE_HEIGHT_MM*TABLE_HEIGHT;
  relative=(impact-center)/fmaxf(1,half);
  return impact>=center-half-ballHalf&&impact<=center+half+ballHalf;
}

// Securite de la sortie : la balle passe DERRIERE la ligne de frappe, donc a hauteur du corps de la raquette.
// On verifie que la zone balayee par la balle (Z qui freine jusqu'a l'arret) et celle de la raquette (position
// actuelle + deplacement possible avant l'arret net) restent separees d'au moins demi-raquette + demi-balle +
// marge. Sinon pas de sortie : la balle reste sur la ligne (devant la raquette) et le point est donne.
#ifndef RUNOUT_GLIDE_SPEED
#define RUNOUT_GLIDE_SPEED 48000 // sortie apres un arret sur la ligne : vitesse de jeu (plus de ralenti)
#endif
// Marge de securite de la sortie (mm) : 0 = retiree (balle validee a 7,5 m/s2). Le rate anticipe garde
// toujours le test de contact reel (demi-raquette + demi-balle) pour ne jamais traverser une raquette qui peut frapper.
#ifndef RUNOUT_CLEAR_MM
#define RUNOUT_CLEAR_MM 10   // marge bord de balle / bord de raquette a la sortie (Studio) ; toujours verifiee, meme a 0
#endif
static bool runoutClear(bool right,float paddleExtraSweep,float travelTime=0.f,bool zContinues=false){
  const float a=float(BALL_ACCEL),vz=stepEngine.ballAxisSpeed(1),hz=float(stepEngine.ballZHeading());
  const float zNow=float(currentBallYSteps),lo=float(stepEngine.lowerBound(2)),hi=float(stepEngine.upperBound(2));
  // Z freine (sortie avec Z arrete) ou continue sa diagonale pendant travelTime (sortie diagonale) : zone balayee.
  const float run=zContinues?vz*travelTime+vz*vz/(2.f*a):vz*vz/(2.f*a);
  float bLo=zNow,bHi=zNow;const float zFar=zNow+hz*run;
  if(zFar>hi||zFar<lo){bLo=lo;bHi=hi;}   // rebond sur un bord possible pendant le trajet : zone entiere
  else{bLo=fminf(zNow,zFar);bHi=fmaxf(zNow,zFar);}
  const uint8_t player=right?2:1;const unsigned axis=right?3:0;
  const float pos=float(paddleToBallZ(player,right?currentPosJ2:currentPosJ1)),v0=followers[axis].velocity;
  const float glide=v0*fabsf(v0)/(2.f*float(PADDLE_STOP_ACCEL));
  const float pLo=fminf(pos,pos+glide)-paddleExtraSweep,pHi=fmaxf(pos,pos+glide)+paddleExtraSweep;
  const float tol=(SafePlay::paddleMm*.5f+SafePlay::ballMm*.5f+RUNOUT_CLEAR_MM+(zContinues?5.f:0.f))*80.f; // diagonale : 5 mm de marge
  return bLo-pHi>tol||pLo-bHi>tol;
}
// Rate anticipe (effet de point table d'arcade motorisee) : juste avant que la balle commence a freiner sur la ligne de
// frappe, on regarde si la raquette peut encore physiquement l'atteindre (position + vitesse actuelles,
// acceleration maxi des raquettes, marge de securite). Si c'est impossible, la balle ne s'arrete pas sur la
// ligne : elle file directement jusqu'a la butee du fond (le moteur de pas ne freine que ce qu'il faut pour
// s'y arreter). Dans le doute, rien ne change : arret sur la ligne et decision normale frappe / point.
#ifndef EARLY_MISS_MARGIN_MM
#define EARLY_MISS_MARGIN_MM 10
#endif
static bool earlyMissCheck(){
  if(earlyMissChecked||gameMenu.active==makers::HOCKEY||currentMode==MODE_DEMO)return false;
  const bool right=ballSpeedX>0;
  const int32_t line=ballLineY(right);
  if(stepEngine.ballYTarget()!=line)return false;
  const float vy=stepEngine.ballAxisSpeed(0);
  if(vy<2000.f)return false;
  const float d=float(right?line-currentBallXSteps:currentBallXSteps-line);
  if(d<=0)return false;
  const float a=float(BALL_ACCEL),brake=vy*vy/(2.f*a);
  if(d>brake+EARLY_MISS_MARGIN_MM*80.f)return false;          // pas encore au point de freinage
  // Reevalue a chaque tour pendant le freinage : des que le rate devient certain, la balle file sans s arreter.
  const float b=fminf(brake,d),t=(d-b)/vy+2.f*b/vy;              // temps jusqu'a la ligne (freinage compris)
  // Portee de la raquette si on la laissait libre jusqu'a la ligne (asservissement limite a PADDLE_ACCEL,
  // +20 %), vitesse actuelle comprise : la zone doit rester loin de la balle, sinon decision normale.
  const unsigned axis=right?3:0;const float v0=followers[axis].velocity;
  const float sweep=fabsf(v0)*t+.5f*1.2f*float(PADDLE_ACCEL)*t*t;
  const int32_t endY=right?stepEngine.upperBound(1)-BALL_LINE_MARGIN:stepEngine.lowerBound(1)+BALL_LINE_MARGIN;
  // Diagonale gardee seulement si tout le trajet jusqu'au fond (Z qui continue) reste loin de la raquette ;
  // sinon sortie droite (Z freine sur place) si elle est sure ; sinon decision normale sur la ligne.
  const float tEnd=t+fabsf(float(endY-line))/fmaxf(vy,2000.f);
  const bool diag=runoutClear(right,sweep,tEnd,true);
  if(!diag&&!runoutClear(right,sweep,0.f,false))return false;
  float cy,cz;ballAxisSpeeds(cy,cz);
  // Jamais plus vite que la vitesse actuelle : si la balle avait deja commence a freiner, elle ne re-accelere pas.
  if(!stepEngine.ballRunoutY(endY,fminf(fabsf(cy),fmaxf(vy,2000.f)),!diag))return false;
  ballRunout=true;ballRunoutPlayer=uint8_t(right?1:2);ballRunoutSince=millis()|1;scoreNeedsUpdate=true;
  freezePaddles();                                              // raquettes arretees net tout de suite
  return true;
}

void updateBallPhysics() {
  refreshServePlacement();
  static uint16_t wallsSeen=0;static bool ballWasActive=false;
  if(strangeClockHold()||gameMenu.stage!=makers::PLAYING||ballRepositioning||waitingServe||matchOver||pointHoldUntil){
    if(!(ballRepositioning&&waitingServe&&paddleServeAttached))stepEngine.cancelSegment(); // arret doux
    ballRunoutFrozen=false;
    if(ballRunout){ballRunout=false;if(gameMenu.stage==makers::PLAYING&&!matchOver)astraPoint(ballRunoutPlayer);}
    // Balle encore en train de freiner (ou tout juste rendue au suivi) : ballX/ballY suivent la position
    // reelle, sinon le suivi normal la ramenerait vers l'ancienne cible.
    if(!ballRepositioning&&(stepEngine.ballActive()||ballWasActive)){motionSyncPositions();
      ballX=float(currentBallXSteps)/BALL_RANGE_X_STEPS*TABLE_WIDTH;ballY=float(currentBallYSteps)/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;}
    ballWasActive=stepEngine.ballActive();
    ballTimeScale=0;lastBallUpdate=millis();return;
  }
  motionSyncPositions();
  ballX=float(currentBallXSteps)/BALL_RANGE_X_STEPS*TABLE_WIDTH;
  ballY=float(currentBallYSteps)/BALL_RANGE_Y_STEPS*TABLE_HEIGHT;
  ballActualVelocityX=ballActualVelocityY=0;ballLastTurnWaitMs=0;
  // Service, ou reprise apres une attente : la balle part de l'arret.
  if(!stepEngine.ballActive()){ballLaunch();wallsSeen=stepEngine.ballWallBounces();ballWasActive=true;return;}
  ballWasActive=true;
  ballTimeScale=stepEngine.ballSpeed()/SafePlay::trajectoryStepsPerSecond;
  // Rebonds sur les bords : faits par le moteur de pas, ici on suit le sens et on joue le son.
  const uint16_t walls=stepEngine.ballWallBounces();
  if(walls!=wallsSeen){
    wallsSeen=walls;
    const int8_t heading=stepEngine.ballZHeading();
    if(heading)ballSpeedY=heading*fabsf(ballSpeedY);
    {const float fx=ballX/TABLE_WIDTH;   // mur A = cote Y bas, mur B = cote Y haut
     astraEvent((rallyHits&1)?Sfx::WALL_ALT:Sfx::WALL,ballY<TABLE_HEIGHT*.5f?ledAt(1,fx):ledAt(3,1.f-fx));
     linkBallEvent(smash_wire::BE_WALL,ballY<TABLE_HEIGHT*.5f?1:2,currentBallXSteps,currentBallYSteps);}
  }
  // Y arrete sur la ligne d'une raquette : frappe ou point.
  int32_t impactZ;
  // Sortie apres une raquette ratee : point accorde quand la balle est arrivee au fond (ou 800 ms maximum).
  if(ballRunout){
    // Balle passee derriere la ligne de la raquette : les raquettes s'arretent net.
    if(!ballRunoutFrozen){
      const bool leftSide=ballRunoutPlayer==2;const int32_t line=ballLineY(!leftSide);
      if(leftSide?currentBallXSteps<=line:currentBallXSteps>=line)freezePaddles();
    }
    if(stepEngine.ballYArrived(impactZ)||millis()-ballRunoutSince>1000){ballRunout=false;if(!ballRunoutFrozen)freezePaddles();linkBallEvent(smash_wire::BE_RUNOUT_DONE,ballRunoutPlayer,currentBallXSteps,currentBallYSteps);astraPoint(ballRunoutPlayer);}
    return;
  }
  if(earlyMissCheck())return;
  if(!stepEngine.ballYArrived(impactZ))return;
  const bool left=currentBallXSteps<BALL_RANGE_X_STEPS/2;
  linkBallEvent(smash_wire::BE_LINE,left?1:2,currentBallXSteps,impactZ);
  float relative;
  if(paddleHit(left,impactZ,relative)){
    const auto bounce=linkArmRebound(ballSpeedX,ballSpeedY,relative,left,advanceRally());   // etape 6 : loi preparee par l'ESP32
    ballSpeedX=bounce.x;ballSpeedY=bounce.y;
    ballRedirect();
    linkBallEvent(smash_wire::BE_HIT,left?1:2,currentBallXSteps,currentBallYSteps);
    astraEvent(left?(bounce.heavy?Sfx::PADDLE_LEFT_HARD:Sfx::PADDLE_LEFT):(bounce.heavy?Sfx::PADDLE_RIGHT_HARD:Sfx::PADDLE_RIGHT),left?ledAt(0,1.f-ballY/TABLE_HEIGHT):ledAt(2,ballY/TABLE_HEIGHT));
    astraRallyAccent();
    return;
  }
  // Raquette ratee : point (au hockey, hors du but = poteau, la balle repart).
  scoreNeedsUpdate=true;
  if(!gameSession.goal(ballY,TABLE_HEIGHT,TABLE_HEIGHT_MM)){
    ballSpeedX=left?fabsf(ballSpeedX):-fabsf(ballSpeedX);ballRedirect();
    astraEvent(Sfx::WALL,left?ledAt(0,1.f-ballY/TABLE_HEIGHT):ledAt(2,ballY/TABLE_HEIGHT));linkBallEvent(smash_wire::BE_POST,left?1:2,currentBallXSteps,currentBallYSteps);if(gameMenu.active==makers::HOCKEY)hockeyNote(hockey_event::POST);return;
  }
  // La balle continue tout droit jusqu'a la butee du fond (au-dela de la ligne de la raquette), Z continue.
  {
    const int32_t endY=left?stepEngine.lowerBound(1)+BALL_LINE_MARGIN:stepEngine.upperBound(1)-BALL_LINE_MARGIN;
    float vy,vz;ballAxisSpeeds(vy,vz);
    // Balle deja arretee sur la ligne : glissade lente jusqu'au fond (plus d'elan brutal a pleine vitesse).
    const float glide=fminf(fabsf(vy),float(RUNOUT_GLIDE_SPEED));
    const float tGlide=fabsf(float(endY-currentBallXSteps))/fmaxf(glide,2000.f)+glide/float(BALL_ACCEL);
    const bool diag=runoutClear(!left,0.f,tGlide,true);   // diagonale seulement si elle ne croise pas la raquette
    if((diag||runoutClear(!left,0.f))&&stepEngine.ballRunoutY(endY,glide,!diag)){   // sortie seulement si la raquette est a distance
      ballRunout=true;ballRunoutPlayer=uint8_t(left?2:1);ballRunoutSince=millis()|1;freezePaddles();linkBallEvent(smash_wire::BE_RUNOUT_START,left?1:2,currentBallXSteps,currentBallYSteps);return;
    }
  }
  astraPoint(left?2:1);
}

void updateScoreboard() {
  if (currentMode == MODE_DEMO) {
    if (!demoTextShown) {              // lance le texte défilant une seule fois (dispAnimate() le fait avancer)
      dispScroll(DEMO_TEXT);
      demoTextShown = true;
    }
    return;
  }
  if (!scoreNeedsUpdate) return;
  dispScore(scoreJ1, scoreJ2);
  scoreNeedsUpdate = false;
}

// ============================================================================
//  8. SETUP / LOOP
// ============================================================================
#include "motion_runtime.h"
static void invalidateBallReturn() { ballReturn.initialized = false; }

static bool applyGameCurrents(){
 digitalWrite(X_ENABLE_PIN,HIGH);digitalWrite(Y_ENABLE_PIN,HIGH);digitalWrite(Z_ENABLE_PIN,HIGH);digitalWrite(E0_ENABLE_PIN,HIGH);
 driverX.rms_current(GAME_CURRENT_X_MA,1.0f);driverE0.rms_current(GAME_CURRENT_E0_MA,1.0f);
 driverY.rms_current(GAME_CURRENT_Y_MA,1.0f);driverZ.rms_current(GAME_CURRENT_Z_MA,1.0f);
 uint16_t actualX=driverX.rms_current();if(driverX.CRCerror){faultLatched=true;stopAllDrivers();setFaultText("UART",0);Serial.println("ARRET CRC COURANT X");return false;}
 uint16_t actualE0=driverE0.rms_current();if(driverE0.CRCerror){faultLatched=true;stopAllDrivers();setFaultText("UART",3);Serial.println("ARRET CRC COURANT E0");return false;}
 uint16_t actualY=driverY.rms_current();if(driverY.CRCerror){faultLatched=true;stopAllDrivers();setFaultText("UART",1);Serial.println("ARRET CRC COURANT Y");return false;}
 uint16_t actualZ=driverZ.rms_current();if(driverZ.CRCerror){faultLatched=true;stopAllDrivers();setFaultText("UART",2);Serial.println("ARRET CRC COURANT Z");return false;}
 Serial.print("COURANTS JEU X_CIBLE=");Serial.print(GAME_CURRENT_X_MA);Serial.print(" X_QUANTIFIE=");Serial.print(actualX);
 Serial.print(" E0_CIBLE=");Serial.print(GAME_CURRENT_E0_MA);Serial.print(" E0_QUANTIFIE=");Serial.print(actualE0);
 Serial.print(" Y_CIBLE=");Serial.print(GAME_CURRENT_Y_MA);Serial.print(" Y_QUANTIFIE=");Serial.print(actualY);Serial.print(" Z_TOTAL_CIBLE=");Serial.print(GAME_CURRENT_Z_MA);Serial.print(" Z_QUANTIFIE=");Serial.println(actualZ);
 if(!setGameDrivers(true)){faultLatched=true;stopAllDrivers();setFaultText("CONFIG DRIVERS",9);return false;}
 return true;
}
#ifdef SMASH_AI_BENCH
static void aiBenchStart(){
 if(aiBenchStarted||calibrationRunning||faultLatched||!allDriversReadyForMotion()){Serial.println("RUN REFUSE - REDEMARRER APRES CONTROLE");return;}
 aiBenchStarted=true;paused=true;referenceValid=false;settings.speed=22000;settings.acceleration=24000;
 Serial.println("IA VS IA IA22000 UARTFIX SENDDELAY2 Y51755 Y1200 Z2000 TRAJETS DIRECTS SANS RAMPES BALLE : RAQUETTES 60 MM BALLE 20 MM - Y0..646.9375MM Z15..535MM - CONSIGNE BALLE FIXE 22000 PAS/S VECTORIELS");
 #ifdef SMASH_J1_BENCH
 Serial.println("CODEUR J1 VS IA J2 : HOMING COMPLET AVANT PARTIE");
#else
 Serial.println("IA VS IA : HOMING COMPLET AVANT PARTIE");
#endif
 if(!runCalibration(false)||faultLatched){stopAllDrivers();Serial.println("IA VS IA INTERROMPU HOME");return;}
#ifdef SMASH_FILM
 // Film : on attend que l'ESP32 (affichage, son, LED) soit synchronisee avant de lancer la partie.
 {const uint32_t syncStart=millis();
  while(!gamePeerReady()&&millis()-syncStart<90000&&!faultLatched){dispPrint("SYNCHRO");remoteTick();modeButtonTick();delay(1);}
  if(!gamePeerReady()||faultLatched){stopAllDrivers();aiBenchStarted=false;Serial.println("FILM : ESP32 NON SYNCHRONISEE - VERIFIER LE CABLE PUIS APPUYER SUR 1P");return;}
  Serial.println("FILM : ESP32 SYNCHRONISEE");}
#endif

 enableGameDrivers();currentMode=MODE_1PLAYER;selectedGameMode=MODE_1PLAYER;
#ifdef SMASH_FILM
 // Film : jeu choisi dans le Studio (FILM_GAME 0 = Smash Makers, 1 = Smash Hockey, 2 = Strange Makers), avec son intro.
 gameMenu.selected=gameMenu.active=makers::Game(FILM_GAME);gameMenu.stage=makers::INTRO;gameMenu.since=millis();visualPhaseAt=millis();
 match.reset(1);servicePlayer=1;gameSession.begin(makers::Game(FILM_GAME),millis());matchOver=false;pendingWinner=0;astraEvent(Sfx::BOOT);
 linkInputEvent(uint8_t(FILM_GAME),smash_wire::IN_MATCH_START,gameMenu.players,millis());   // etape 5a : ombre des regles
#else
 gameMenu.selected=gameMenu.active=makers::SMASH;gameMenu.stage=makers::PLAYING;gameMenu.since=millis();
 match.reset(1);servicePlayer=1;gameSession.begin(makers::SMASH,millis());matchOver=false;pendingWinner=0;
#endif
 pointHoldUntil=matchAlertAt=0;rallyHits=0;waitingServe=true;awaitingArm=false;paused=false;
 resetBall(gameServer());motionStartFromCurrent();scoreNeedsUpdate=true;
 #ifdef SMASH_J1_BENCH
 Serial.println("CODEUR J1 VS IA J2 ACTIF - TOURNE LE CODEUR J1 - BOUTON 1P = SERVICE - IA J2 AUTOMATIQUE - STOP DISPONIBLE");
#else
 Serial.println("IA VS IA ACTIVE - SERVICE AUTOMATIQUE - STOP DISPONIBLE");
#endif
}
// Optional live logs must never wait for USB buffer space.
static bool iaTryLog(const char* text){
 size_t n=strlen(text);
 if(!Serial.dtr()||Serial.availableForWrite()<int(n))return false;
 return Serial.write((const uint8_t*)text,n)==n;
}
static void aiBenchTick(){
 static uint32_t serveAt=0;static uint16_t old1=65535,old2=65535;
 if(!aiBenchStarted||paused||faultLatched||!referenceValid){serveAt=0;return;}
 if(scoreJ1!=old1||scoreJ2!=old2){char msg[48];snprintf(msg,sizeof(msg),"IA SCORE %u - %u\r\n",unsigned(scoreJ1),unsigned(scoreJ2));if(iaTryLog(msg)){old1=scoreJ1;old2=scoreJ2;}}
 static uint32_t telemetryAt=0;
 if(uint32_t(millis()-telemetryAt)>=1000){telemetryAt=millis();char msg[120];
  int n=snprintf(msg,sizeof(msg),"IA SUIVI J1=%ld J2=%ld Y=%ld Z=%ld REBONDS=%u ECHELLE=%u RB_MS=%lu\r\n",currentPosJ1,currentPosJ2,currentBallXSteps,currentBallYSteps,unsigned(rallyHits),unsigned(ballTimeScale*100),(unsigned long)ballLastTurnWaitMs);
  if(n>0&&n<int(sizeof(msg))&&Serial.dtr()&&Serial.availableForWrite()>=n)Serial.write((const uint8_t*)msg,n);
 }
 if(matchOver){
#ifdef SMASH_FILM
  // Film : nouvelle partie du meme jeu, avec son intro (et un chrono neuf au hockey).
  if(!pointHoldUntil){match.reset(1);servicePlayer=1;matchOver=false;pendingWinner=0;rallyHits=0;waitingServe=true;
   gameSession.begin(gameMenu.active,millis());gameMenu.stage=makers::INTRO;gameMenu.since=millis();visualPhaseAt=millis();
   resetBall(gameServer());scoreNeedsUpdate=true;astraEvent(Sfx::BOOT);iaTryLog("FILM NOUVELLE PARTIE\r\n");}return;
#endif
  if(!pointHoldUntil){match.reset(1);servicePlayer=1;matchOver=false;pendingWinner=0;rallyHits=0;waitingServe=true;gameMenu.stage=makers::PLAYING;resetBall(gameServer());iaTryLog("IA NOUVELLE PARTIE\r\n");}return;
 }
 #ifndef SMASH_J1_BENCH // banc J1 contre IA : service manuel avec le bouton 1P (checkButtons)
 if(waitingServe&&!ballRepositioning&&!pointHoldUntil&&!pointRecentering&&!match.betweenSets&&servePlacementReady()){
  if(!serveAt)serveAt=millis();
  if(uint32_t(millis()-serveAt)>=1000){paddleServeAttached=false;stepEngine.stopServeFollow();waitingServe=false;rallyHits=0;lastBallUpdate=millis();serveAt=0;iaTryLog("IA SERVICE\r\n");}
 }else serveAt=0;
#endif
}
#endif
#include "service_runtime.h"
#ifdef MENU_TEST
// ---------------------------------------------------------------------------
//  TEST MENU PAR ENCODEURS (env skr_menu_test) : aucun moteur, aucun homing.
//  Encodeurs -> choix du jeu / des joueurs, boutons 1P/2P -> validation, l'ESP32 recoit
//  l'etat (jeu, etape, mode) et l'affiche. Moniteur serie 115200 : trace de chaque evenement.
//  Le match est simule : 15 s apres le lancement on passe aux RESULTATS, puis un encodeur
//  ramene au choix du jeu. Serie : R = retour au choix du jeu.
// ---------------------------------------------------------------------------
static const char *menuTestAi(uint8_t players) { return players == 1 ? "IA = J2" : players == 3 ? "IA = J1" : "pas d'IA (2 humains)"; }
static const char *menuTestStage(uint8_t s) {
  static const char *const n[] = {"CHOIX JEU", "CHOIX JOUEURS", "INTRO", "PARTIE (simulee)", "RESULTATS"};
  return s < 5 ? n[s] : "?";
}
static void menuTestRun() {
  appMode = APP_SMASH; paused = false; faultLatched = false;
  stopAllDrivers();
  // Moteurs coupes : on declare l'origine "valide" UNIQUEMENT pour que l'ESP32 affiche le menu (sinon ecran REFERENCE).
  // Aucun mouvement n'est possible en banc de test : motionControlTick n'est jamais appele.
  referenceValid = true; remoteMessage("");
  gameMenu = makers::Selector();
  currentMode = MODE_DEMO; selectedGameMode = MODE_1PLAYER;
  Serial.println(F("=== TEST MENU ENCODEURS (moteurs coupes) ==="));
  Serial.print(F("Seuil : ")); Serial.print(MENU_ENC_STEPS); Serial.println(F(" crans par changement. J1/J2 : valider. R : retour au choix du jeu."));
  uint32_t lastStatus = 0, lastTurn = 0, playStart = 0;
  uint32_t lastCnt[2] = {encoderCount[0], encoderCount[1]};
  uint8_t lastStage = 255; uint8_t lastGame = 255; uint8_t lastPlayers = 255;
  for (;;) {
    remoteTick(); controlsTick();
    const uint32_t now = millis();
    while (Serial.available()) { int c = Serial.read(); if (c == 'R' || c == 'r') { gameMenu.stage = makers::CHOOSE_GAME; gameMenu.since = now; Serial.println(F("RESET -> CHOIX JEU")); } }
    bool menuEdge = selectModeEdge; int8_t dir = 1;
    if (!encoderMenuActive() || uint32_t(now - gameMenu.since) < 1500) { menuTurn = 0; }
    else {
      noInterrupts(); int16_t t = menuTurn; interrupts();
      if (t >= MENU_ENC_STEPS || t <= -MENU_ENC_STEPS) {
        noInterrupts(); menuTurn = 0; interrupts();
        if (uint32_t(now - lastTurn) >= 250) { menuEdge = true; dir = t > 0 ? 1 : -1; lastTurn = now; }
      }
    }
    const auto action = gameMenu.input(menuEdge, button1Edge, button2Edge, now, dir);
    selectedGameMode = GameMode(gameMenu.players);
    if (action == makers::START_MATCH) { currentMode = selectedGameMode; gameSession.begin(gameMenu.active, now); visualPhaseAt = now; astraEvent(Sfx::BOOT); }
    if (action == makers::SHOW_MENU || action == makers::SHOW_PLAYERS) currentMode = MODE_DEMO;
    if (gameMenu.tick(now)) playStart = now;
    if (gameMenu.stage == makers::PLAYING && playStart && uint32_t(now - playStart) > 15000) { gameMenu.result(now); playStart = 0; }
    if (gameMenu.stage != lastStage || gameMenu.selected != lastGame || gameMenu.players != lastPlayers) {
      lastStage = gameMenu.stage; lastGame = gameMenu.selected; lastPlayers = gameMenu.players;
      Serial.print(F("[")); Serial.print(now); Serial.print(F(" ms] ETAPE=")); Serial.print(menuTestStage(gameMenu.stage));
      Serial.print(F(" | JEU=")); Serial.print(makers::profile(gameMenu.selected).name);
      Serial.print(F(" | JOUEURS=")); Serial.print(gameMenu.players == 1 ? F("SOLO J1") : gameMenu.players == 3 ? F("SOLO J2") : F("DUEL"));
      Serial.print(F(" | ")); Serial.println(menuTestAi(gameMenu.players));
    }
    if (now - lastStatus > 1000) {
      lastStatus = now;
      noInterrupts(); uint32_t c0 = encoderCount[0], c1 = encoderCount[1]; interrupts();
      if (c0 != lastCnt[0] || c1 != lastCnt[1]) {
        Serial.print(F("ENC J1=")); Serial.print((int32_t)c0); Serial.print(F(" J2=")); Serial.print((int32_t)c1);
        Serial.print(F(" | ESP32 ")); Serial.println(remotePeerReady() ? F("synchro OK") : F("NON synchronise"));
        lastCnt[0] = c0; lastCnt[1] = c1;
      }
    }
    scoreNeedsUpdate = true;
  }
}
#endif

void setup() {
  // 0) Mode choisi AVANT toute configuration des drivers (StealthChop / StallGuard en dépendent).
  //    Bouton, buzzer, afficheur et LEDs sont les seuls éléments utilisés par le menu service.
  settings.sensitivity[0] = ENCODER_SENSITIVITY_J1; settings.sensitivity[1] = ENCODER_SENSITIVITY_J2;
  settings.matrixBrightness = MATRIX_BRIGHTNESS;
  for (uint8_t g = 0; g < service_store::GAMES; ++g) settings.volume[g] = service_store::DEFAULTS[g];
  service_store::load(settings.volume);       // volumes sauvegardes au menu service (sinon defauts du Studio)
  service_store::loadError(lastErrorText);    // derniere erreur (ligne DERN ERREUR du menu CFG)
  loadCalibration();
  pinMode(MODE_BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(MODE_BTN_PIN),aiStopISR,FALLING);
  pinMode(SELECT_MODE_PIN, INPUT_PULLUP);
  digitalWrite(X_ENABLE_PIN, HIGH); pinMode(X_ENABLE_PIN, OUTPUT);
  digitalWrite(Y_ENABLE_PIN, HIGH); pinMode(Y_ENABLE_PIN, OUTPUT);
  digitalWrite(Z_ENABLE_PIN, HIGH); pinMode(Z_ENABLE_PIN, OUTPUT);
  digitalWrite(E0_ENABLE_PIN, HIGH); pinMode(E0_ENABLE_PIN, OUTPUT);
  remoteBegin();
  thermalBegin();
  buzzerBegin();
  dispBegin();
  ledsBegin();
  delay(30);                                   // laisse le tirage haut se stabiliser
#ifdef FORCE_APP
  appMode = (AppMode)FORCE_APP;                // mode imposé à la compilation : pas de menu
#else
  if (serviceBootRequested() || modeBtn()) appMode = serviceMenu();   // entree SERVICE du menu, ou bouton maintenu au démarrage
#endif
  ledsOff();                                   // la suite (jeu) repeint le bandeau à sa façon
  dispSetColor(255, 255, 255);                 // texte blanc par défaut (le menu l'avait peut-être coloré)

  Serial.begin(115200);
  serialReady = true;
  { uint32_t w = (appMode == APP_SMASH) ? SERIAL_WAIT_MS : 3000;   // test / homing : laisse le temps d'ouvrir le moniteur
    uint32_t t0 = millis(); while (!Serial.dtr() && (millis() - t0) < w) { remoteTick(); delay(1); } }
  if (appMode >= APP_COUNT) { faultLatched = true; setFaultText("MODE INVALIDE", 9); if (serialReady) Serial.println(F("ARRET: MODE INVALIDE (configuration incorrecte).")); return; }
  if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)) Serial.println(F("REDEMARRAGE APRES BLOCAGE LOGICIEL (chien de garde) - controler mecanique avant de rejouer."));
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST)) Serial.println(F("REDEMARRAGE APRES BLOCAGE LOGICIEL (chien de garde fenetre) - controler mecanique avant de rejouer."));
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST)) Serial.println(F("REDEMARRAGE LOGICIEL (reset demande par le programme)."));
  __HAL_RCC_CLEAR_RESET_FLAGS();
  Serial.println(F("SMASH MAKERS FIN DEV - Y53099 ZMIN13000 ZMAX14000 - SERVICE VALIDE - PROTOCOLE 9"));
  Serial.println(F("TMC UART PRIORITE=0 ; TIMER STEP PRIORITE=1 ; CRC NON IGNORE"));
  Serial.print(F("SMASH MAKERS - mode : ")); Serial.println(APP_NAMES[appMode]);
  pinMode(BTN_1P_PIN, INPUT_PULLUP); pinMode(BTN_2P_PIN, INPUT_PULLUP);
  while (appMode == APP_SETTINGS) { if (settingsMenu()) { remoteMenu = false; appMode = APP_SMASH; } else appMode = serviceMenu(); }
  if (appMode == APP_ZERO) {
    dispPrint("ZERO?");
    Serial.println(F("ZERO manuel : placer TOUS les axes a leur origine physique. Appui long pour confirmer."));
    svcInputBegin();
    Press p;
    do p = readPress(APP_ZERO, 0); while (p == PRESS_NEXT || p == PRESS_PREV);
    referenceValid = p == PRESS_LONG || p == PRESS_OK;
    appMode = APP_SMASH;
  }
  if (appMode == APP_DISPLAY || appMode == APP_LIGHTS) return; // moteurs toujours désactivés

  // 1) Broches moteurs ; ENABLE actif à l'état BAS, mis AVANT la config des drivers
  pinMode(X_STEP_PIN, OUTPUT);  pinMode(X_DIR_PIN, OUTPUT);  pinMode(X_ENABLE_PIN, OUTPUT);
  pinMode(Y_STEP_PIN, OUTPUT);  pinMode(Y_DIR_PIN, OUTPUT);  pinMode(Y_ENABLE_PIN, OUTPUT);
  pinMode(Z_STEP_PIN, OUTPUT);  pinMode(Z_DIR_PIN, OUTPUT);  pinMode(Z_ENABLE_PIN, OUTPUT);
  pinMode(E0_STEP_PIN, OUTPUT); pinMode(E0_DIR_PIN, OUTPUT); pinMode(E0_ENABLE_PIN, OUTPUT);
  digitalWrite(X_ENABLE_PIN, HIGH);
  digitalWrite(Y_ENABLE_PIN, HIGH);
  digitalWrite(Z_ENABLE_PIN, HIGH);
  digitalWrite(E0_ENABLE_PIN, HIGH);

  // 2) Drivers TMC2209 (résultat du test affiché sur l'afficheur)
  dispPrint("TMC?");
  setupTMC2209();
  thermalUartReady=true;
  if (driverOK[0] && driverOK[1] && driverOK[2] && driverOK[3]) beep(1500, 100);  // bip aigu : tout répond
  else beep(300, 600);                                                              // bip grave : un driver muet
  idleMs(2500);                      // laisse lire les 4 chiffres (X Y Z E0)

  // 3) Entrées et interruptions des encodeurs
  pinMode(BTN_1P_PIN, INPUT_PULLUP);
  pinMode(BTN_2P_PIN, INPUT_PULLUP);
  pinMode(J1_ENC_A, INPUT_PULLUP); pinMode(J1_ENC_B, INPUT_PULLUP);
  pinMode(J2_ENC_A, INPUT_PULLUP); pinMode(J2_ENC_B, INPUT_PULLUP);
  svcInputEnd();                               // retire les interruptions du menu service avant celles du jeu
  quadDecoder[0].reset(digitalRead(J1_ENC_A) == HIGH, digitalRead(J1_ENC_B) == HIGH);
  quadDecoder[1].reset(digitalRead(J2_ENC_A) == HIGH, digitalRead(J2_ENC_B) == HIGH);
  // Codeurs : ENCODER_EDGES=2 -> interruptions sur A seulement (2 fois moins), =4 -> A et B (ancien comportement).
  attachInterrupt(digitalPinToInterrupt(J1_ENC_A), handleEncoderJ1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(J2_ENC_A), handleEncoderJ2, CHANGE);
#if ENCODER_EDGES != 2
  attachInterrupt(digitalPinToInterrupt(J1_ENC_B), handleEncoderJ1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(J2_ENC_B), handleEncoderJ2, CHANGE);
#endif
  // Les codeurs (EXTI 4..15 : PB5, PA15, PB9, PD6) passent apres l'interruption des moteurs (TIM2, priorite 1) :
  // une rafale de crans ne retarde plus jamais un pas moteur.
  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 3, 0);
#ifdef MENU_TEST
  menuTestRun();   // ne revient jamais : banc de test du menu, sans moteur
#endif

  if (faultLatched) { stopAllDrivers(); dispPrint(faultOr("ERR")); return; }

  if (appMode == APP_ENCODER) {
    astraAudio.stop();
    // Seuls les deux moteurs de raquette sont activés si leur driver répond.
    digitalWrite(X_ENABLE_PIN, driverOK[0] ? LOW : HIGH);
    digitalWrite(E0_ENABLE_PIN, driverOK[3] ? LOW : HIGH);
    dispPrint(driverOK[0] && driverOK[3] ? "ENC" : "ERR");
    Serial.println(F("ENC : J1 -> X, J2 -> E0 ; pas de homing, excursion +/-32000 micro-pas, gain 16. Moteurs libres uniquement."));
    Serial.println(F("Test a vide hors structure uniquement. Appui long : redemarrage."));
    stopIsArmed=true;motionStartFromCurrent();
    return; // aucun homing, resetBall ou mouvement automatique
  }


#ifdef SMASH_AI_BENCH
  paused=true;referenceValid=false;stopAllDrivers();
#ifdef SMASH_J1_BENCH
  Serial.println("SMASH MAKERS TEST CODEUR J1 VS IA J2 - SKR SEULE - BOUTON 1P SERVICE - RUN USB POUR HOME - AUCUN MOUVEMENT AU DEMARRAGE");return;
#else
  Serial.println("SMASH MAKERS R4 SANS TIMEOUT IA22000 UARTFIX SENDDELAY2 Y51755 - RUN USB - AUCUN MOUVEMENT AU DEMARRAGE");return;
#endif
#endif
#ifdef HOMING_SEQUENCE_BENCH
  paused=true;referenceValid=false;stopAllDrivers();
  Serial.println(F("TEST HOMING PAR PAIRES : ATTENTE RUN USB. AUCUN MOUVEMENT AU DEMARRAGE."));
  Serial.println(F("X/E0 MIN ENSEMBLE -> MAX ; Y/Z MIN ENSEMBLE -> CENTRE ; X/E0 CENTRE."));
  dispPrint("RUN USB");return;
#endif
  if (appMode == APP_DIAG || appMode == APP_TEST) { dispPrint(appMode == APP_DIAG ? "DIAG" : "ARM?"); return; }
  if (appMode == APP_SMASH && !calibrationLoaded) {
    stopAllDrivers();
    dispPrint("CALIBRER HOME");
    Serial.println(F("Calibration absente : service HOME ou commande CALIBRATE avant le jeu."));
    return;
  }
  if (homingEnabled()) {
#ifdef HOME_WITHOUT_SYNC
    // Homing des la mise sous tension, sans attendre l'ESP32 (la synchronisation est attendue APRES le homing).
    if (faultLatched) { stopAllDrivers();dispPrint(faultOr("ERR"));return; }
    dispPrint("HOME");
#else
    const uint32_t syncStart = millis();
    while (!gamePeerReady() && millis() - syncStart < 90000 && !faultLatched) {
      dispPrint("SYNCHRO");modeButtonTick();delay(1);
    }
    if (!gamePeerReady() || faultLatched) { stopAllDrivers();if(!faultLatched)setFaultText("LIEN ESP32",9);dispPrint(faultOr("SYNC / HOME"));return; }
#endif
    if (!(driverOK[0] && driverOK[1] && driverOK[2] && driverOK[3])) {
      faultLatched = true; for (unsigned i = 0; i < 4; ++i) if (!driverOK[i]) { setFaultText("DRIVER", i); break; } dispPrint(faultOr("ERR")); stopAllDrivers();
      if (serialReady) Serial.println(F("ARRET: DRIVER(S) NON PRETS AVANT HOME - controler cablage/alimentation."));
      return;
    }
    digitalWrite(X_ENABLE_PIN, LOW); digitalWrite(Y_ENABLE_PIN, LOW);
    digitalWrite(Z_ENABLE_PIN, LOW); digitalWrite(E0_ENABLE_PIN, LOW);
  }
  const bool manuallyReferenced = referenceValid;
  thermalExclusive=true;fanWrite(100);
  performHoming();
  thermalExclusive=false;
  referenceValid = homingEnabled() ? homingSucceeded : manuallyReferenced;
  if (homingEnabled() && !referenceValid) { faultLatched = true; stopAllDrivers(); setFaultText("HOME ECHEC", 9); dispPrint(faultOr("HOME ECHEC")); if (serialReady) Serial.println(F("ARRET: HOME ECHOUE - voir message ci-dessus, redemarrer apres controle.")); return; }
  if (appMode == APP_HOMING) { stopAllDrivers(); dispPrint("DONE"); return; }
  if (!referenceValid) { stopAllDrivers(); dispPrint("REF?"); return; }
  if (!(driverOK[0] && driverOK[1] && driverOK[2] && driverOK[3])) {
    faultLatched = true; stopAllDrivers(); for (unsigned i = 0; i < 4; ++i) if (!driverOK[i]) { setFaultText("DRIVER", i); break; } dispPrint(faultOr("ERR"));
    if (serialReady) Serial.println(F("ARRET: DRIVER(S) NON PRETS APRES HOME."));
    return;
  }
#ifdef HOME_WITHOUT_SYNC
  if (appMode == APP_SMASH && !gamePeerReady()) {   // homing fait : on laisse le temps a l'ESP32 de se synchroniser
    const bool wasPaused = paused;
    paused = true;                                  // aucun mouvement pendant l'attente (modeButtonTick ne doit pas piloter les axes)
    const uint32_t syncStart = millis();
    while (!gamePeerReady() && millis() - syncStart < 90000 && !faultLatched) {
      dispPrint("SYNCHRO");modeButtonTick();delay(1);
    }
    paused = wasPaused;
  }
#endif
  if(appMode==APP_SMASH&&!gamePeerReady()){paused=true;awaitingArm=true;stopAllDrivers();dispPrint("SYNC / ARM");return;}
  digitalWrite(X_ENABLE_PIN, LOW); digitalWrite(Y_ENABLE_PIN, LOW);
  digitalWrite(Z_ENABLE_PIN, LOW); digitalWrite(E0_ENABLE_PIN, LOW);
  resetBall(gameServer());
  if (appMode == APP_SMASH) { motionStartFromCurrent(); updateScoreboard(); }
}

// (loopMaxGapUs est declare en haut du fichier : la telemetrie ESP32 le lit aussi)
// Mesure de la duree de chaque tache de la boucle (max sur 2 s), affichee dans VIVANT : sert a trouver
// quelle tache bloque la boucle (jusqu'a 300 ms observes pendant le jeu).
static const char* const profNames[14]={"mouvement","bouton","codeurs","usb","multijeu","regles","service","ia","balle","moteurs","stallguard","leds","afficheur","score"};
static uint32_t profMaxUs[14]={};
#define PROF(i,call) do{const uint32_t _t=micros();call;const uint32_t _d=micros()-_t;if(_d>profMaxUs[i])profMaxUs[i]=_d;}while(0)
void loop() {
  ++loopCount;
  { static uint32_t prevUs = 0; const uint32_t nowUs = micros(); if (prevUs && nowUs - prevUs > loopMaxGapUs) loopMaxGapUs = nowUs - prevUs; prevUs = nowUs; }
  // Service motion before preparing a DMA frame or handling the UI.
  if (stepEngine.begun && !paused && !faultLatched) {
    if (appMode == APP_ENCODER) PROF(0,motionControlTick(true));
    else if (appMode == APP_SMASH && referenceValid) PROF(0,motionControlTick(false));
  }
  motorsSleepTick();   // mode Studio : moteurs coupes quand le Studio est branche (service_runtime.h)
  stepEngine.context=1;PROF(1,modeButtonTick());
  stepEngine.context=2;PROF(2,controlsTick());
  stepEngine.context=3;PROF(3,serialTick());
  if (faultLatched) { stopAllDrivers(); return; }
  if(appMode==APP_SMASH){PROF(4,multiGameTick());if(!paused)PROF(5,astraTick());}
  switch (appMode) {
    case APP_SMASH:
      PROF(6,checkButtons());
      // Battement de coeur toutes les 2 s, AUSSI en pause : un silence dans le journal ne doit plus
      // laisser deviner si la carte est figee ou simplement en pause (le message PAUSE peut etre
      // perdu quand TRACE remplit le port USB).
      { static uint32_t lastHeartbeat=0; const uint32_t nowHb=millis();
        if(nowHb-lastHeartbeat>=2000){lastHeartbeat=nowHb;
          Serial.print(F("VIVANT t="));Serial.print(nowHb);Serial.print(F(" CTX="));Serial.print(stepEngine.context);
          Serial.print(F(" SCORE="));Serial.print(scoreJ1);Serial.print(F("-"));Serial.print(scoreJ2);
          Serial.print(F(" PAUSE="));Serial.print(paused);Serial.print(F(" REF="));Serial.print(referenceValid);
          Serial.print(F(" SERVICE="));Serial.print(waitingServe);Serial.print(F(" RECENTRAGE="));Serial.print(pointRecentering);
          Serial.print(F(" BOUCLE_MAX_MS="));Serial.print(loopMaxGapUs/1000);loopMaxGapUs=0;
          Serial.print(F(" LENT:"));bool any=false;
          for(unsigned i=0;i<14;++i){if(profMaxUs[i]>=5000){Serial.print(' ');Serial.print(profNames[i]);Serial.print('=');Serial.print(profMaxUs[i]/1000);any=true;}profMaxUs[i]=0;}
          if(!any)Serial.print(F(" aucune"));
          // Diagnostic des blocages : interruptions codeurs, duree max de l'interruption moteurs, tours de boucle.
          noInterrupts();const uint32_t i1=encoderIrq[0],i2=encoderIrq[1];encoderIrq[0]=encoderIrq[1]=0;interrupts();
          Serial.print(F(" IRQ_CODEURS="));Serial.print(i1);Serial.print('/');Serial.print(i2);
          {noInterrupts();const uint32_t r1=encoderRejected[0],r2=encoderRejected[1];encoderRejected[0]=encoderRejected[1]=0;interrupts();
           Serial.print(F(" CODEURS_REJETS="));Serial.print(r1);Serial.print('/');Serial.print(r2);}
          Serial.print(F(" ISR_MOTEURS_MAX_US="));Serial.print(StepEngine::takeIsrMaxUs());
          Serial.print(F(" ISR_CPU%="));Serial.print(StepEngine::takeIsrLoadPct());
          Serial.print(F(" TOURS="));Serial.print(loopCount);loopCount=0;
          // Liaison ESP32 (921 600 bauds, DMA) : trames valides recues, CRC faux, erreurs de ligne, remplissage max du tampon.
          Serial.print(F(" LIEN_TRAMES="));Serial.print(linkParser.stats.frames);
          Serial.print(F(" LIEN_CRC="));Serial.print(linkParser.stats.crcErrors);
          Serial.print(F(" LIEN_ERR_UART="));Serial.print(link_uart::counters.frameErr+link_uart::counters.noiseErr+link_uart::counters.overrunErr);
          Serial.print(F(" LIEN_RXMAX="));Serial.print(link_uart::counters.rxMax);
          Serial.print(F(" LIEN_TELEM="));Serial.print(linkTelSent);Serial.print(F(" LIEN_EVT="));Serial.print(linkEvtSent);
          Serial.print(F(" LIEN_TX_PLEIN="));Serial.print(link_uart::counters.txBusy);
          Serial.print(F(" LIEN_SILENCE_MAX_MS="));Serial.print(linkSilenceMaxMs);linkSilenceMaxMs=0;
          Serial.print(F(" MODE="));Serial.print(int(currentMode));Serial.print(F(" ETAPE="));Serial.print(int(gameMenu.stage));Serial.print(F(" JEU="));Serial.print(int(gameMenu.active));
          Serial.print(F(" ARM_RECUS="));Serial.print(armReceived);Serial.print(F(" ARM_UTILISES="));Serial.print(armUsed);Serial.print(F(" ARM_MANQUANTS="));Serial.print(armMissing);armReceived=armUsed=armMissing=0;
          Serial.print(F(" REGLES_ESP32="));Serial.print(linkRulesMaster);
          Serial.print(F(" ESP_DEMANDES="));Serial.print(linkStateCount);linkStateCount=0;Serial.print(F(" MENU_ESP32="));Serial.print(linkMenuMaster);
          Serial.print(F(" IA_CONSIGNES="));Serial.print(aiCmdCount);Serial.print(F(" IA_SANS_CONSIGNE="));Serial.print(aiCmdStale);aiCmdCount=aiCmdStale=0;
          // Mesures de l'ESP32 (trame ESP_DIAG) : charge des 2 coeurs, telemetrie recue, erreurs
          if(espDiagAt&&millis()-espDiagAt<5000){Serial.print(F(" ESP_C0%="));Serial.print(espDiag.loadC0);Serial.print(F(" ESP_C1%="));Serial.print(espDiag.loadC1);
            Serial.print(F(" ESP_TELEM_HZ="));Serial.print(espDiag.telemHz);Serial.print(F(" ESP_BOUCLE_MAX_MS="));Serial.print(espDiag.loopMaxMs);
            Serial.print(F(" ESP_TACHE_MAX_US="));Serial.print(espDiag.linkTaskMaxUs);Serial.print(F(" ESP_CRC="));Serial.print(espDiag.crcErrors);Serial.print(F(" ESP_PERDUES="));Serial.print(espDiag.dropped);}
          else Serial.print(F(" ESP_DIAG=absent"));linkTelSent=linkEvtSent=0;link_uart::counters.txBusy=0;
          linkParser.stats=smash_wire::Stats();link_uart::counters.frameErr=link_uart::counters.noiseErr=link_uart::counters.overrunErr=0;link_uart::counters.rxMax=0;
          Serial.print(F(" ISR_KHZ="));Serial.print(StepEngine::frequency/1000);Serial.print(F(" OPTI="));Serial.print(SMASH_FAST);
#ifdef __OPTIMIZE_SIZE__
          Serial.print(F(" COMPIL=Os"));
#else
          Serial.print(F(" COMPIL=O2"));
#endif
          Serial.println();
        }
      }
      if (!referenceValid || paused) { astraAudio.stop(); break; }
#ifdef SMASH_AI_BENCH
      stepEngine.context=5;aiBenchTick();
#endif
      stepEngine.context=6;PROF(7,updateAI());
      stepEngine.context=7;PROF(8,updateBallPhysics());
      stepEngine.context=8;PROF(9,updateMotors());
      stepEngine.context=9;PROF(10,stallGuardTick());
      PROF(11,updateLeds());
      PROF(12,dispAnimate());
      PROF(13,updateScoreboard());
      break;

    case APP_ENCODER:
      encoderTestTick();
      break;

    case APP_DIAG:
      diagnosticsTick();
      break;
    case APP_LIGHTS:
      lightsTestTick();
      break;
    case APP_HOMING:
      idleMs(1000);   // mode calibration du homing : tout se passe dans setup()
      break;

    case APP_DISPLAY:
      astraDisplayDemo();
      break;

    case APP_TEST:
    default:
      // Un appui 2P lance un seul cycle ; chaque axe est testé séparément.
      if (button2Edge) {
        Serial.println(F("TEST : raquettes et balle doivent etre au milieu, excursion relative 200 micro-pas."));
        dispPrint("TEST"); thermalExclusive=true;fanWrite(100); motorTest(); thermalExclusive=false;stopAllDrivers();dispPrint("ARM?");
      }
      break;
    case APP_SETTINGS:
    case APP_ZERO:
      stopAllDrivers();
      break;
  }
}


