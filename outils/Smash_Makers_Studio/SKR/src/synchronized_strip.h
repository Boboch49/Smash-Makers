#pragma once
#include "presentation.h"
#ifndef SMASH_STRIP_LEDS
#define SMASH_STRIP_LEDS NUM_STRIP_LEDS
#endif
#include "lighting.h"

#if ENABLE_LEDS
static void synchronizedStripTick(const smash_link::State& snapshot, uint32_t now) {
  // Essai LED du Studio en PAUSE : il garde la main sur le ruban ; la reprise du jeu l'arrete.
  if (ledTestSection >= 0) {
    if (appMode == APP_SMASH && !paused && referenceValid) { ledTestSection = -1; strip.setBrightness(settings.stripBrightness); }
    else { ledTestRun(); return; }
  }
  static smash_display::Model model;
  static uint32_t last = 0, session = 0;
  static uint16_t sequence = 0;
  static uint8_t previousPhase = smash_link::SYNC;
  static smash_lights::RGB pixels[NUM_STRIP_LEDS];
  static_assert(NUM_STRIP_LEDS == smash_lights::COUNT, "Strip length must match the renderer");
  if (uint32_t(now - last) < 40 || ledBus.busy) return;
  last = now;
  if (session != snapshot.session || (snapshot.phase == smash_link::SYNC && previousPhase != smash_link::SYNC))
    model = smash_display::Model();
  session = snapshot.session;
  previousPhase = snapshot.phase;
  smash_link::State state = snapshot;
  state.seq = ++sequence; // Local renderer sequence, separate from UART packets.
  const bool live = displayPeer.seen && uint32_t(now - displayPeer.lastAck) < smash_link::LINK_TIMEOUT_MS;
  if (live && (state.phase == smash_link::RUN || state.flags & (smash_link::FAULT | smash_link::HOT | smash_link::TMC_FAULT | smash_link::THERMAL)))
    model.receive(state, now);
  auto plan = smash_display::presentation(state, model, live, displayPeer.samples >= 3, now);
  if (plan.scene == smash_display::DEMO)
    smash_display::demoPlan(plan.age, state, plan.scene, plan.age);
  smash_lights::render(state, plan.scene, plan.age, now, pixels);
  strip.setBrightness(settings.stripBrightness);
  for (unsigned i = 0; i < NUM_STRIP_LEDS; ++i)
    strip.setPixelColor(i, pixels[i].r, pixels[i].g, pixels[i].b);
  ledShow(strip);
}

#else
static void synchronizedStripTick(const smash_link::State&,uint32_t){}
#endif
