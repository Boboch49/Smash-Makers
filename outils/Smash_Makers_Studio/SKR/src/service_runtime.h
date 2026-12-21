#pragma once

// Essai des bandeaux LED (Studio) : variables declarees ici car utilisees par executeCommand plus bas.
static uint32_t ledTestColor = 0xFFFFFF;   // ledTestSection est declare dans main.cpp
static uint8_t ledTestLevel = 0;   // intensite d'essai en % (0 = luminosite du jeu, reglage SB)
static uint8_t ledTestBrightness() { return ledTestLevel ? uint8_t(uint16_t(ledTestLevel) * 255 / 100) : settings.stripBrightness; }
static int8_t ledGameScene = -1; static uint8_t ledGameGame = 0; static uint32_t ledGameStart = 0, ledGameTrig = 0;
static void ledTestPaint();
static void ledGamePaint();
// Essai autorise dans le menu service LED, ou en jeu en PAUSE (moteurs arretes).
static bool ledTestAllowed() { return appMode == APP_LIGHTS || (appMode == APP_SMASH && (paused || !referenceValid)); }

// Calibration codeurs (commande ENC 1/0, voir executeCommand).
static bool encStream = false;
static uint32_t encStreamLastMs = 0, encStreamKeepMs = 0;

// Small notices during active motion must never wait for the USB host.
static void motionUsbNotice(const char *message) {
  const size_t length = strlen(message);
  if (Serial.dtr() && Serial.availableForWrite() >= (int)length)
    Serial.write((const uint8_t *)message, length);
}


static void controlsTick() {
  static DebouncedButton one, two, selector;
  static bool released = false;
  const uint32_t now = millis();
  const bool p1 = digitalRead(BTN_1P_PIN) == LOW;
  const bool p2 = digitalRead(BTN_2P_PIN) == LOW;
  const bool mode = digitalRead(SELECT_MODE_PIN) == LOW;
  if (!p1 && !p2 && !mode) released = true;
  button1Edge = one.update(p1, now) && released;
  button2Edge = two.update(p2, now) && released;
  selectModeEdge = selector.update(mode, now) && released;
}

static bool allDriversReady() { return driverOK[0] && driverOK[1] && driverOK[2] && driverOK[3]; }
static void enableGameDrivers() {
  digitalWrite(X_ENABLE_PIN, LOW); digitalWrite(Y_ENABLE_PIN, LOW);
  digitalWrite(Z_ENABLE_PIN, LOW); digitalWrite(E0_ENABLE_PIN, LOW);
}
static void togglePause() {
  if (faultLatched || (appMode != APP_SMASH && appMode != APP_ENCODER)) return;
  if (appMode == APP_SMASH && !referenceValid) return;
  if(paused&&!gamePeerReady()){motionUsbNotice("SYNC afficheur requise avant reprise.\r\n");return;}
  if (awaitingArm) { Serial.println(F("ARM requis apres ZERO.")); return; }
  paused = !paused;
  if (paused) motionStopAndSync();
  noInterrupts();
  targetPosJ1 = currentPosJ1; targetPosJ2 = currentPosJ2;
  encTestTarget[0] = encTestPosition[0]; encTestTarget[1] = encTestPosition[1];
  interrupts();
  for (auto &r : ramps) r.reset();
  if (paused) {
    melody = nullptr; astraAudio.stop();
    dispPrint("PAUS");
  } else {
    lastBallUpdate = millis();
    motionStartFromCurrent();
    if (appMode == APP_ENCODER) dispPrint("ENC");
    else { demoTextShown = false; scoreNeedsUpdate = true; updateScoreboard(); }
  }
  motionUsbNotice(paused ? "PAUSE\r\n" : "REPRISE\r\n");
}

static void printStatus() {
  Serial.print(F("FIXED_PROFILE=")); Serial.print(calibrationLoaded);
  Serial.print(F(" TRAVEL_X/Y/Z/E0=")); Serial.print(paddleTravel[0]); Serial.print('/');
  Serial.print(BALL_RANGE_X_STEPS); Serial.print('/'); Serial.print(BALL_RANGE_Y_STEPS); Serial.print('/'); Serial.println(paddleTravel[1]);
  Serial.print(F("SG_X/Y/Z/E0="));
  for (unsigned i=0;i<4;++i) { if(i)Serial.print('/');Serial.print(sgThresholds[i]); }Serial.println();
  Serial.print(F("HOME_FAULT_AXIS="));Serial.print(calibrationFaultAxis);Serial.print(F(" DRV_STATUS=0x"));Serial.println(calibrationFaultStatus,HEX);
  Serial.print(F("RUN_FAULT_AXIS="));Serial.print(thermal.faultAxis);Serial.print(F(" DRV_STATUS=0x"));Serial.println(thermal.faultStatus,HEX);
  Serial.print(F("FAN2_PERCENT="));Serial.print(fanPercent);
  Serial.print(F(" OTPW_MASK="));Serial.print(thermal.warm);
  Serial.print(F(" OT_MASK="));Serial.print(thermal.hot);
  Serial.print(F(" UART_MISSING_MASK="));Serial.print(thermal.unavailable);
  Serial.print(F(" THERMAL_STOP="));Serial.println(thermal.critical || thermal.communicationFault);
  Serial.print(F("DISPLAY_SYNC="));Serial.print(remotePeerReady());Serial.print(F(" PHASE="));Serial.print(displayPeer.phase);Serial.print(F(" SAMPLES="));Serial.print(displayPeer.samples);Serial.print(F(" RTT_MS="));Serial.println(displayPeer.bestRtt);
  Serial.print(F("RULES="));Serial.print(MATCH_TARGET);Serial.print(F(" TWO_CLEAR SETS_TO_WIN="));Serial.println(MATCH_SETS_TO_WIN);
  Serial.print(F("POINTS="));Serial.print(scoreJ1);Serial.print(':');Serial.print(scoreJ2);
  Serial.print(F(" SETS="));Serial.print(match.sets[0]);Serial.print(':');Serial.print(match.sets[1]);
  Serial.print(F(" SET="));Serial.print(match.setIndex);Serial.print(F(" SERVER="));Serial.print(gameServer());
  Serial.print(F(" BETWEEN_SETS="));Serial.print(match.betweenSets);Serial.print(F(" MATCH_OVER="));Serial.println(matchOver);
  Serial.print(F("SETS_HISTORY="));
  for(int i=0;i<3;++i){if(i)Serial.print(';');Serial.print(match.history[i][0]);Serial.print(':');Serial.print(match.history[i][1]);}
  Serial.println();
  Serial.print(F("GAME="));Serial.print(makers::profile(gameMenu.active).name);
  Serial.print(F(" SELECTED_GAME="));Serial.print(makers::profile(gameMenu.selected).name);
  Serial.print(F(" MENU="));Serial.print(gameMenu.stage);Serial.print(F(" HOCKEY_SECONDS="));Serial.println(gameSession.secondsLeft());
  Serial.print(F("GAME_MODE=")); Serial.print(uint8_t(currentMode));
  Serial.print(F(" SELECTED_MODE=")); Serial.println(uint8_t(selectedGameMode));
  Serial.print(F("MODE=")); Serial.print(APP_NAMES[appMode]);
  Serial.print(F(" REF=")); Serial.print(referenceValid);
  Serial.print(F(" PAUSE=")); Serial.print(paused);
  Serial.print(F(" FAULT=")); Serial.print(faultLatched);
  Serial.print(F(" DRIVERS X/Y/Z/E0="));
  for (int i = 0; i < 4; ++i) Serial.print(driverOK[i] ? '1' : '0');
  Serial.print(F(" ENC1=")); Serial.print((int32_t)encoderCount[0]);
  Serial.print(F(" ENC2=")); Serial.print((int32_t)encoderCount[1]);
  Serial.print(F(" DIR1=")); Serial.print(encoderDirection[0]);
  Serial.print(F(" DIR2=")); Serial.print(encoderDirection[1]);
  Serial.print(F(" X=")); Serial.print(currentPosJ1);
  Serial.print(F(" E0=")); Serial.print(currentPosJ2);
  Serial.print(F(" Y=")); Serial.print(currentBallXSteps);
  Serial.print(F(" Z=")); Serial.println(currentBallYSteps);
  Serial.print(F("S1=")); Serial.print(settings.sensitivity[0]);
  Serial.print(F(" S2=")); Serial.print(settings.sensitivity[1]);
  Serial.print(F(" I1=")); Serial.print(settings.reverse[0]);
  Serial.print(F(" I2=")); Serial.print(settings.reverse[1]);
  Serial.print(F(" MB=")); Serial.print(settings.matrixBrightness);
  Serial.print(F(" SB=")); Serial.print(settings.stripBrightness);
  Serial.print(F(" VEL=")); Serial.print(settings.speed);
  Serial.print(F(" AXIS_MAX_X/Y/Z/E0="));for(unsigned i=0;i<4;++i){if(i)Serial.print('/');Serial.print(Mechanical::AXIS_MAX_SPEED[i]);}
  Serial.print(F(" COURANTS_X/Y/Z/E0_mA="));Serial.print(X_CURRENT_MA);Serial.print('/');Serial.print(Y_CURRENT_MA);Serial.print('/');Serial.print(Z_CURRENT_MA);Serial.print('/');Serial.print(E0_CURRENT_MA);
  Serial.print(F(" ACC=")); Serial.print(settings.acceleration);
  Serial.print(F(" JRK=")); Serial.print(settings.jerk);
  Serial.print(F(" GAP_US=")); Serial.print(motionMaximumGapUs);
  Serial.print(F(" BUD=")); Serial.print(settings.ledBudgetMa);
  Serial.print(F(" OTH=")); Serial.println(settings.otherLoadsMa);
#if ENABLE_DISPLAY || ENABLE_LEDS
  Serial.print(F("LED estimate mA=")); Serial.print(ledBus.estimatedMa);
  Serial.print(F(" scale/255=")); Serial.print(ledBus.scale);
  Serial.print(F(" frames=")); Serial.print(ledBus.frames);
  Serial.print(F(" errors=")); Serial.println(ledBus.errors);
#endif
}

