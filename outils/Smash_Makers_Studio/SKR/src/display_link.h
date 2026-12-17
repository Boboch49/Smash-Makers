#pragma once
#ifdef DISPLAY_LINK_TFT_UART
// Connecteur TFT, un seul UART dans les deux sens : TX2 PA2 -> Waveshare GPIO46 ; Waveshare GPIO45 -> RX2 PA3. PA9 n'est plus utilise.
#else
// USART1 TX PA9 -> Waveshare GPIO46; GPIO45 -> SKR TFT RX2 PA3.
#endif
#include "peer_sync.h"
#ifdef DISPLAY_LINK_TFT_UART
// Etape 1 de la refonte : USART2 a 921 600 bauds en DMA (link_uart.h), trames dans l'enveloppe link_protocol.h.
#include "link_uart.h"
#else
#error "Liaison ESP32 : seul le cablage TFT (DISPLAY_LINK_TFT_UART) est gere par la liaison 921600 bauds"
#endif
static smash_wire::Parser linkParser;
static uint32_t linkLastRxMs=0,linkSilenceMaxMs=0;   // etape 3 : derniere trame valide de l'ESP32, plus long silence
static smash_wire::EspDiag espDiag;static uint32_t espDiagAt=0;   // mesures de l'ESP32 (ESP_DIAG, toutes les 2 s)   // enveloppe ESP32 -> SKR (compteurs LIEN_* dans VIVANT)
static uint16_t linkTxSeq = 0;
static void linkTelemetryTick(uint32_t now);   // etape 2 (link_telemetry.h)
static_assert(smash_link::SIZE <= smash_wire::MAX_PAYLOAD, "trame d'etat trop longue pour l'enveloppe");
static smash_sync::Peer displayPeer;
static smash_link::AckParser displayAckParser;
static uint32_t remoteEventAt=0;
static uint16_t remoteSeq=0,remoteEventId=0;
static uint8_t remoteLastEvent=255,remotePriority=0;
static bool remoteReady=false,remoteDirty=true;
static void remoteBegin(){
// Banc IA seul : pas de liaison ESP32. Firmware film (SMASH_FILM) : liaison ESP32 active (affichage, son, LED).
#if !defined(SMASH_AI_BENCH) || defined(SMASH_FILM)
 link_uart::begin(smash_wire::LINK_BAUDRATE);
 remoteReady=true;
#endif
}
static bool remotePeerReady(){return remoteReady&&displayPeer.usable(millis());}
static bool gamePeerReady(){
#if defined(SMASH_AI_BENCH) && !defined(SMASH_FILM)
 return true; // Explicit standalone bench policy; DISPLAY_SYNC remains actual link status.
#else
 return remotePeerReady();
#endif
}

