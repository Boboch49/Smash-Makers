#pragma once


static Motion::CoordinatedReturn ballReturn;
static bool fastReturnTargetValid=false;
static int32_t fastReturnTargetX=0,fastReturnTargetZ=0;
static uint32_t motionLastUs = 0, motionMaximumGapUs = 0;
static uint32_t motionPreviousCounts[4] = {};
static float rawPreviousTarget[2] = {}, encoderSpeed[2] = {};
static bool motionEncoderMode = false;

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
  encoderSpeed[0] = encoderSpeed[1] = 0;
  ballReturn.initialized = false;fastReturnTargetValid=false;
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
    rawPreviousTarget[0] = encTestTarget[0]; rawPreviousTarget[1] = encTestTarget[1];
  } else {
    if (!referenceValid || !allDriversReadyForMotion()) return;
    mask = 15;
    rawPreviousTarget[0] = targetPosJ1; rawPreviousTarget[1] = targetPosJ2;
    ballRepositioning = true;
  }
  for (int i = 0; i < 4; ++i) { followers[i].reset(); motionPreviousCounts[i] = 0; }
  encoderSpeed[0] = encoderSpeed[1] = 0; ballReturn.initialized = false;
  motionLastUs = micros();
  stepEngine.begin(position, low, high, mask);
}

static void motionPollFault() {
  if ((stepEngine.stopRequested||stepEngine.segmentFault) && !faultLatched) {
    faultLatched = true; paused = true; referenceValid = false;
    stopAllDrivers(); dispPrint("STOP");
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
    const float rawRate = Motion::clamp((target[axis] - rawPreviousTarget[player]) / dt, -4*maximum, 4*maximum);
    rawPreviousTarget[player] = target[axis];
    encoderSpeed[player] += (rawRate - encoderSpeed[player]) * dt / (0.012f + dt);
    feedforward[axis] = Motion::clamp(encoderSpeed[player], -maximum, maximum);
    // Bot targets are predicted positions, not encoder velocity commands.
    // Differentiating them injects large alternating kicks at each prediction.
    if(!encoderMode&&aiControls(currentMode,player+1)){encoderSpeed[player]=0;feedforward[axis]=0;}
  }
  if (!encoderMode) {
    const float goalX = Mechanical::ballPosition(ballX,TABLE_WIDTH,BALL_RANGE_X_STEPS);
    const float goalY = Mechanical::ballPosition(ballY,TABLE_HEIGHT,BALL_RANGE_Y_STEPS);
    const bool directServeReturn=ballRepositioning&&waitingServe&&paddleServeAttached;
    if(directServeReturn){
      stepEngine.stopServeFollow();ballReturn.initialized=false;
      const int32_t gx=int32_t(lroundf(goalX)),gz=int32_t(lroundf(goalY));
      const bool changed=!fastReturnTargetValid||gx!=fastReturnTargetX||gz!=fastReturnTargetZ;
      if(changed){stepEngine.cancelSegment();fastReturnTargetX=gx;fastReturnTargetZ=gz;fastReturnTargetValid=true;}
      const bool arrived=currentBallXSteps==gx&&currentBallYSteps==gz;
      if(!stepEngine.segmentBusy()&&arrived){
        stepEngine.cancelSegment();ballRepositioning=false;fastReturnTargetValid=false;lastBallUpdate=millis();
        followers[1].reset();followers[2].reset();
      }else if(!stepEngine.segmentBusy()){
        if(!stepEngine.startSegment(gx,gz,SafePlay::trajectoryStepsPerSecond,settings.acceleration)){
          faultLatched=true;paused=true;referenceValid=false;stopAllDrivers();return;
        }
      }
      target[1]=goalX;target[2]=goalY;feedforward[1]=feedforward[2]=0;
    }else if (ballRepositioning) {
      fastReturnTargetValid=false;
      stepEngine.stopServeFollow();stepEngine.cancelSegment();
      if (!ballReturn.initialized)
        ballReturn.begin(currentBallXSteps, currentBallYSteps, goalX, goalY,
          fminf(waitingServe&&paddleServeAttached?10000.f:settings.speed * 0.8f,SafePlay::maxSpeedMm*80), settings.acceleration * 0.8f, settings.jerk * 0.8f);
      float point[2], speed[2]; ballReturn.advance(dt, point, speed);
      target[1] = point[0]; target[2] = point[1]; feedforward[1] = speed[0]; feedforward[2] = speed[1];
      if (ballReturn.finished() && fabsf(goalX-currentBallXSteps) <= 2 && fabsf(goalY-currentBallYSteps) <= 2 &&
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
  for (int axis = 0; axis < 4; ++axis) {
    if (encoderMode && axis != 0 && axis != 3) continue;
    if(!encoderMode&&(stepEngine.segmentMode||stepEngine.serveFollowMode)&&(axis==1||axis==2)){rate[axis]=0;followers[axis].reset();continue;}
    const float high = axis == 1 ? BALL_RANGE_X_STEPS-SafePlay::xInset()*80 : axis == 2 ? BALL_RANGE_Y_STEPS-SafePlay::yInset()*80 :
      encoderMode ? ENC_TEST_RANGE : paddleMaximum(axis == 3 ? 2 : 1);
    float low=encoderMode?-ENC_TEST_RANGE:axis==1?SafePlay::xInset()*80:axis==2?SafePlay::yInset()*80:MIN_LIMIT;
    float remaining=dt;float startFeedforward=followers[axis].feedforwardInitialized?followers[axis].previousFeedforward:0;
    while(remaining>0.000001f){float part=fminf(.004f,remaining);remaining-=part;
    if(!encoderMode&&(axis==1||axis==2))rate[axis]=followers[axis].updateCoordinated(positions[axis],target[axis],startFeedforward+(feedforward[axis]-startFeedforward)*(dt-remaining)/dt,part,
      fminf(maximum,SafePlay::maxSpeedMm*80),settings.acceleration,settings.jerk,low,high);
    else rate[axis] = followers[axis].update(positions[axis], target[axis], feedforward[axis], part,
      ((!encoderMode&&(axis==0||axis==3))?SafePlay::paddleSpeedSteps:fminf(fminf(maximum,Mechanical::AXIS_MAX_SPEED[axis]),(!encoderMode&&(axis==1||axis==2))?SafePlay::maxSpeedMm*80:maximum)), settings.acceleration, settings.jerk, low, high);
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
  if(!encoderMode&&stepEngine.segmentMode)stepEngine.advanceSegment(dt);
  stepEngine.publish(rate);
}