static bool settingValue(const char *name, long value) {
  if ((strcmp(name, "S1") == 0 || strcmp(name, "S2") == 0) && value >= 1 && value <= 500)
    settings.sensitivity[name[1] == '1' ? 0 : 1] = value;
  else if ((strcmp(name, "I1") == 0 || strcmp(name, "I2") == 0) && value >= 0 && value <= 1)
    settings.reverse[name[1] == '1' ? 0 : 1] = value;
  else if (strcmp(name, "MB") == 0 && value >= 1 && value <= 100) {
    settings.matrixBrightness = value;
#if ENABLE_DISPLAY
    matrix.setBrightness(value); ledShow(matrix);
#endif
  } else if (strcmp(name, "SB") == 0 && value >= 1 && value <= 150) {
    settings.stripBrightness = value;
#if ENABLE_LEDS
    strip.setBrightness(value); ledShow(strip);
#endif
  } else if (strcmp(name, "VEL") == 0 && value >= 100 && value <= Mechanical::MAX_SPEED) settings.speed = value;
  else if (strcmp(name, "ACC") == 0 && value >= 500 && value <= Mechanical::ACCELERATION) settings.acceleration = value;
  else if (strcmp(name, "JRK") == 0 && value >= 50000 && value <= 3200000) settings.jerk = value;
  else if (strcmp(name, "BUD") == 0 && value >= 3000 && value <= 12000 && value > settings.otherLoadsMa + 500)
    settings.ledBudgetMa = value;
  else if (strcmp(name, "OTH") == 0 && value >= 0 && value <= 5000 && value + 500 < settings.ledBudgetMa)
    settings.otherLoadsMa = value;
  else if (!strncmp(name, "VOL", 3) && (name[3] == 'S' || name[3] == 'H' || name[3] == 'T') && !name[4] && value >= 0 && value <= 100)
    settings.volume[name[3] == 'S' ? 0 : name[3] == 'H' ? 1 : 2] = uint8_t(value);
  else if ((!strcmp(name,"SGX") || !strcmp(name,"SGY") || !strcmp(name,"SGZ") || !strcmp(name,"SGE")) && value>=1 && value<=255) {
    const unsigned axis = name[2]=='X'?0:name[2]=='Y'?1:name[2]=='Z'?2:3;
    sgThresholds[axis]=value;
    calibrationLoaded=true;referenceValid=false;awaitingArm=true; // Fixed profile stays configured; find MIN again.
  }
#if ENABLE_LEDS
  // Flashs d'impact (Studio, onglet LED et son) : fond 0..100 %, vitesse du fond 25..400 %, puissance 10..100 %, portee de la vague 1..150 LED.
  else if (!strcmp(name, "LBG") && value >= 0 && value <= 100) smash_lights::liveFx().bgPct = uint8_t(value);
  else if (!strcmp(name, "LBS") && value >= 25 && value <= 400) smash_lights::liveFx().bgSpeed = uint16_t(value);   // vitesse des fonds animes
  else if (!strcmp(name, "LFL") && value >= 10 && value <= 100) smash_lights::liveFx().flashPct = uint8_t(value);
  else if (!strcmp(name, "LFW") && value >= 1 && value <= 150) smash_lights::liveFx().width = uint8_t(value);
  else if (!strcmp(name, "LHM") && ((value >= 0 && value <= 3) || value == 255)) smash_lights::liveFx().hitMode = uint8_t(value);   // effet d'impact en direct (255 = celui du jeu)
  else if (!strcmp(name, "LBM") && ((value >= 0 && value <= 5) || value == 255)) smash_lights::liveFx().bgMode = uint8_t(value);   // fond en direct pour les essais LED (255 = celui du jeu)
#endif
  else return false;
#if (ENABLE_DISPLAY || ENABLE_LEDS) && SMASH_LED_DMA
  ledBus.request(); // appliquer aussi un nouveau budget sur une image immobile
#endif
  return true;
}


