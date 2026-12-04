#pragma once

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
  if ((strcmp(name, "S1") == 0 || strcmp(name, "S2") == 0) && value >= 1 && value <= 24)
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
  else if ((!strcmp(name,"SGX") || !strcmp(name,"SGY") || !strcmp(name,"SGZ") || !strcmp(name,"SGE")) && value>=1 && value<=255) {
    const unsigned axis = name[2]=='X'?0:name[2]=='Y'?1:name[2]=='Z'?2:3;
    sgThresholds[axis]=value;
    calibrationLoaded=true;referenceValid=false;awaitingArm=true; // Fixed profile stays configured; find MIN again.
  }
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
static void executeCommand(char *line) {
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
    if (strcmp(line, "PAUSE") && strcmp(line, "STOP")) {
      motionUsbNotice("PAUSE avant cette commande.\r\n"); return;
    }
  }
  if (!strcmp(line, "HELP")) {
    Serial.println(F("HELP STATUS PAUSE RESUME STOP ZERO ARM HOME CALIBRATE"));
    Serial.println(F("MODE: jeu puis joueurs ; J1/J2: valider ; apres match MODE revient au choix du jeu."));
    Serial.println(F("SET S1|S2 1..24 ; I1|I2 0..1 ; MB 1..100 ; SB 1..150"));
    Serial.println(F("SET VEL 100..30000 ; ACC 500..24000 ; JRK 50000..3200000 ; BUD 3000..12000 ; OTH 0..5000"));
    Serial.println(F("SET SGX|SGY|SGZ|SGE 1..255 : sensibilite avant CALIBRATE."));
    Serial.println(F("HOME : X/E0 MIN ensemble puis MAX logiciel ; Y/Z MIN ensemble puis centrage X/Y/Z/E0 simultane a10000 pas/s. Y=663.7375 mm, centre 331.8625 ; X/Z/E0=550 mm, centre 275."));
    Serial.println(F("Profil mecanique fixe. Reglages USB en RAM. ZERO retire : utiliser HOME."));
    return;
  }
  if (!strcmp(line, "STATUS")) { printStatus();Serial.print("HOME_DRV_STATUS_VALIDE=");Serial.println(calibrationFaultStatusValid); return; }
  if (!strcmp(line, "STOP")) {
    melody = nullptr; astraAudio.stop();
#if ENABLE_BUZZER
    astraAudio.stop();
#endif
    faultLatched = true; referenceValid = false; paused = true;
    stopAllDrivers(); dispPrint("STOP");
    Serial.println(F("STOP verrouille : moteurs desactives. Redemarrage puis nouveau referencement requis.")); return;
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
    paused=true;awaitingArm=true;
    const bool ok=runCalibration(full);
    paused=true;awaitingArm=ok;referenceValid=ok;
    Serial.println(ok?F("TERMINE : ARM pour activer le jeu."):F("ECHEC : controler mecanique et seuils avant redemarrage."));
    return;
  }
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
    Serial.println(settingValue(name, value) ? F("OK") : F("VALEUR INVALIDE")); return;
  }
  Serial.println(F("COMMANDE INVALIDE : HELP"));
}

static void serialTick() {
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

static void settingsMenu() {
  const char *names[] = {"S1", "S2", "I1", "I2", "MB", "SB", "VEL", "ACC", "JRK", "BUD", "OTH"};
  uint8_t selection = 0;
  bool serviceReleased = !modeBtn();
  uint32_t lastDraw = 0;
  Serial.println(F("CFG : 1P=parametre suivant, 2P=valeur suivante, service=retour au menu. HELP par USB."));
  while (true) {
    ledPump(); controlsTick(); serialTick();remoteTick();
    if (!modeBtn()) serviceReleased = true;
    if (serviceReleased && modeBtn()) { while (modeBtn()) { ledPump();remoteTick();delay(1); } return; }
    if (button1Edge) { selection = (selection + 1) % 11; lastDraw = 0; }
    long values[] = {settings.sensitivity[0], settings.sensitivity[1], settings.reverse[0], settings.reverse[1],
      settings.matrixBrightness, settings.stripBrightness, settings.speed, settings.acceleration,
      (long)settings.jerk, settings.ledBudgetMa, settings.otherLoadsMa};
    if (button2Edge) {
      long value = values[selection];
      if (selection < 2) value = value >= 24 ? 1 : value + 1;
      else if (selection < 4) value = !value;
      else if (selection == 4) value = value >= 100 ? 10 : value + 10;
      else if (selection == 5) value = value >= 150 ? 10 : value + 10;
      else if (selection == 6) value = value >= Mechanical::MAX_SPEED ? 500 : value + 500;
      else if (selection == 7) value = value >= Mechanical::ACCELERATION ? 1000 : value + 1000;
      else if (selection == 8) value = value >= 2000000 ? 100000 : value + 100000;
      else if (selection == 9) value = value >= 12000 ? settings.otherLoadsMa + 1000 : value + 1000;
      else value = value >= 5000 ? 0 : value + 500;
      settingValue(names[selection], value); lastDraw = 0;
      Serial.print(names[selection]); Serial.print('='); Serial.println(value);
    }
    if (!lastDraw || millis() - lastDraw >= 650) {
      lastDraw = millis();
      if ((millis() / 650) % 2 == 0) dispPrint(names[selection]);
      else { char text[8]; if (selection == 8) snprintf(text, sizeof(text), "%ldK", values[selection]/1000);
        else snprintf(text, sizeof(text), "%ld", values[selection]); dispPrint(text); }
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

static void lightsTestTick() {
  static uint32_t last = 0;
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

