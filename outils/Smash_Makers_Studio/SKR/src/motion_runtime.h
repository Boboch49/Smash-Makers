#pragma once


static Motion::CoordinatedReturn ballReturn;
static uint32_t motionLastUs = 0, motionMaximumGapUs = 0;
static uint32_t motionPreviousCounts[4] = {};
// Pilotage raquette direct (sans filtre ni feedforward) : voir motion_profile.h Tracker::update().
static bool motionEncoderMode = false;
// Trace de diagnostic : affiche en direct (port serie, pendant le jeu, pas besoin de pause) la
// cible/position/vitesse de J1, J2 et de la balle. Active/desactive avec TRACE 1 / TRACE 0.
bool traceMotion = false;
static uint32_t lastTraceUs = 0;

static void motionSyncPositions() {
  if (!stepEngine.begun) return;
  int32_t positions[4]; uint32_t counts[4];
  stepEngine.snapshot(positions, counts);
  if (motionEncoderMode) {
    encTestPosition[0] = positions[0]; encTestPosition[1] = positions[3];
  } else {
    currentPosJ1 = positions[0]; currentBallXSteps = positions[1];
    currentBallYSteps = positions[2]; currentPosJ2 = positions[3];
  }
  for (int i = 0; i < 4; ++i) {
    stepCount[i] += counts[i] - motionPreviousCounts[i]; motionPreviousCounts[i] = counts[i];
  }
}

static void motionStopAndSync() {
  if (stepEngine.begun) { stepEngine.halt(); motionSyncPositions(); }
  for (auto &f : followers) f.reset();
  ballReturn.initialized = false;
}

static void motionStartFromCurrent() {
  motionEncoderMode = appMode == APP_ENCODER;
  int32_t position[4] = {(int32_t)currentPosJ1, (int32_t)currentBallXSteps,
    (int32_t)currentBallYSteps, (int32_t)currentPosJ2};
  int32_t low[4] = {MIN_LIMIT, int32_t(SafePlay::xInset()*80), int32_t(SafePlay::yInset()*80), MIN_LIMIT};
  int32_t high[4] = {paddleMaximum(1), BALL_RANGE_X_STEPS-int32_t(SafePlay::xInset()*80), BALL_RANGE_Y_STEPS-int32_t(SafePlay::yInset()*80), paddleMaximum(2)};
  uint8_t mask = 0;
  if (motionEncoderMode) {
    position[0] = encTestPosition[0]; position[3] = encTestPosition[1];
    low[0] = low[3] = -ENC_TEST_RANGE; high[0] = high[3] = ENC_TEST_RANGE;
    if (driverOK[0]) mask |= 1; if (driverOK[3]) mask |= 8;
  } else {
    if (!referenceValid || !allDriversReadyForMotion()) return;
    mask = 15;
    ballRepositioning = true;
  }
  for (int i = 0; i < 4; ++i) { followers[i].reset(); motionPreviousCounts[i] = 0; }
  ballReturn.initialized = false;
  motionLastUs = micros();
  stepEngine.begin(position, low, high, mask);
}

static void motionPollFault() {
  if ((stepEngine.stopRequested||stepEngine.segmentFault) && !faultLatched) {
    faultLatched = true; paused = true; referenceValid = false;
    stopAllDrivers(); setFaultText(stepEngine.stopRequested ? "STOP BOUTON" : "HORS LIMITES", 9);
    if (serialReady) Serial.println(stepEngine.stopRequested?F("ARRET STOP PHYSIQUE PC2 - moteurs desactives."):F("ARRET : trajet hors limites ou axe desactive. Referencer apres controle."));
  }
}