#ifdef HOMING_SEQUENCE_BENCH
static bool uartBenchRunning=false;
static void uartBenchTest(){
 if(uartBenchRunning||calibrationRunning||faultLatched){Serial.println("UARTTEST REFUSE - REDEMARRER APRES CONTROLE");return;}
 const bool previousExclusive=thermalExclusive;
 uartBenchRunning=true;paused=true;stopAllDrivers();
 bool bad=false;
 if(!tmcExclusiveEnter()){faultLatched=true;bad=true;Serial.println("UARTTEST BUS NON CALME - TEST INTERROMPU");}
 TMC2209Stepper*drivers[4]={&driverX,&driverY,&driverZ,&driverE0};const char*names[4]={"X/J1","Y/BALLE","Z/PONT_DOUBLE","E0/J2"};
 Serial.println("UARTTEST V21 IMMOBILE - BUS EXCLUSIF - SURVEILLANCE ASYNCHRONE SUSPENDUE");
 for(unsigned axis=0;axis<4&&!faultLatched;++axis){unsigned errors=0,reads=0;
  Serial.print("UARTTEST DEBUT AXE=");Serial.println(names[axis]);
  for(unsigned n=0;n<50&&!faultLatched;++n){modeButtonTick();if(faultLatched)break;auto*d=drivers[axis];uint32_t status=d->DRV_STATUS();++reads;
   if(d->CRCerror){++errors;bad=true;}else{
    thermal.status(axis,status,millis());
    if(status&bench::DRIVER_FAULT_MASK){faultLatched=true;Serial.print(names[axis]);Serial.print(" UARTTEST DRV_STATUS=0x");Serial.println(status,HEX);break;}
   }
   (void)d->SG_RESULT();++reads;if(d->CRCerror){++errors;bad=true;}delay(1);
  }
  Serial.print(names[axis]);Serial.print(" UARTTEST LECTURES=");Serial.print(reads);Serial.print("/100 CRC_ERREURS=");Serial.println(errors);
 }
 if(bad){faultLatched=true;referenceValid=false;Serial.println("UARTTEST ECHEC - HOME INTERDIT - CONTROLER PUIS REDEMARRER");}
 else if(faultLatched)Serial.println("UARTTEST INTERROMPU - DEFAUT OU STOP - HOME INTERDIT");
 else Serial.println("UARTTEST OK IMMOBILE - 4 AXES TERMINES - RUN POUR HOME");
 // Always restore bus ownership, including CRC, STOP and driver-fault exits.
 thermalExclusive=previousExclusive;uartBenchRunning=false;
}
#endif
// ---------------- Mode Studio : moteurs NEMA coupes quand le Studio est branche en USB ----------------
// Des que le Studio se connecte (port COM ouvert) et que la table est a l'arret (pause ou pas de reference),
// les 4 moteurs sont coupes. Ils ne se rallument que pour un test moteur : HOME / CALIBRATE, ARM, RESUME,
// MEASURE, PLACE ou WAKE du Studio, ou un bouton de la table (MODE / SELECT) -> nouvelle prise d'origine.
// Apres un test moteur, 10 s sans nouvelle commande moteur -> coupure de nouveau. Une partie en cours n'est
// jamais coupee ; elle le sera des qu'elle passera en pause.
static bool motorsSleeping = false;
static uint32_t idleSince = 0;
static void motorsSleep() {
  stopAllDrivers(); paused = true; awaitingArm = true; motorsSleeping = true; idleSince = 0;
  Serial.println(F("MOTEURS COUPES (mode Studio) : prise d'origine au prochain test moteur ou bouton."));
}
static bool motorsWake(const __FlashStringHelper *why) {
  if (!motorsSleeping) return true;
  if (appMode != APP_SMASH || faultLatched || calibrationRunning || !allDriversReady() || !gamePeerReady()) {
    Serial.println(F("REVEIL REFUSE : defaut, drivers ou synchronisation ESP32.")); return false;
  }
  Serial.print(F("REVEIL MOTEURS (")); Serial.print(why); Serial.println(F(") : prise d'origine..."));
  motorsSleeping = false; paused = true; awaitingArm = true;
  const bool ok = runCalibration(false);
  paused = true; awaitingArm = ok; referenceValid = ok; idleSince = 0;
  if (!ok) { motorsSleeping = true; Serial.println(F("ECHEC : controler mecanique et seuils avant redemarrage.")); }
  else Serial.println(F("TERMINE : moteurs actifs, ARM pour activer le jeu."));
  return ok;
}
static void motorsSleepTick() {
  static bool hostWas = false;
  const bool host = bool(Serial);
  const uint32_t now = millis();
  if (motorsSleeping && referenceValid) motorsSleeping = false;   // origine refaite par un autre chemin (ESP32, menu)
  if (motorsSleeping) {
    if (modeBtn() || digitalRead(SELECT_MODE_PIN) == LOW) {
      motorsWake(F("BOUTON"));
      const uint32_t t0 = millis();                     // attendre que le bouton soit relache (pas d'autre action)
      while ((modeBtn() || digitalRead(SELECT_MODE_PIN) == LOW) && millis() - t0 < 3000) {}
    }
    hostWas = host; return;
  }
  const bool stopped = appMode == APP_SMASH && !faultLatched && !calibrationRunning && (paused || !referenceValid);
  if (!host || !stopped) { idleSince = 0; hostWas = host; return; }
  if (!hostWas) idleSince = now - 10000;               // le Studio vient de se connecter : coupure tout de suite
  else if (!idleSince) idleSince = now;
  hostWas = host;
  if (now - idleSince >= 10000) motorsSleep();
}
static void executeCommand(char *line) {
  // Mode Studio : un test moteur rallume les moteurs (prise d'origine) ; il compte comme activite pour les 10 s.
  const bool motorCmd = !strcmp(line, "WAKE") || !strcmp(line, "ARM") || !strcmp(line, "RESUME") || !strcmp(line, "HOME") ||
                        !strcmp(line, "CALIBRATE") || !strncmp(line, "MEASURE ", 8) || !strncmp(line, "PLACE ", 6);
  if (motorCmd) idleSince = 0;
  if (motorsSleeping && !calibrationRunning && motorCmd && strcmp(line, "HOME") && strcmp(line, "CALIBRATE")) {
    if (!motorsWake(F("STUDIO"))) return;
    if (!strcmp(line, "WAKE") || !strcmp(line, "RESUME")) return;
  }
  if (!strcmp(line, "WAKE")) { Serial.println(F("MOTEURS ACTIFS")); return; }
  if (!strcmp(line, "MOTORS OFF")) {
    if (!motorsSleeping && appMode == APP_SMASH && !faultLatched && !calibrationRunning && (paused || !referenceValid)) motorsSleep();
    else Serial.println(F("MOTEURS NON COUPES : partie en cours ou deja coupes."));
    return;
  }
  // Etape 5b : test de la chaine STATE_REQUEST avec la SKR seule en USB. ESPREQ PAUSE -> l'ESP32 renvoie
  // STATE_REQUEST PAUSE, que la SKR execute comme une demande de l'ESP32.
  if (!strncmp(line, "ESPREQ ", 7)) {
    static const char *const N[] = {"HOME", "ARM", "PAUSE", "RESUME", "STOP", "SERVICE"};
    for (uint8_t i = 0; i < 6; ++i) if (!strcmp(line + 7, N[i])) {
      linkInputEvent(uint8_t(i + 1), smash_wire::IN_TEST_REQUEST, 0, millis());
      Serial.print(F("ESPREQ ENVOYE A L'ESP32 : ")); Serial.println(N[i]); return; }
    Serial.println(F("ESPREQ ECHEC : ESPREQ HOME|ARM|PAUSE|RESUME|STOP|SERVICE")); return;
  }
#ifdef HOMING_SEQUENCE_BENCH
 if(uartBenchRunning&&strcmp(line,"STOP")){Serial.println("UARTTEST EN COURS - STOP DISPONIBLE");return;}
 if(!strcmp(line,"UARTTEST")){uartBenchTest();return;}
 if(!strcmp(line,"SET HOME 2000")||!strcmp(line,"SET HOME 3000")||!strcmp(line,"SET HOME 4000")){
  if(calibrationRunning||faultLatched||!paused){Serial.println("HOME RATE REFUSE");return;}
  validated_home::homeMinRate=!strcmp(line,"SET HOME 2000")?2000:!strcmp(line,"SET HOME 3000")?3000:4000;
  Serial.print("HOME CIBLE_PAS_S=");Serial.println(validated_home::homeMinRate);return;
 }
#endif
 if(calibrationRunning&&strcmp(line,"STOP")&&strcmp(line,"STATUS")){Serial.println("HOME EN COURS - STOP OU STATUS UNIQUEMENT");return;}
#ifdef SMASH_AI_BENCH
 if(!strcmp(line,"RUN")){if(aiBenchStarted){motionUsbNotice("IA DEJA DEMARREE - STOP OU PAUSE\r\n");return;}aiBenchStart();return;}
 if(!strcmp(line,"HOME")||!strcmp(line,"CALIBRATE")||!strcmp(line,"ARM")){Serial.println("IA BENCH : RUN EFFECTUE HOME PUIS PARTIE");return;}
#endif
  if (calibrationRunning && strcmp(line, "STOP")) {
    motionUsbNotice("CALIBRATION EN COURS : seul STOP est accepte.\r\n");return;
  }
  if (stepEngine.begun && !paused && (appMode == APP_ENCODER || (appMode == APP_SMASH && referenceValid))) {
    if (strcmp(line, "PAUSE") && strcmp(line, "STOP") && strcmp(line, "TRACE 1") && strcmp(line, "TRACE 0") && strcmp(line, "ENC 1") && strcmp(line, "ENC 0") &&
        strncmp(line, "PLACE ", 6) && strncmp(line, "RECUL ", 6)) {   // reglage du placement : en jeu, attente de service
      motionUsbNotice("PAUSE avant cette commande.\r\n"); return;
    }
  }
  if (!strcmp(line, "TRACE 1")) { traceMotion = true; Serial.println(F("TRACE ON")); return; }
  if (!strcmp(line, "TRACE 0")) { traceMotion = false; Serial.println(F("TRACE OFF")); return; }
  // Calibration codeurs (Studio) : envoi des compteurs bruts ~20 fois/s. Le Studio renvoie "ENC 1"
  // toutes les 2 s ; sans ce renouvellement l'envoi s'arrete seul au bout de 5 s (Studio ferme,
  // cable debranche) pour ne jamais remplir le port USB.
  if (!strcmp(line, "ENC 1")) { if (!encStream) Serial.println(F("ENC ON")); encStream = true; encStreamKeepMs = millis(); return; }
  if (!strcmp(line, "ENC 0")) { encStream = false; Serial.println(F("ENC OFF")); return; }
  // Intensite des essais : LEDLEVEL <1..100> en %, 0 = luminosite du jeu (le limiteur de courant BUD reste actif).
  if (!strncmp(line, "LEDLEVEL", 8)) {
    unsigned lv = 999;
    if (sscanf(line, "LEDLEVEL %u", &lv) == 1 && lv <= 100) { ledTestLevel = uint8_t(lv); Serial.print(F("LEDLEVEL OK ")); Serial.println(lv); }
    else Serial.println(F("LEDLEVEL ECHEC : LEDLEVEL <0..100>"));
    return;
  }
  // Effets reels du jeu sur les bandeaux : LEDGAME <bandeau 0..4> <jeu 0..2> <effet 0..6> (mode service LED).
  if (!strncmp(line, "LEDGAME", 7)) {
    if (!ledTestAllowed()) { Serial.println(F("LEDTEST REFUSE : mettre le jeu en PAUSE ou la table dans le menu service, entree LED")); return; }
    unsigned sec = 9, game = 9, scene = 9;
    if (sscanf(line, "LEDGAME %u %u %u", &sec, &game, &scene) == 3 && sec <= 4 && game <= 2 && scene <= 7) {
      ledTestSection = int8_t(sec); ledGameGame = uint8_t(game); ledGameScene = int8_t(scene); ledGameStart = millis(); ledGameTrig = 0; ledGamePaint();
      Serial.print(F("LEDTEST OK JEU=")); Serial.print(game); Serial.print(F(" EFFET_JEU=")); Serial.print(scene); Serial.print(F(" BANDEAU=")); Serial.println(sec);
      return;
    }
    Serial.println(F("LEDTEST ECHEC : LEDGAME <bandeau 0..4> <jeu 0..2> <effet 0..7>")); return;
  }
  // Essai des 4 bandeaux LED (Studio, onglet Couleurs LED) : seulement dans le mode service LED.
  if (!strncmp(line, "LEDTEST", 7)) {
    if (!ledTestAllowed()) { Serial.println(F("LEDTEST REFUSE : mettre le jeu en PAUSE ou la table dans le menu service, entree LED")); return; }
    if (!strcmp(line, "LEDTEST OFF")) { ledTestSection = -1; ledGameScene = -1; ledTestLevel = 0;
#if ENABLE_LEDS
      for (uint16_t i = 0; i < NUM_STRIP_LEDS; ++i) strip.setPixelColor(i, 0); strip.setBrightness(settings.stripBrightness); ledShow(strip);
#endif
      Serial.println(F("LEDTEST OFF")); return; }
    unsigned sec = 9; char hex[8] = {0};
    const int n = sscanf(line, "LEDTEST %u %6s", &sec, hex);
    if (n == 2 && sec <= 4) {
      ledTestColor = strtoul(hex, nullptr, 16) & 0xFFFFFF; ledTestSection = int8_t(sec); ledGameScene = -1; ledTestPaint();
      Serial.print(F("LEDTEST OK BANDEAU=")); Serial.print(sec); Serial.print(F(" LEDS="));
      Serial.print(LED_SEC1); Serial.print('/'); Serial.print(LED_SEC2); Serial.print('/'); Serial.print(LED_SEC3); Serial.print('/'); Serial.println(LED_SEC4);
      return;
    }
    Serial.println(F("LEDTEST ECHEC : LEDTEST <0..4> <RRGGBB> ou LEDTEST OFF")); return;
  }
  if (!strcmp(line, "HELP")) {
    Serial.println(F("HELP STATUS PAUSE RESUME STOP ZERO ARM HOME CALIBRATE MEASURE TRACE 1/0 ENC 1/0"));
    Serial.println(F("MODE: jeu puis joueurs ; J1/J2: valider ; apres match MODE revient au choix du jeu."));
    Serial.println(F("SET S1|S2 1..500 ; I1|I2 0..1 ; MB 1..100 ; SB 1..150"));
    Serial.println(F("SET VEL 100..30000 ; ACC 500..24000 ; JRK 50000..3200000 ; BUD 3000..12000 ; OTH 0..5000"));
    Serial.println(F("SET SGX|SGY|SGZ|SGE 1..255 : sensibilite avant CALIBRATE."));
    Serial.println(F("HOME : X/E0 MIN ensemble puis MAX utile (course - 10 mm) ; Y/Z MIN ensemble puis centrage X/Y/Z/E0 simultane a 10000 pas/s, au centre des courses mesurees (Studio)."));
    Serial.println(F("Profil mecanique fixe. Reglages USB en RAM. ZERO retire : utiliser HOME."));
    Serial.println(F("MEASURE X|Y|Z|E0 : mesure la longueur reelle de l'axe isole (butee basse puis haute, StallGuard). PAUSE requis, HOME requis apres."));
#ifdef SPEED_TEST_APP
    Serial.println(F("VT X|Y|Z|E0 <pas/s> <pas/s2> <course mm> <cycles> [16|8|4] [0|1 SpreadCycle] [mA] : test de vitesse avec controle des pas perdus (firmware skr_speed)."));
#endif
#ifdef BOUNCE_TEST_APP
    Serial.println(F("VR <vY> <vZ> <aY> <aZ> <course Y mm> <course Z mm> <secondes> [mA Y] [mA Z] : rebonds arrondis Y+Z en 1/8 SpreadCycle, pas perdus controles (firmware skr_rebond)."));
#endif
    return;
  }
  if (!strcmp(line, "STATUS")) { printStatus();Serial.print("HOME_DRV_STATUS_VALIDE=");Serial.println(calibrationFaultStatusValid); return; }
  if (!strcmp(line, "STOP")) {
    melody = nullptr; astraAudio.stop();
#if ENABLE_BUZZER
    astraAudio.stop();
#endif
    faultLatched = true; referenceValid = false; paused = true;
    stopAllDrivers(); setFaultText("STOP USB", 9);
    Serial.println(F("STOP verrouille : moteurs desactives. Redemarrage puis nouveau referencement requis.")); return;
  }
  // Reglage du placement balle / raquette en direct (Studio, onglet Test course) :
  //   PLACE J1|J2        : en attente de service, la balle se place devant la raquette de ce joueur
  //   RECUL J1|J2 <0..300> : recul de la ligne de frappe en dixiemes de mm, applique tout de suite
  if (!strncmp(line, "PLACE ", 6) || !strncmp(line, "RECUL ", 6)) {
    const bool place = line[0] == 'P';
    const char *p = line + 6;
    uint8_t player = 0;
    if (!strncmp(p, "J1", 2)) player = 1; else if (!strncmp(p, "J2", 2)) player = 2;
    if (!player) { Serial.println(F("PLACEMENT ECHEC : joueur J1 ou J2")); return; }
    if (!place) {
      const long tenths = strtol(p + 2, nullptr, 10);
      if (tenths < 0 || tenths > 300) { Serial.println(F("PLACEMENT ECHEC : recul 0..300 dixiemes de mm")); return; }
      SafePlay::reboundExtraTenths()[player - 1] = int16_t(tenths);
    }
    const bool ready = referenceValid && !faultLatched && !paused && gameMenu.stage == makers::PLAYING && waitingServe &&
                       !pointHoldUntil && !matchOver && !match.betweenSets && currentMode != MODE_DEMO;
    if (place) {
      if (!ready) { Serial.println(F("PLACEMENT ECHEC : jeu arme, en attente de service, hors pause")); return; }
      servicePlayer = player; if (gameMenu.active == makers::HOCKEY) gameSession.server = player;
    }
    if (ready) { stepEngine.stopServeFollow(); resetBall(gameServer()); scoreNeedsUpdate = true; }
    Serial.print(F("PLACEMENT SERVICE=J")); Serial.print(gameServer());
    Serial.print(F(" RECUL_J1=")); Serial.print(SafePlay::reboundExtraTenths()[0]);
    Serial.print(F(" RECUL_J2=")); Serial.print(SafePlay::reboundExtraTenths()[1]);
    Serial.print(F(" LIGNE_J1=")); Serial.print(SafePlay::reboundInsetSteps(1));
    Serial.print(F(" LIGNE_J2=")); Serial.println(BALL_RANGE_X_STEPS - SafePlay::reboundInsetSteps(2));
    return;
  }
  if (!strcmp(line, "PAUSE")) { if (!paused) togglePause(); return; }
  if (!strcmp(line, "RESUME")) { if (paused) togglePause(); return; }
#ifdef HOMING_SEQUENCE_BENCH
  if(!strcmp(line,"RUN")||!strcmp(line,"HOME")){
    if(faultLatched||!allDriversReady()){
      Serial.println(F("REFUSE : defaut verrouille ou driver indisponible."));return;
    }
    paused=true;referenceValid=false;
    const bool ok=runCalibration(false);paused=true;
    Serial.println(ok?F("TEST HOMING TERMINE - MAINTIEN CENTRE - RUN POUR REFAIRE."):F("TEST INTERROMPU - CONTROLER PUIS REDEMARRER."));return;
  }
#endif
  if (!strcmp(line, "CALIBRATE") || !strcmp(line, "HOME")) {
    const bool full = !strcmp(line, "CALIBRATE");
    if (appMode != APP_SMASH || faultLatched || !allDriversReady() || !gamePeerReady() ||
        (referenceValid && !paused)) {
      Serial.println(F("REFUSE : jeu arrete, drivers et synchronisation ESP32 requis."));return;
    }
    paused=true;awaitingArm=true;motorsSleeping=false;
    const bool ok=runCalibration(full);
    paused=true;awaitingArm=ok;referenceValid=ok;if(ok)motorsSleeping=false;idleSince=0;
    Serial.println(ok?F("TERMINE : ARM pour activer le jeu."):F("ECHEC : controler mecanique et seuils avant redemarrage."));
    return;
  }
  if (!strncmp(line, "MEASURE ", 8)) {
    if (faultLatched || !allDriversReady()) { Serial.println(F("MESURE REFUSEE : defaut verrouille ou driver indisponible.")); return; }
    if (!paused) { Serial.println(F("PAUSE requise pour mesurer un axe.")); return; }
    const char *ax = line + 8;
    unsigned axisN = 255;
    if (!strcmp(ax, "X")) axisN = 0; else if (!strcmp(ax, "Y")) axisN = 1;
    else if (!strcmp(ax, "Z")) axisN = 2; else if (!strcmp(ax, "E0")) axisN = 3;
    if (axisN == 255) { Serial.println(F("MESURE : AXE INCONNU (X Y Z E0)")); return; }
    const bool ok = runAxisMeasure(axisN);
    Serial.println(ok ? F("MESURE OK") : F("MESURE ECHEC : controler mecanique et seuils."));
    return;
  }
#ifdef SPEED_TEST_APP
  // Test de vitesse (firmware skr_speed uniquement) : VT <X|Y|Z|E0> <pas/s> <pas/s2> <course mm> <cycles>
  if (!strncmp(line, "VT ", 3)) {
    char ax[4]; long vmax, accel, strokeMm, cycles, ms = 16, chop = 0, testMa = 0;
    // 6e parametre facultatif : micro-pas des allers-retours (16, 8 ou 4). Vitesses toujours en pas 1/16 (80 pas/mm).
    // 7e parametre facultatif : 0 = StealthChop (comme le jeu), 1 = SpreadCycle pendant les allers-retours.
    // 8e parametre facultatif : courant moteur pendant les allers-retours en mA (0 = courant de jeu).
    const int fields = sscanf(line, "VT %3s %ld %ld %ld %ld %ld %ld %ld", ax, &vmax, &accel, &strokeMm, &cycles, &ms, &chop, &testMa);
    if (fields < 5 || fields > 8 || chop < 0 || chop > 1) {
      Serial.println(F("VT ECHEC : syntaxe VT <X|Y|Z|E0> <pas/s> <pas/s2> <course mm> <cycles>")); return;
    }
    unsigned axisN = 255;
    if (!strcmp(ax, "X")) axisN = 0; else if (!strcmp(ax, "Y")) axisN = 1;
    else if (!strcmp(ax, "Z")) axisN = 2; else if (!strcmp(ax, "E0")) axisN = 3;
    if (axisN == 255) { Serial.println(F("VT ECHEC : AXE INCONNU (X Y Z E0)")); return; }
    const long stroke = strokeMm * 80;
    const long maxStroke = Mechanical::AXIS_TRAVEL[axisN] - 1600;
    if (testMa != 0 && (testMa < 200 || testMa > 2000)) { Serial.println(F("VT ECHEC : courant 200..2000 mA (0 = courant de jeu)")); return; }
    if (ms != 16 && ms != 8 && ms != 4) { Serial.println(F("VT ECHEC : micro-pas 16, 8 ou 4")); return; }
    const long div = 16 / ms;
    if (vmax < 1000 || vmax / div > 50000 || vmax > 120000) { Serial.print(F("VT ECHEC : vitesse 1000..")); Serial.print(min(50000L * div, 120000L)); Serial.println(F(" pas/s (equivalent 1/16) pour ce micro-pas")); return; }
    if (accel < 20000 || accel > 2000000) { Serial.println(F("VT ECHEC : acceleration 20000..2000000 pas/s2")); return; }
    if (stroke < 1600 || stroke > maxStroke) { Serial.print(F("VT ECHEC : course 20.."));Serial.print(maxStroke / 80);Serial.println(F(" mm pour cet axe")); return; }
    if (cycles < 1 || cycles > 50) { Serial.println(F("VT ECHEC : cycles 1..50")); return; }
    const float rampSteps = (float(vmax) * vmax - 1e6f) / (2.0f * accel);
    if (rampSteps * 2 > stroke) { Serial.print(F("VT ATTENTION : course trop courte pour atteindre la vitesse, il faudrait "));Serial.print(long(rampSteps * 2 / 80));Serial.println(F(" mm")); }
    if (rampSteps / div > 32768) { Serial.println(F("VT ATTENTION : acceleration trop faible, la rampe sera tronquee")); }
    Serial.print(F("VT DEBUT AXE=")); Serial.print(ax); Serial.print(F(" VITESSE=")); Serial.print(vmax);
    Serial.print(F(" ACCEL=")); Serial.print(accel); Serial.print(F(" COURSE_MM=")); Serial.print(strokeMm);
    Serial.print(F(" CYCLES=")); Serial.print(cycles); Serial.print(F(" MICROPAS=1/")); Serial.print(ms);
    Serial.print(chop ? F(" HACHEUR=SPREADCYCLE") : F(" HACHEUR=STEALTHCHOP"));
    Serial.print(F(" COURANT_MA=")); if (testMa) Serial.println(testMa); else Serial.println(F("JEU"));
    if (!runSpeedTest(axisN, vmax, accel, stroke, cycles, (unsigned)ms, chop != 0, (uint16_t)testMa)) Serial.println(F("VT ECHEC : voir les lignes ARRET ci-dessus"));
    return;
  }
#endif
#ifdef BOUNCE_TEST_APP
  // Rebonds arrondis (firmware skr_rebond) : VR <vY> <vZ> <aY> <aZ> <course Y mm> <course Z mm> <secondes> [mA Y] [mA Z]
  if (!strncmp(line, "VR ", 3)) {
    long vY, vZ, aY, aZ, cY, cZ, sec, maY = 0, maZ = 0;
    const int fields = sscanf(line, "VR %ld %ld %ld %ld %ld %ld %ld %ld %ld", &vY, &vZ, &aY, &aZ, &cY, &cZ, &sec, &maY, &maZ);
    if (fields < 7) { Serial.println(F("VR ECHEC : syntaxe VR <vY> <vZ> <aY> <aZ> <course Y mm> <course Z mm> <secondes> [mA Y] [mA Z]")); return; }
    if (faultLatched || !allDriversReady()) { Serial.println(F("VR ECHEC : defaut verrouille ou driver indisponible (REFUSE)")); return; }
    if (vY < 1000 || vY > (long)Mechanical::SPEED_LIMIT_1_8 || vZ < 1000 || vZ > (long)Mechanical::SPEED_LIMIT_1_8) { Serial.print(F("VR ECHEC : vitesses 1000..")); Serial.print(Mechanical::SPEED_LIMIT_1_8); Serial.println(F(" pas/s")); return; }
    if (aY < 20000 || aY > 2000000 || aZ < 20000 || aZ > 2000000) { Serial.println(F("VR ECHEC : accelerations 20000..2000000 pas/s2")); return; }
    const long maxY = 2L * (Mechanical::AXIS_CENTER[1] - 3600) / 80, maxZ = 2L * (Mechanical::AXIS_CENTER[2] - 3600) / 80;
    if (cY < 50 || cY > maxY || cZ < 50 || cZ > maxZ) { Serial.print(F("VR ECHEC : course Y 50..")); Serial.print(maxY); Serial.print(F(" mm, course Z 50..")); Serial.print(maxZ); Serial.println(F(" mm")); return; }
    if (sec < 5 || sec > 300) { Serial.println(F("VR ECHEC : duree 5..300 s")); return; }
    if ((maY != 0 && (maY < 200 || maY > 2000)) || (maZ != 0 && (maZ < 200 || maZ > 2000))) { Serial.println(F("VR ECHEC : courant 200..2000 mA (0 = courant de jeu)")); return; }
    Serial.print(F("VR DEBUT VY=")); Serial.print(vY); Serial.print(F(" VZ=")); Serial.print(vZ); Serial.print(F(" AY=")); Serial.print(aY); Serial.print(F(" AZ=")); Serial.print(aZ);
    Serial.print(F(" COURSE_Y_MM=")); Serial.print(cY); Serial.print(F(" COURSE_Z_MM=")); Serial.print(cZ); Serial.print(F(" DUREE_S=")); Serial.println(sec);
    if (!runBounceTest((uint32_t)vY, (uint32_t)vZ, (uint32_t)aY, (uint32_t)aZ, (int32_t)(cY * 80), (int32_t)(cZ * 80), (uint32_t)sec, (uint16_t)maY, (uint16_t)maZ)) Serial.println(F("VR ECHEC : voir les lignes ARRET ci-dessus"));
    return;
  }
#endif
  if (!strcmp(line, "ZERO")) { Serial.println(F("ZERO retire : HOME pour retrouver le MIN physique.")); return; }
  if (!strcmp(line, "ARM")) {
    if(!gamePeerReady()){Serial.println(F("REFUSE : synchronisation ESP32 requise."));return;}
    if (appMode != APP_SMASH || !referenceValid || !paused || faultLatched || !allDriversReady()) {
      Serial.println(F("REFUSE : reference valide et drivers OK requis.")); return;
    }
    enableGameDrivers(); paused = false; awaitingArm = false; resetBall(gameServer());
    lastBallUpdate = millis(); demoTextShown = false; scoreNeedsUpdate = true;
    for (auto &r : ramps) r.reset();
    motionStartFromCurrent();
    updateScoreboard(); motionUsbNotice("JEU ACTIVE\r\n"); return;
  }
  char name[8], extra; long value;
  if (sscanf(line, "SET %7s %ld %c", name, &value, &extra) == 2) {
    if ((appMode == APP_SMASH || appMode == APP_ENCODER) && !paused && referenceValid) {
      Serial.println(F("PAUSE requise pour modifier les reglages.")); return;
    }
    if (appMode == APP_ENCODER && !paused) {
      Serial.println(F("PAUSE requise pour modifier les reglages.")); return;
    }
    const bool done = settingValue(name, value);
    if (done && !strncmp(name, "VOL", 3)) service_store::save(settings.volume);   // SET VOLS/VOLH/VOLT : sauvegarde
    Serial.println(done ? F("OK") : F("VALEUR INVALIDE")); return;
  }
  Serial.println(F("COMMANDE INVALIDE : HELP"));
}

