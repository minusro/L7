// input.h — the keys: navigation, editing the selected cell, transport, and
// moving the selection on after a recording.
#pragma once
#include <stdint.h>

void pollKeys();                         // call from loop(): reads the keys, repeats held arrows
void followRecording();
bool optBeforeShift();                   // SHIFT and B held: B was pressed first
bool optThenEdit();                      // B then A held on a track: its frame black, on its waveform cell
bool clipRotating();                     // B then A held on a track with a clip (any cell): its fine rotate (the arrows turn it)
bool clipRotateFlash();
bool sceneDupMade();                     // SHIFT+A just duplicated the scene, SHIFT still held (A again: clear it)
extern uint32_t sampleSteppedAt;
extern uint32_t stepFlashAt;             // the step offset's last tap (millis(); 0: none): the start point solid white a moment
extern int stepFlashTrack;               // its track         // millis() of the last sample step (SHIFT+LEFT/RIGHT; 0: none)                  // its ms flashed white a moment (the held steps starting, a tap taken)
int32_t clipRotatePending(int t);        // its turn while held (frames; not heard yet), track t's (0: none)
int32_t clipRotatePendingSteps(int t);   // of it, whole quarter beats (the step offset; taps)
bool clockTransposeShown();              // B held on the clock cell, LEFT/RIGHT pressed since (not UP/DOWN): the transpose shown, not the master volume
bool tempoNudging();                     // SHIFT+LEFT/RIGHT held on the status row, no external clock: the clock nudged faster / slower
bool screenSwitchPending();              // an arrow is held that goes to the other screen once let go (the selection frame hidden meanwhile)
uint8_t screenSwitchKey();               // that arrow (0: none); the looper's edge mark shows it