static uint8_t eventPriority(Sfx e){if(e==Sfx::VICTORY)return 4;if(e==Sfx::SCORE_LEFT||e==Sfx::SCORE_RIGHT)return 3;if(e==Sfx::BOOT||e==Sfx::LAUNCH)return 2;return 1;}
static void remoteEvent(Sfx e){uint8_t p=eventPriority(e);if(p<remotePriority)return;astraAudio.noteEffect();remotePriority=p;remoteLastEvent=uint8_t(e);remoteEventAt=millis();++remoteEventId;remoteDirty=true;}
static smash_link::State remoteSnapshot(uint32_t now) {
  smash_link::State s;s.seq=remoteSeq;s.app=uint8_t(appMode);s.mode=uint8_t(currentMode);
  s.score1=uint16_t(scoreJ1);s.score2=uint16_t(scoreJ2);s.eventId=remoteEventId;s.event=remoteLastEvent;s.winner=uint8_t(pendingWinner);
  s.sets1=match.sets[0];s.sets2=match.sets[1];s.server=gameServer();s.firstServer=match.firstServer();s.setIndex=match.setIndex;s.setsToWin=MATCH_SETS_TO_WIN;s.target=MATCH_TARGET;s.rally=rallyHits;
  s.flags=(faultLatched?smash_link::FAULT:0)|(paused?smash_link::PAUSED:0)|(referenceValid?smash_link::REFERENCED:0)|(waitingServe?smash_link::WAIT_SERVE:0)|(matchOver?smash_link::MATCH_OVER:0)|(thermal.warning()?smash_link::THERMAL:0)|(thermal.critical?smash_link::HOT:0)|(thermal.communicationFault?smash_link::TMC_FAULT:0)|(ballRepositioning?smash_link::REPOSITION:0)|(remoteMenu?smash_link::SERVICE:0)|(awaitingArm?smash_link::NEEDS_ARM:0)|(match.betweenSets?smash_link::SET_OVER:0)|((match.matchPoint(1)||match.matchPoint(2))?smash_link::MATCH_POINT:0)|((match.setPoint(1)||match.setPoint(2))?smash_link::SET_POINT:0);
  s.hockeyCue=hockeyCue;s.hockeyAt=hockeyCueAt;
  s.game=gameMenu.active;s.selectedGame=gameMenu.selected;s.menu=gameMenu.stage;s.menuAt=gameMenu.since;s.aiLevel=gameMenu.choosingLevel?gameMenu.level:0;
  s.remainingSeconds=gameSession.secondsLeft();s.gameEvent=(gameMenu.stage==makers::PLAYING&&!paused&&!faultLatched&&!waitingServe)?gameSession.event():0;s.worldAge=s.gameEvent?gameSession.eventAge():0;
  if(gameMenu.active==makers::HOCKEY)s.flags&=~(smash_link::MATCH_POINT|smash_link::SET_POINT);
  s.session=displayPeer.session;s.time=now;s.eventAt=remoteEventAt;s.epoch=displayPeer.epoch;s.phase=displayPeer.phase;s.offset=displayPeer.offset;s.ackSeq=displayPeer.ackSeq;s.phaseAt=visualPhaseAt;
  s.stripBrightness=settings.stripBrightness;
  s.selectedMode=uint8_t(selectedGameMode);s.matrixBrightness=settings.matrixBrightness;
  s.toneId=astraAudio.toneId;s.toneAt=astraAudio.toneAt;s.toneHz=astraAudio.toneHz;s.toneMs=astraAudio.toneMs;s.stopId=astraAudio.stopId;
  const uint16_t available=settings.ledBudgetMa>settings.otherLoadsMa?settings.ledBudgetMa-settings.otherLoadsMa:0;
  s.stripLimitMa=available>2000?2000:available;
  if(displayPeer.samples)s.flags|=smash_link::CLOCK_VALID;
  if(!displayPeer.usable(now))s.flags|=smash_link::LINK_WAIT;
  memcpy(s.text,remoteText,16);
  if(faultLatched&&faultText[0])memcpy(s.text,faultText,16);   // cause du defaut (ex. ORIGINE Y)
  {const bool inMenu=gameMenu.stage==makers::CHOOSE_GAME||gameMenu.stage==makers::CHOOSE_PLAYERS;
   const uint8_t g=volumePreviewGame<3?volumePreviewGame:uint8_t(inMenu?gameMenu.selected:gameMenu.active);
   s.volume=uint8_t((g<3?settings.volume[g]:settings.volume[0])+1);}
  if(appMode==APP_SMASH&&gameMenu.service&&gameMenu.stage==makers::CHOOSE_GAME){
   s.flags|=smash_link::SERVICE;static const char t[16]="MENU  J1=ENTRER";memcpy(s.text,t,16);}
  return s;
}
static void remoteTick() {
  if (!remoteReady) return;
  static uint32_t last = 0;
  const uint32_t now = millis();
  displayPeer.tick(now);
  link_uart::pollErrors();
  {
    static smash_wire::Frame frame;
    for (unsigned n = 0; n < 512 && link_uart::available(); ++n) {
      if (!linkParser.push(link_uart::read(), frame)) continue;
      if (linkLastRxMs && uint32_t(now - linkLastRxMs) > linkSilenceMaxMs) linkSilenceMaxMs = now - linkLastRxMs;
      linkLastRxMs = now;   // toute trame valide (HEARTBEAT compris) nourrit le watchdog
      if (frame.type == smash_wire::ESP_TEXT) {   // etape 5a : message de l'ESP32 (ombre des regles) -> journal USB
        if (Serial.availableForWrite() >= int(frame.len) + 7) { Serial.write((const uint8_t *)"ESP> ", 5); Serial.write(frame.data, frame.len); Serial.write((const uint8_t *)"\r\n", 2); }
        continue; }
      if (frame.type == smash_wire::ARM_IMPACT) { linkArmCommand(frame.data, frame.len); continue; }   // etape 6
      if (frame.type == smash_wire::LED) { linkLedCommand(frame.data, frame.len); continue; }   // etape 5d
      if (frame.type == smash_wire::STATE_REQUEST) { linkStateRequest(frame.data, frame.len, frame.seq); continue; }   // etape 5b
      if (frame.type == smash_wire::AI_PADDLE) { linkAiCommand(frame.data, frame.len, frame.seq, now); continue; }   // etape 4
      if (frame.type == smash_wire::ESP_DIAG) { if (smash_wire::unpack(frame.data, frame.len, espDiag)) espDiagAt = now | 1; continue; }
      if (frame.type != smash_wire::LEGACY_ACK) continue;
      for (uint8_t i = 0; i < frame.len; ++i) {
        smash_link::Ack ack;
        if (displayAckParser.push(frame.data[i], ack)) displayPeer.receive(ack, now);
      }
    }
  }
  linkTelemetryTick(now);   // etape 2 : telemetrie 100 Hz, boutons, HELLO
  const smash_link::State state = remoteSnapshot(now);
  synchronizedStripTick(state, now);
  if (uint32_t(now - last) < 20 || (!remoteDirty && uint32_t(now - last) < 100)) return;
  if (!link_uart::txReady(uint16_t(smash_wire::OVERHEAD + smash_link::SIZE))) return;   // file d'emission pleine : au tour suivant
  uint8_t packet[smash_link::SIZE];
  smash_link::encode(state, packet);
  displayPeer.sent(state.seq, now);
  ++remoteSeq;
  {
    uint8_t frame[smash_wire::OVERHEAD + smash_link::SIZE];
    const size_t len = smash_wire::encode(smash_wire::LEGACY_STATE, linkTxSeq++, packet, uint8_t(smash_link::SIZE), frame);
    link_uart::write(frame, uint16_t(len));
  }
  last = now;
  remotePriority = 0;
  remoteDirty = false;
}
#include "synchronized_strip.h"
#include "link_telemetry.h"