static void encStreamTick() {
  if (!encStream) return;
  const uint32_t ms = millis();
  if (ms - encStreamKeepMs > 5000) { encStream = false; return; }
  if (ms - encStreamLastMs < 50) return;
  if (Serial.availableForWrite() < 64) return;   // jamais bloquant : on saute l'envoi si le port est plein
  encStreamLastMs = ms;
  noInterrupts(); const int32_t c0 = (int32_t)encoderCount[0], c1 = (int32_t)encoderCount[1]; interrupts();
  Serial.print(F("ENC J1=")); Serial.print(c0); Serial.print(F(" J2=")); Serial.print(c1);
  Serial.print(F(" S1=")); Serial.print(settings.sensitivity[0]); Serial.print(F(" S2=")); Serial.print(settings.sensitivity[1]);
  Serial.print(F(" I1=")); Serial.print(settings.reverse[0]); Serial.print(F(" I2=")); Serial.println(settings.reverse[1]);
}

static void serialTick() {
  encStreamTick();
  static char line[64]; static uint8_t length = 0; static bool overflow = false;
  // Travail borné : ne pas affamer les moteurs avec un flot série continu.
  for (uint8_t n = 0; n < 16 && Serial.available(); ++n) {
    const char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (overflow) motionUsbNotice("LIGNE TROP LONGUE\r\n");
      else if (length) {
        char command[sizeof(line)];
        line[length] = 0; memcpy(command,line,length+1);
        // HOME/RUN keep servicing USB: reset the parser before calling them,
        // otherwise a nested STOP can be appended to the unfinished RUN line.
        length=0;overflow=false;
        executeCommand(command);
      }
      length = 0; overflow = false;
    } else if (length < sizeof(line) - 1 && !overflow) line[length++] = c;
    else overflow = true;
  }
}