static void motionControlTick(bool encoderMode) {
  if (!stepEngine.begun || faultLatched || paused) return;
  motionPollFault(); if (faultLatched) return;
  const uint32_t now = micros(), elapsed = now - motionLastUs;
  if (elapsed < 1000) return;
  motionMaximumGapUs = elapsed > motionMaximumGapUs ? elapsed : motionMaximumGapUs;
  motionLastUs = now;
  const float dt = fminf(0.020f, elapsed * 0.000001f);
  motionSyncPositions();
  float target[4] = {}, feedforward[4] = {}, rate[4] = {};
  target[0] = encoderMode ? encTestTarget[0] : targetPosJ1;
  target[3] = encoderMode ? encTestTarget[1] : targetPosJ2;
  const float maximum = fminf(settings.speed, Mechanical::MAX_SPEED);
  for (int player = 0; player < 2; ++player) {
    const int axis = player ? 3 : 0;
    // Pilotage direct : la raquette vise la position brute du codeur (ou de l'IA) telle quelle,
    // sans vitesse anticipee - l'asservissement (Tracker::update) va a pleine vitesse vers la
    // cible et s'arrete net en arrivant, comme un entrainement encodeur->moteur direct.
    feedforward[axis] = 0;
  }
  if (!encoderMode) {
    float goalX = Mechanical::ballPosition(ballX,TABLE_WIDTH,BALL_RANGE_X_STEPS);
    float goalY = Mechanical::ballPosition(ballY,TABLE_HEIGHT,BALL_RANGE_Y_STEPS);
    // Balle derriere une ligne de frappe (sortie apres un point) : elle ressort d'abord tout droit en Y devant
    // la ligne, Z immobile, et seulement ensuite rejoint sa place. Un trajet en diagonale passerait dans le
    // flanc de la raquette.
    {
      static bool wasBehind=false;
      const float lineLow=float(SafePlay::reboundInsetSteps(1)),lineHigh=float(BALL_RANGE_X_STEPS-SafePlay::reboundInsetSteps(2));
      const bool behind=ballRepositioning&&(currentBallXSteps<lineLow-40||currentBallXSteps>lineHigh+40);
      if(behind){goalX=currentBallXSteps<lineLow?lineLow+160.f:lineHigh-160.f;goalY=float(currentBallYSteps);}
      if(behind!=wasBehind)ballReturn.initialized=false;   // nouveau trajet a chaque changement d'etape
      wasBehind=behind;
    }
    const bool directServeReturn=ballRepositioning&&waitingServe&&paddleServeAttached;
    const bool ballResting=ballRestUntil&&int32_t(millis()-ballRestUntil)<0;
    if(!ballResting)ballRestUntil=0;
    if(directServeReturn&&ballResting){
      // Effet de point : la balle reste ou elle s'est arretee (fond du terrain), puis repart vers le service.
      stepEngine.stopServeFollow();stepEngine.cancelSegment();ballReturn.initialized=false;
      target[1]=float(currentBallXSteps);target[2]=float(currentBallYSteps);feedforward[1]=feedforward[2]=0;
    }else if(directServeReturn){
      // Avant : segment point-a-point (vitesse nulle au depart), annule et relance des que la
      // raquette (donc goalX/goalY) bougeait de plus d'un pas - vibrations/va-et-vient en continu
      // des que la raquette est en mouvement, puisque ca arrive a chaque tick. Desormais la balle
      // suit la raquette via le MEME asservissement continu (followers[1]/[2].updateCoordinated,
      // plus bas) que pour le suivi en jeu normal : la cible peut bouger en continu sans jamais
      // couper/relancer un segment ni remettre la vitesse a zero.
      stepEngine.stopServeFollow();stepEngine.cancelSegment();ballReturn.initialized=false;
      const float edgeX=SafePlay::xInset()*80,edgeY=SafePlay::yInset()*80;
      target[1]=Motion::clamp(goalX,edgeX,float(BALL_RANGE_X_STEPS)-edgeX);
      target[2]=Motion::clamp(goalY,edgeY,float(BALL_RANGE_Y_STEPS)-edgeY);
      feedforward[1]=feedforward[2]=0;
      // Balle arrivee devant la raquette et immobile : fin du repositionnement, sinon
      // ballRepositioning restait vrai pour toujours et le bouton de service etait ignore.
      // Arrivee stricte (2 pas, quasi immobile) OU arrivee "proche" (40 pas = 0,5 mm) tenue 600 ms : avec
      // les blocages de boucle observes apres un point, la balle tremblait autour de sa cible sans jamais
      // remplir la condition stricte -> ballRepositioning restait vrai et le service etait refuse.
      static uint32_t nearSince=0;
      const bool strict=fabsf(target[1]-currentBallXSteps)<=2&&fabsf(target[2]-currentBallYSteps)<=2&&
         fabsf(followers[1].velocity)<10&&fabsf(followers[2].velocity)<10;
      const bool near=fabsf(target[1]-currentBallXSteps)<=40&&fabsf(target[2]-currentBallYSteps)<=40;
      const uint32_t nowMs=millis();
      if(!near)nearSince=0;else if(!nearSince)nearSince=nowMs|1;
      if(strict||(nearSince&&nowMs-nearSince>=600)){
        ballRepositioning=false;lastBallUpdate=nowMs;nearSince=0;
      }
    }else if (ballRepositioning) {
      stepEngine.stopServeFollow();stepEngine.cancelSegment();
      // Balle encore en train de freiner (arret doux du moteur de pas) : le retour au centre partira de sa
      // position d'arret, pas d'une position qui change encore.
      if (stepEngine.ballActive()) ballReturn.initialized = false;
      else if (!ballReturn.initialized)
        ballReturn.begin(currentBallXSteps, currentBallYSteps, goalX, goalY,
          float(BALL_RETURN_SPEED)*.8f, float(BALL_RETURN_ACCEL)*.5f, float(BALL_RETURN_JERK)*.5f);
      float point[2] = {float(currentBallXSteps), float(currentBallYSteps)}, speed[2] = {0, 0};
      if (ballReturn.initialized) ballReturn.advance(dt, point, speed);
      target[1] = point[0]; target[2] = point[1]; feedforward[1] = speed[0]; feedforward[2] = speed[1];
      if (ballReturn.initialized && ballReturn.finished() && fabsf(goalX-currentBallXSteps) <= 2 && fabsf(goalY-currentBallYSteps) <= 2 &&
          fabsf(followers[1].velocity) < 10 && fabsf(followers[2].velocity) < 10) {
        ballRepositioning = false; lastBallUpdate = millis(); ballReturn.initialized = false;
      }
    } else {
      target[1] = goalX; target[2] = goalY;
      feedforward[1] = ballActualVelocityX; feedforward[2] = ballActualVelocityY;
    }
  }
  const float positions[4] = {encoderMode ? (float)encTestPosition[0] : (float)currentPosJ1,
    (float)currentBallXSteps, (float)currentBallYSteps, encoderMode ? (float)encTestPosition[1] : (float)currentPosJ2};
  // Au service, la balle (axe Z, pont) suit la raquette pas a pas : la raquette qui porte la balle est
  // limitee a la vitesse validee de Z, sinon Z serait entraine bien au-dela (raquettes jusqu'a 50000 pas/s).
  for (int axis = 0; axis < 4; ++axis) {
    if (encoderMode && axis != 0 && axis != 3) continue;
    if(!encoderMode&&(stepEngine.ballActive()||stepEngine.serveFollowMode)&&(axis==1||axis==2)){rate[axis]=0;followers[axis].reset();continue;}
    // Arret net des raquettes au point marque : freinage direct jusqu'a vitesse nulle, puis la raquette reste
    // ou elle s'est arretee (cible = position) et l'asservissement normal reprend.
    if(!encoderMode&&(axis==0||axis==3)&&paddleHardStop[axis==3?1:0]){
      const float v=Motion::approach(followers[axis].velocity,0.f,float(PADDLE_STOP_ACCEL)*dt);
      followers[axis].velocity=v;followers[axis].acceleration=0;rate[axis]=v;
      if(v==0.f){noInterrupts();if(axis==0)targetPosJ1=currentPosJ1;else targetPosJ2=currentPosJ2;paddleHardStop[axis==3?1:0]=false;interrupts();followers[axis].reset();}
      continue;
    }
    const float high = axis == 1 ? BALL_RANGE_X_STEPS-SafePlay::xInset()*80 : axis == 2 ? BALL_RANGE_Y_STEPS-SafePlay::yInset()*80 :
      encoderMode ? ENC_TEST_RANGE : paddleMaximum(axis == 3 ? 2 : 1);
    float low=encoderMode?-ENC_TEST_RANGE:axis==1?SafePlay::xInset()*80:axis==2?SafePlay::yInset()*80:MIN_LIMIT;
    float remaining=dt;float startFeedforward=followers[axis].feedforwardInitialized?followers[axis].previousFeedforward:0;
    while(remaining>0.000001f){float part=fminf(.004f,remaining);remaining-=part;
    if(!encoderMode&&(axis==1||axis==2))rate[axis]=followers[axis].updateCoordinated(positions[axis],target[axis],startFeedforward+(feedforward[axis]-startFeedforward)*(dt-remaining)/dt,part,
      ballRepositioning?float(BALL_RETURN_SPEED):fminf(maximum,SafePlay::maxSpeedMm*80),
      ballRepositioning?float(BALL_RETURN_ACCEL):float(settings.acceleration),ballRepositioning?float(BALL_RETURN_JERK):float(settings.jerk),low,high,
      ballRepositioning?25.f:4.f,ballRepositioning?100.f:16.f,ballRepositioning?.5f:1.f);
    else rate[axis] = followers[axis].update(positions[axis], target[axis], feedforward[axis], part,
      ((!encoderMode&&(axis==0||axis==3))?((stepEngine.serveFollowMode&&axis==stepEngine.serveOwner)?fminf(SafePlay::paddleSpeedSteps,float(Mechanical::AXIS_MAX_SPEED[2])):SafePlay::paddleSpeedSteps):fminf(fminf(maximum,Mechanical::AXIS_MAX_SPEED[axis]),(!encoderMode&&(axis==1||axis==2))?SafePlay::maxSpeedMm*80:maximum)),
      // Raquettes : acceleration propre (PADDLE_ACCEL, 0,75 m/s2 validee) au lieu de celle de la balle (0,3 m/s2).
      (!encoderMode&&(axis==0||axis==3))?float(PADDLE_ACCEL):float(settings.acceleration),
      (!encoderMode&&(axis==0||axis==3))?float(PADDLE_JERK):float(settings.jerk), low, high,
      (!encoderMode&&(axis==0||axis==3))?float(PADDLE_GAIN_X10)*.1f:6.0f);
    }
  }
  if(!encoderMode){
    float norm=sqrtf(rate[1]*rate[1]+rate[2]*rate[2]);
    if(norm>SafePlay::trajectoryStepsPerSecond){float scale=SafePlay::trajectoryStepsPerSecond/norm;
      rate[1]*=scale;rate[2]*=scale;
      followers[1].velocity=rate[1];followers[2].velocity=rate[2];
      followers[1].acceleration*=scale;followers[2].acceleration*=scale;
    }
  }
  // Les vitesses partent aux moteurs AVANT la trace : une ligne USB ne doit jamais retarder les moteurs.
  stepEngine.publish(rate);
  // Trace compacte (< 128 octets = taille du tampon USB), ecrite d'un seul bloc et seulement si elle
  // tient entierement dans le tampon. Avant : ~230 caracteres en 19 Serial.print -> la carte attendait
  // le PC (blocages de 200 a 600 ms), les moteurs gardaient leur ancienne vitesse et le lien afficheur
  // expirait (pause "SYNC PERDUE").
  // Format : TRC t=<ms> WS ATT REPO | J1 cible pos vitesse | J2 ... | BX ... | BY ...
  if(traceMotion&&now-lastTraceUs>=50000){
    lastTraceUs=now;
    char line[128];
    const int n=snprintf(line,sizeof(line),"TRC t=%lu WS%d A%d R%d J1 %ld %ld %ld J2 %ld %ld %ld BX %ld %ld %ld BY %ld %ld %ld\r\n",
      (unsigned long)(now/1000),(int)waitingServe,(int)paddleServeAttached,(int)ballRepositioning,
      lroundf(target[0]),lroundf(positions[0]),lroundf(rate[0]),lroundf(target[3]),lroundf(positions[3]),lroundf(rate[3]),
      lroundf(target[1]),lroundf(positions[1]),lroundf(rate[1]),lroundf(target[2]),lroundf(positions[2]),lroundf(rate[2]));
    if(n>0&&n<(int)sizeof(line)&&Serial.availableForWrite()>=n)Serial.write((const uint8_t*)line,n);
  }
}

