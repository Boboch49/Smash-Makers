#pragma once
// Etape 2 de la refonte : la SKR envoie a l'ESP32 sa telemetrie (100 Hz) et ses evenements.
// Le jeu reste entierement sur la SKR : ces trames sont seulement lues et comptees par l'ESP32 pour l'instant.
//  - TELEMETRY (0x10)  toutes les 10 ms : positions des 4 axes, vitesses balle mesurees, etat, boutons, drapeaux
//  - BALL_EVENT (0x11) aussitot : ligne atteinte, frappe, poteau, sortie, point, rebond mur, trajet refuse
//  - INPUT_EVENT (0x12) aussitot : appui / relache / appui long (1,5 s) des boutons 1P, 2P, MODE, SELECT
//  - FAULT_EVENT (0x13) aussitot : texte du defaut (le meme qu'a l'ecran, ex. ORIGINE Y) et axe
//  - HELLO (0x14) au demarrage puis toutes les 5 s (l'ESP32 peut demarrer apres la SKR) ; le defaut en cours
//    est renvoye avec lui.
// Tout part dans la file d'emission DMA (link_uart.h) : aucune attente, aucune interruption.
static uint32_t linkTelSent = 0, linkEvtSent = 0;

static bool linkSend(uint8_t type, const uint8_t *p, uint8_t n) {
  uint8_t f[smash_wire::OVERHEAD + smash_wire::MAX_PAYLOAD];
  const size_t m = smash_wire::encode(type, linkTxSeq, p, n, f);
  if (!m || !link_uart::write(f, uint16_t(m))) return false;
  ++linkTxSeq;
  return true;
}
static void linkBallEvent(uint8_t kind, uint8_t side, int32_t y, int32_t z) {
  if (!remoteReady) return;
  smash_wire::BallEvent e; e.skrMs = millis(); e.kind = kind; e.side = side; e.ballY = y; e.ballZ = z;
  e.padJ1 = int32_t(currentPosJ1); e.padJ2 = int32_t(currentPosJ2); e.rally = rallyHits;
  uint8_t b[smash_wire::BALL_EVENT_SIZE]; if (linkSend(smash_wire::BALL_EVENT, b, smash_wire::pack(e, b))) ++linkEvtSent;
}
static void linkFaultEvent(const char *text, unsigned axis) {
  if (!remoteReady) return;
  smash_wire::FaultEvent e; e.skrMs = millis(); e.axis = axis < 4 ? uint8_t(axis) : 255; strncpy(e.text, text, 15); e.text[15] = 0;
  uint8_t b[smash_wire::FAULT_EVENT_SIZE]; if (linkSend(smash_wire::FAULT_EVENT, b, smash_wire::pack(e, b))) ++linkEvtSent;
}
static void linkInputEvent(uint8_t button, uint8_t kind, uint32_t heldMs, uint32_t now) {
  smash_wire::InputEvent e; e.skrMs = now; e.button = button; e.kind = kind; e.heldMs = uint16_t(heldMs > 65535 ? 65535 : heldMs);
  uint8_t b[smash_wire::INPUT_EVENT_SIZE]; if (linkSend(smash_wire::INPUT_EVENT, b, smash_wire::pack(e, b))) ++linkEvtSent;
}
static bool linkSendHello(uint32_t now) {
  smash_wire::Hello h; h.skrMs = now;
  for (unsigned i = 0; i < 4; ++i) { h.lower[i] = stepEngine.lowerBound(i); h.upper[i] = stepEngine.upperBound(i); }
  h.paddleMm = uint16_t(PADDLE_MM); h.stripLeds = uint16_t(NUM_STRIP_LEDS);
  h.tableWidthMm = uint16_t(TABLE_WIDTH_MM + .5f); h.tableHeightMm = uint16_t(TABLE_HEIGHT_MM + .5f);
  strncpy(h.build, __DATE__, 11); h.build[11] = 0;
  linkAiGeometry(h);   // etape 4 : geometrie de l'IA (ESP32)
  h.matchTarget = uint8_t(MATCH_TARGET); h.setsToWin = uint8_t(MATCH_SETS_TO_WIN); h.hockeySeconds = uint16_t(HOCKEY_SECONDS);   // etape 5a
#ifdef SMASH_FILM
  h.filmGame = uint8_t(FILM_GAME + 1);
#endif
  uint8_t b[smash_wire::HELLO_SIZE];
  if (!linkSend(smash_wire::HELLO, b, smash_wire::pack(h, b))) return false;
  if (faultLatched && faultText[0]) linkFaultEvent(faultText, 255);   // defaut deja en cours : l'ESP32 le recoit aussi
  return true;
}
static uint8_t linkMachineState() {
  using namespace smash_wire;
  if (faultLatched) return ST_FAULT;
  if (appMode == APP_HOMING) return ST_HOMING;
  if (appMode != APP_SMASH || remoteMenu || gameMenu.service) return ST_SERVICE;
  if (!referenceValid) return ST_HOMING;
  if (paused) return ST_PAUSED;
  return gameMenu.stage == makers::PLAYING ? ST_PLAYING : ST_READY;
}
static uint8_t linkButtons() {
  using namespace smash_wire;
  return uint8_t((digitalRead(BTN_1P_PIN) == LOW ? BTN_1P : 0) | (digitalRead(BTN_2P_PIN) == LOW ? BTN_2P : 0) |
                 (digitalRead(MODE_BTN_PIN) == LOW ? BTN_MODE : 0) | (digitalRead(SELECT_MODE_PIN) == LOW ? BTN_SELECT : 0));
}
// Appelee a chaque tour de boucle par remoteTick().
// ---------------------------------------------------------------------------------------------------------
// Etape 3 : watchdog de liaison. En partie (etat JEU) seulement : si aucune trame valide n'arrive de l'ESP32
// pendant LINK_WATCHDOG_MS (150 ms, arme 200 ms apres le debut du JEU), la balle freine normalement (cancelSegment), les
// raquettes prennent leur position actuelle comme cible, puis defaut "LIEN ESP32" (ecran, flash, journal).
// Hors partie (menus, service, origine, pause) il ne coupe rien. Les trames deja arrivees sont lues avant le
// controle (remoteTick) : une boucle SKR lente ne declenche donc jamais le watchdog a tort.
#ifndef LINK_WATCHDOG_MS
#define LINK_WATCHDOG_MS 150   // silences normaux observes : ~32 ms en jeu, 85 ms juste apres l'origine
#endif
#ifndef LINK_WATCHDOG_ARM_MS
#define LINK_WATCHDOG_ARM_MS 200
#endif
static uint32_t linkWatchdogTrips = 0;
static void linkWatchdog(uint32_t now) {
  static uint32_t playingSince = 0;
  if (!linkLastRxMs || faultLatched || linkMachineState() != smash_wire::ST_PLAYING) { playingSince = 0; return; }
  if (!playingSince) playingSince = now | 1;
  if (uint32_t(now - playingSince) < LINK_WATCHDOG_ARM_MS) return;   // arme 200 ms apres l'entree effective en JEU
  const uint32_t silent = now - linkLastRxMs;
  if (silent < LINK_WATCHDOG_MS) return;
  stepEngine.stopServeFollow(); stepEngine.cancelSegment();   // 1. balle : freinage avec son acceleration normale
  freezePaddles();                                            // 2. raquettes IA et joueurs figees sur place
  astraAudio.stop();
  faultLatched = true; paused = true;                         // 3. defaut : plus aucune decision de jeu
  setFaultText("LIEN ESP32", 9);
  ++linkWatchdogTrips;
  Serial.print(F("ARRET LIEN ESP32 : aucune trame depuis ")); Serial.print(silent);
  Serial.println(F(" ms. Balle freinee, raquettes figees. Rebrancher puis redemarrer la SKR."));
}
static void linkTelemetryTick(uint32_t now) {
  using namespace smash_wire;
  linkWatchdog(now);
  link_uart::pump();
  // Boutons : fronts et appui long
  { static uint8_t prev = 0; static uint32_t downAt[4] = {}; static uint8_t longSent = 0;
    const uint8_t b = linkButtons();
    for (uint8_t i = 0; i < 4; ++i) {
      const uint8_t bit = uint8_t(1u << i);
      if ((b & bit) && !(prev & bit)) { downAt[i] = now; longSent &= uint8_t(~bit); linkInputEvent(bit, IN_PRESS, 0, now); }
      else if (!(b & bit) && (prev & bit)) linkInputEvent(bit, IN_RELEASE, now - downAt[i], now);
      else if ((b & bit) && !(longSent & bit) && uint32_t(now - downAt[i]) >= 1500) { longSent |= bit; linkInputEvent(bit, IN_LONG, now - downAt[i], now); }
    }
    prev = b; }
  // HELLO : au demarrage, puis toutes les 5 s
  { static uint32_t helloAt = 0; static bool helloDone = false; static bool prevRef = false;
    if (referenceValid && !prevRef) helloDone = false;   // origine faite : courses a jour, HELLO tout de suite
    prevRef = referenceValid;
    if ((!helloDone || uint32_t(now - helloAt) >= 5000) && linkSendHello(now)) { helloDone = true; helloAt = now; } }
  // TELEMETRY : toutes les 10 ms (rattrape sans rafale si la boucle a ete longue)
  static uint32_t telAt = 0; static int32_t prevY = 0, prevZ = 0; static uint32_t prevUs = 0;
  if (uint32_t(now - telAt) < 10) return;
  telAt = uint32_t(now - telAt) >= 20 ? now : telAt + 10;
  Telemetry t; t.skrMs = now; t.ackSeq = 0;
  t.pos[0] = int32_t(currentPosJ1); t.pos[1] = int32_t(currentBallXSteps); t.pos[2] = int32_t(currentBallYSteps); t.pos[3] = int32_t(currentPosJ2);
  { const uint32_t us = micros(); const uint32_t dt = us - prevUs;   // vitesse mesuree sur la periode reelle
    if (prevUs && dt > 0 && dt < 200000) { t.ballVy = int32_t((int64_t(t.pos[1] - prevY) * 1000000) / int32_t(dt)); t.ballVz = int32_t((int64_t(t.pos[2] - prevZ) * 1000000) / int32_t(dt)); }
    prevUs = us; prevY = t.pos[1]; prevZ = t.pos[2]; }
  t.state = linkMachineState(); t.buttons = linkButtons();
  uint16_t f = 0;
  if (referenceValid) f |= TF_REFERENCED;
  if (waitingServe) f |= TF_WAIT_SERVE;
  if (t.state == ST_PLAYING && !waitingServe && !ballRepositioning) f |= TF_BALL_ACTIVE;
  if (ballRunout) f |= TF_RUNOUT;
  if (ballRepositioning) f |= TF_REPOSITION;
  if (matchOver) f |= TF_MATCH_OVER;
  if (thermal.warning()) f |= TF_WARM;
  if (thermal.critical || thermal.hot) f |= TF_HOT;
  if (thermal.communicationFault) f |= TF_TMC_FAULT;
  if (aiStopRequested) f |= TF_STOP_BUTTON;
  if (displayPeer.usable(now)) f |= TF_ESP_SEEN;
  t.flags = f; t.wallBounces = stepEngine.ballWallBounces(); t.rally = rallyHits;
  t.warm = thermal.warm; t.hot = thermal.hot;
  t.game = uint8_t(gameMenu.active); t.menu = uint8_t(gameMenu.stage);
  t.score1 = uint8_t(scoreJ1 > 255 ? 255 : scoreJ1); t.score2 = uint8_t(scoreJ2 > 255 ? 255 : scoreJ2);
  t.loopMaxUs = uint16_t(loopMaxGapUs > 65535 ? 65535 : loopMaxGapUs);
  linkAiInfo(t);   // etape 4 : vitesses de consigne, raquettes IA, niveau, ack_seq_id
  // etape 5a : etat de reference compare par l'ombre des regles sur l'ESP32
  t.selGame = uint8_t(gameMenu.selected); t.players = gameMenu.players; t.menuService = gameMenu.service ? 1 : 0;
  t.sets1 = match.sets[0]; t.sets2 = match.sets[1]; t.setIndex = match.setIndex; t.server = gameServer();
  t.betweenSets = match.betweenSets ? 1 : 0; t.secondsLeft = gameSession.secondsLeft();
  uint8_t b[TELEMETRY_SIZE];
  if (linkSend(TELEMETRY, b, pack(t, b))) ++linkTelSent;
}