// Menu CFG : codeur J1 = choisir le reglage ; bouton J1 = editer (la valeur clignote), codeur J1 = monter / baisser,
// bouton J1 = valider ; bouton service = retour (annule pendant l'edition). Le bouton 2P garde l'ancien
// fonctionnement (valeur suivante). Les volumes VOLS / VOLH / VOLT (SMASH / HOCKEY / STRANGE) sont entendus
// en direct et sauvegardes en flash a la validation ; les autres reglages restent ceux du Studio au redemarrage.
static long settingStep(uint8_t sel, long v, int8_t dir) {
  auto clampL = [](long x, long lo, long hi) { return x < lo ? lo : x > hi ? hi : x; };
  switch (sel) {
    case 0: case 1: return clampL(v + dir, 1, 500);
    case 2: case 3: return !v;
    case 4: return clampL(v + 5 * dir, 1, 100);
    case 5: return clampL(v + 10 * dir, 10, 150);
    case 6: return clampL(v + 500L * dir, 500, Mechanical::MAX_SPEED);
    case 7: return clampL(v + 1000L * dir, 1000, Mechanical::ACCELERATION);
    case 8: return clampL(v + 100000L * dir, 100000, 2000000);
    case 9: return clampL(v + 1000L * dir, settings.otherLoadsMa + 1000, 12000);
    case 10: return clampL(v + 500L * dir, 0, settings.ledBudgetMa > 6000 ? 5000 : settings.ledBudgetMa - 1000);
    default: return clampL(v + 5 * dir, 0, 100);       // volumes
  }
}

static bool settingsMenu() {   // true = EXIT : sauvegarde puis retour au jeu
  static const char *const names[] = {"S1", "S2", "I1", "I2", "MB", "SB", "VEL", "ACC", "JRK", "BUD", "OTH", "VOLS", "VOLH", "VOLT", "ERR", "EXIT"};
  static const char *const labels[] = {"S1", "S2", "I1", "I2", "MB", "SB", "VEL", "ACC", "JRK", "BUD", "OTH", "VOL SMASH", "VOL HOCKEY", "VOL STRANGE", "DERN ERREUR", "EXIT > JEU"};
  const uint8_t COUNT = sizeof(names) / sizeof(names[0]);
  uint8_t selection = 0; bool editing = false; long before = 0;
  bool serviceReleased = !modeBtn();
  uint32_t lastDraw = 0;
  svcInputBegin();
  Serial.println(F("CFG : codeur J1 = choisir, bouton J1 = editer puis valider, service = retour (annule en edition). HELP par USB."));
  while (true) {
    ledPump(); controlsTick(); serialTick(); remoteTick();
    long values[] = {settings.sensitivity[0], settings.sensitivity[1], settings.reverse[0], settings.reverse[1],
      settings.matrixBrightness, settings.stripBrightness, settings.speed, settings.acceleration,
      (long)settings.jerk, settings.ledBudgetMa, settings.otherLoadsMa, settings.volume[0], settings.volume[1], settings.volume[2], 0, 0};   // ERR, EXIT
    const bool isVolume = selection >= 11 && selection <= 13;
    const bool isError = selection == 14;
    const bool isExit = selection == 15;
    volumePreviewGame = isVolume ? uint8_t(selection - 11) : 255;   // l'ESP32 joue au volume du jeu regle
    if (!modeBtn()) serviceReleased = true;
    if (serviceReleased && modeBtn()) {
      while (modeBtn()) { ledPump(); remoteTick(); delay(1); }
      serviceReleased = false;
      if (editing) { settingValue(names[selection], before); editing = false; lastDraw = 0; beep(500, 80); Serial.println(F("ANNULE")); continue; }
      volumePreviewGame = 255;
      return false;
    }
    const int8_t turn = svcEncPoll();
    const bool ok = svcOkPoll();
    if (!editing) {
      if (turn) { selection = uint8_t((selection + COUNT + turn) % COUNT); lastDraw = 0; beep(1000, 25); }
      if (ok && isExit) {                                 // EXIT : sauvegarde et retour au jeu
        service_store::save(settings.volume); beep(1800, 200); volumePreviewGame = 255;
        Serial.println(F("CFG : sauvegarde, retour au jeu."));
        return true;
      }
      if (ok && isError) {                                // DERN ERREUR : bouton J1 = effacer
        faultStore(""); beep(1400, 80); lastDraw = 0; Serial.println(F("CFG : derniere erreur effacee."));
      } else if (ok) { editing = true; before = values[selection]; lastDraw = 0; beep(1400, 40); }
      if (button2Edge && !isExit && !isError) {                                  // ancien fonctionnement : valeur suivante en boucle
        long v = settingStep(selection, values[selection], 1);
        if (v == values[selection] && selection != 2 && selection != 3) v = settingStep(selection, -1000000000L, 1);
        settingValue(names[selection], v); lastDraw = 0;
        if (isVolume) service_store::save(settings.volume);
        Serial.print(names[selection]); Serial.print('='); Serial.println(v);
      }
    } else {
      if (turn) {
        const long v = settingStep(selection, values[selection], turn);
        if (settingValue(names[selection], v) && isVolume) beep(880, 150);   // on entend le nouveau volume
        lastDraw = 0;
      }
      if (ok) {
        editing = false; lastDraw = 0;
        if (isVolume) service_store::save(settings.volume);
        beep(1800, 120);
        long now[] = {settings.sensitivity[0], settings.sensitivity[1], settings.reverse[0], settings.reverse[1],
          settings.matrixBrightness, settings.stripBrightness, settings.speed, settings.acceleration,
          (long)settings.jerk, settings.ledBudgetMa, settings.otherLoadsMa, settings.volume[0], settings.volume[1], settings.volume[2], 0, 0};   // ERR, EXIT
        Serial.print(names[selection]); Serial.print('='); Serial.print(now[selection]);
        Serial.println(isVolume ? F(" (sauvegarde)") : F(""));
      }
    }
    const uint16_t period = editing ? 300 : 650;
    if (!lastDraw || millis() - lastDraw >= period) {
      lastDraw = millis();
      char text[16];
      long shown[] = {settings.sensitivity[0], settings.sensitivity[1], settings.reverse[0], settings.reverse[1],
        settings.matrixBrightness, settings.stripBrightness, settings.speed, settings.acceleration,
        (long)settings.jerk, settings.ledBudgetMa, settings.otherLoadsMa, settings.volume[0], settings.volume[1], settings.volume[2], 0, 0};   // ERR, EXIT
      if (isExit) snprintf(text, sizeof(text), "J1=OK");
      else if (isError) snprintf(text, sizeof(text), "%s", lastErrorText[0] ? lastErrorText : "AUCUNE");
      else if (selection == 8) snprintf(text, sizeof(text), "%ldK", shown[selection] / 1000);
      else snprintf(text, sizeof(text), "%ld", shown[selection]);
      if (editing) dispPrint((millis() / 300) % 2 == 0 ? text : " ");
      else dispPrint((millis() / 650) % 2 == 0 ? labels[selection] : text);
    }
    delay(1);
  }
}

static void diagnosticsTick() {
  static uint32_t last = 0;
  if (millis() - last < 500) return;
  last = millis();
  const uint8_t page = (millis() / 1000) % 10;
  const uint8_t player = page >= 3 && page <= 5 ? 1 : 0;
  const uint8_t a = player ? J2_ENC_A : J1_ENC_A, b = player ? J2_ENC_B : J1_ENC_B;
  char text[8];
  switch (page) {
    case 0: case 3: snprintf(text, sizeof(text), "J%d%c", player + 1, encoderDirection[player] < 0 ? 'R' : encoderDirection[player] > 0 ? 'F' : ' '); break;
    case 1: case 4: snprintf(text, sizeof(text), "A%dB%d", digitalRead(a), digitalRead(b)); break;
    case 2: case 5: snprintf(text, sizeof(text), "%ld", (long)((int32_t)encoderCount[player] % 10000)); break;
    case 6: snprintf(text, sizeof(text), "B1 %d", digitalRead(BTN_1P_PIN) == LOW); break;
    case 7: snprintf(text, sizeof(text), "B2 %d", digitalRead(BTN_2P_PIN) == LOW); break;
    case 8: snprintf(text, sizeof(text), "S %d", modeBtn()); break;
    default: snprintf(text, sizeof(text), "%d%d%d%d", driverOK[0], driverOK[1], driverOK[2], driverOK[3]); break;
  }
  dispPrint(text);
  if ((millis() / 500) % 2 == 0) {
    printStatus();
    Serial.print(F("BTN 1P/2P/SERV=")); Serial.print(digitalRead(BTN_1P_PIN) == LOW);
    Serial.print(digitalRead(BTN_2P_PIN) == LOW); Serial.println(modeBtn());
  }
}

// Essai des bandeaux depuis le Studio (commande LEDTEST, mode service LED) : 0 = les 4, 1..4 = un seul.
static void ledTestPaint() {
#if ENABLE_LEDS
  const uint16_t ends[4] = {LED_SEC1, LED_SEC1 + LED_SEC2, LED_SEC1 + LED_SEC2 + LED_SEC3, NUM_STRIP_LEDS};
  strip.setBrightness(ledTestBrightness());
  const uint32_t col = ledTestColor;
  uint8_t sec = 1;
  for (uint16_t i = 0; i < NUM_STRIP_LEDS; ++i) { while (sec < 4 && i >= ends[sec - 1]) ++sec;
    const bool on = ledTestSection == 0 || ledTestSection == sec;
    uint32_t c = col;
    strip.setPixelColor(i, on ? c : 0); }
  ledShow(strip);
#endif
}
// Effets reels du jeu rejoues (commande LEDGAME) : meme rendu que pendant une partie, avec les couleurs
// compilees depuis le Studio. scene : 0 fond, 1 frappe J1, 2 frappe J2, 3 rebond mur, 4 point J1, 5 point J2, 6 victoire,
// 7 rebond en boucle (toutes les 600 ms : mur, raquette J1, mur, raquette J2 ; jeu en PAUSE, moteurs a l'arret).
// Point d'impact des essais LED : centre exact du bandeau teste (bandeau 1..4 choisi dans le Studio),
// sinon milieu du cote touche (largeur pour une raquette, longueur pour un mur), pour une onde symetrique.
static int ledTestOrigin(uint8_t kind, uint8_t step) {
  const uint16_t n[4] = {LED_SEC1, LED_SEC2, LED_SEC3, LED_SEC4};
  if (ledTestSection >= 1 && ledTestSection <= 4) {
    int base = 0; for (int b = 0; b < ledTestSection - 1; ++b) base += n[b];
    return base + (int(n[ledTestSection - 1]) - 1) / 2;
  }
  const uint8_t side = kind == 1 ? 0 : kind == 2 ? 2 : ((step & 1) ? 3 : 1);   // J1, J2, mur A / mur B en alternance
  const int o = ledAt(side, 0.5f);
  return o >= 0 ? o : (kind == 1 ? 0 : kind == 2 ? int(NUM_STRIP_LEDS) - 1 : int(NUM_STRIP_LEDS) / 2);
}
static void ledGamePaint() {
#if ENABLE_LEDS
  const uint32_t now = millis(), age = now - ledGameStart;
  smash_link::State s; s.app = 0; s.phase = smash_link::RUN; s.menu = makers::PLAYING; s.game = s.selectedGame = ledGameGame;
  s.flags = smash_link::REFERENCED; s.server = 1;
  smash_display::Scene sc = smash_display::SCORE; uint32_t a = age;
  if (ledGameScene >= 1 && ledGameScene <= 3 && uint32_t(now - ledGameTrig) >= 1200) {   // une frappe / un rebond toutes les 1,2 s
    ledGameTrig = now; static uint8_t wallStep = 0;
    const int origin = ledTestOrigin(uint8_t(ledGameScene), ++wallStep);
    smash_lights::noteHit(uint8_t(ledGameScene), origin, now);
  }
  if (ledGameScene == 7 && uint32_t(now - ledGameTrig) >= 600) {
    ledGameTrig = now; static uint8_t loopStep = 0; const uint8_t st = loopStep++ & 3;
    const uint8_t kind = (st & 1) == 0 ? 3 : (st == 1 ? 1 : 2);
    const int origin = ledTestOrigin(kind, uint8_t(st >> 1));
    smash_lights::noteHit(kind, origin, now);
  }
  if (ledGameScene == 4) { sc = smash_display::POINT1; a = age % 2000; }
  else if (ledGameScene == 5) { sc = smash_display::POINT2; a = age % 2000; }
  else if (ledGameScene == 6) { sc = smash_display::CHAMPION1; a = age % 3600; }
  static smash_lights::RGB px[NUM_STRIP_LEDS];
  smash_lights::render(s, sc, a, now, px);
  const uint16_t ends[4] = {LED_SEC1, LED_SEC1 + LED_SEC2, LED_SEC1 + LED_SEC2 + LED_SEC3, NUM_STRIP_LEDS};
  uint8_t sec = 1; strip.setBrightness(ledTestBrightness());
  for (uint16_t i = 0; i < NUM_STRIP_LEDS; ++i) { while (sec < 4 && i >= ends[sec - 1]) ++sec;
    const bool on = ledTestSection == 0 || ledTestSection == sec;
    strip.setPixelColor(i, on ? px[i].r : 0, on ? px[i].g : 0, on ? px[i].b : 0); }
  ledShow(strip);
#endif
}
static void ledTestRun() {   // essai Studio en cours (25 images/s si effet anime)
  static uint32_t last = 0;
  if (millis() - last < ((ledGameScene >= 0) ? 40u : 500u)) return;
  last = millis(); if (ledGameScene >= 0) ledGamePaint(); else ledTestPaint();
}
static void lightsTestTick() {
  static uint32_t last = 0;
  if (ledTestSection >= 0) { ledTestRun(); return; }
  if (millis() - last < 700) return;
  last = millis();
  static uint8_t phase = 0;
  const uint32_t colors[] = {0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF, 0};
#if ENABLE_DISPLAY
  mxRainbow = false; scrolling = false; flashUntil = 0;
  if(!thermalOwnsDisplay)for (uint16_t i = 0; i < MATRIX_W * MATRIX_H; ++i) matrix.setPixelColor(i, colors[phase]);
  ledShow(matrix);
#endif
#if ENABLE_LEDS
  for (uint16_t i = 0; i < NUM_STRIP_LEDS; ++i) strip.setPixelColor(i, colors[phase]);
  ledShow(strip);
#endif
  Serial.print(F("LED phase=")); Serial.println(phase);
  phase = (phase + 1) % 5;
}

