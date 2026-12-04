// mic_input.h — the Model:02's built-in mic as the input (docs/HARDWARE.md:
// on the codec's mic input, with the stock firmware's settings).
//
// The codec has one ADC, on the line input or on the mic, never both, and
// nothing on the board is known to sense a cable in the line-in jack (the
// stock firmware reads none; src/m02_diag.h looks for one on a device). So
// the AUDIO IN setting (app.h) decides: LINE or MIC as said, or AUTO - the
// line input until it has been silent for lineGateHoldMs (the same rule that
// takes it out of the mix while USB audio comes in), then the mic; while on
// the mic, a peek at the line input every PEEK_EVERY_MS (PEEK_MS long), back
// to it as soon as one hears something that goes on. A cable plugged into a silent source
// counts as nothing plugged in.
//
// The engine (engine.h inputSource) takes it from there: the mic recorded
// but never heard, USB audio heard and recorded with it, a resampling (it
// records the mix) without it. The codec is only switched between
// recordings, and a peek never lands near a bar line, where a recording or a
// late press's grace starts. The recording track shows a mic in its button
// meanwhile (ui.h micIsInput).
//
// Header-only and included from L7.ino alone (the codec is there): the
// Model:01's build gains nothing, not even an empty object file.
#pragma once
#include "screen.h"
#if M8_MODEL == 2
#include "app.h"
#include "ui.h"
#include <Audio.h>
#include <Wire.h>

extern AudioControlSGTL5000 codec;

namespace micinput {

constexpr uint8_t MIC_SETTLE = 12, LINE_SETTLE = 42;  // the codec's input left out after a switch, in blocks: ~35 ms, ~120 ms (a
                                                    // Model:02's line input read clean 100 ms after the mic; at 35 ms its
                                                    // settling passed for something playing, and AUTO went to and fro)
constexpr uint32_t PEEK_EVERY_MS = 2000;            // while on the mic (AUTO): how often the line input is checked,
constexpr uint32_t PEEK_MS = 190;                   // for how long (its settling included),
constexpr uint32_t CONFIRM_MS = 70;                 // and, something heard, how much longer: it has to go on
constexpr uint32_t BAR_CLEAR_MS = 250;              // and never this close to a bar line, either side
constexpr uint32_t WATCH_MS = 250;                  // on the line input: how often the codec is seen to be on it

inline bool onMic = false;                          // the mic is the input (a peek still counts as on it)
inline bool peeking = false, confirming = false;
constexpr uint32_t RETRY_MS = 100;                  // a switch that failed: how long until it's tried again
inline uint32_t peekAt = 0, nextPeekAt = 0, watchedAt = 0, retryAt = 0;
inline int gainSet = 0;                             // the mic's gain as the codec has it

// Is the codec on the mic? Its own register (CHIP_ANA_CTRL bit 2: the line
// input), read back. 1 or 0; -1: no answer.
inline int codecOnMic() {
  Wire.beginTransmission(0x0A);
  Wire.write(0x00);
  Wire.write(0x24);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(0x0A, 2) != 2) return -1;
  const int hi = Wire.read(), lo = Wire.read();
  return ((hi << 8 | lo) & 4) ? 0 : 1;
}

// The codec switched, and seen to be: a write that fails now and then left it
// on the mic with the engine taking it for the line input, and monitoring it
// (feedback, until a reset). False: it may be on either.
inline bool codecTo(bool mic) {
  for (int i = 0; i < 4; i++) {
    const bool sent = mic ? codec.inputSelect(AUDIO_INPUT_MIC) && codec.micGain(micGainDb())
                          : codec.inputSelect(AUDIO_INPUT_LINEIN) && codec.lineInLevel(5);   // (the line input as L7 has always set it)
    if (sent && codecOnMic() == (mic ? 1 : 0)) return true;
    delayMicroseconds(200);
  }
  retryAt = millis() + RETRY_MS;
  Serial.printf("codec: not switched to the %s\n", mic ? "mic" : "line input");
  return false;
}

// Nothing recording, or about to.
inline bool idle() { return recording.mode == Recording::Idle && recordQueued() < 0; }

// Far enough from a bar line for a peek, before and after (stopped: always).
inline bool barClear() {
  if (!transport.running) return true;
  const uint32_t spb = transport.spb;
  if (!spb) return false;
  const int32_t beat = transport.beat;
  const uint64_t bar = (uint64_t)spb * BEATS_PER_BAR;
  const uint64_t into = (uint64_t)(((beat % BEATS_PER_BAR) + BEATS_PER_BAR) % BEATS_PER_BAR) * spb + transport.sampleInBeat;
  const uint64_t clear = (uint64_t)(BAR_CLEAR_MS * AUDIO_SAMPLE_RATE_EXACT / 1000);
  const uint64_t peek = (uint64_t)((PEEK_MS + CONFIRM_MS) * AUDIO_SAMPLE_RATE_EXACT / 1000);
  return into >= clear && bar - into >= clear + peek;
}

// The engine monitors the codec only as INPUT_LINE, so it's called that last,
// once the codec is on the line input, and the mic first.
inline void toMic() {
  onMic = true;
  peeking = false;
  inputHold = MIC_SETTLE;
  inputSource = INPUT_MIC;
  gainSet = codecTo(true) ? micGainDb() : 0;         // (0: failed, tried again: RETRY_MS)
  inputHold = MIC_SETTLE;
  nextPeekAt = millis() + PEEK_EVERY_MS;
}
inline void toLine() {
  inputSource = INPUT_MIC;                          // (not heard meanwhile)
  peeking = false;
  onMic = true;
  gainSet = 0;
  if (!codecTo(false)) return;                      // (tried again: RETRY_MS)
  inputHold = LINE_SETTLE;
  inputSource = INPUT_LINE;
  onMic = false;
}

}  // namespace micinput

// loop(): the input kept as AUDIO IN says, and the mark shown.
inline void micInputService() {
  using namespace micinput;
  const int mode = audioIn();
  const uint32_t now = millis();
  if (!onMic && now - watchedAt >= WATCH_MS) {      // on the line input: still, says the codec? (recording too: the mic must never be heard)
    watchedAt = now;
    if (codecOnMic() == 1) {
      Serial.println("codec: on the mic, not the line input: switched back");
      toLine();
    }
  }
  if (peeking) {                                    // a peek: a recording wanted meanwhile cuts it short
    if (!idle() || mode != AUDIO_IN_AUTO) {
      toMic();
    } else if (now - peekAt >= (confirming ? PEEK_MS + CONFIRM_MS : PEEK_MS)) {
      if (peekPeak < lineGateLevel) {
        toMic();
      } else if (!confirming) {                     // something: it has to go on (a click, or the switch settling, doesn't)
        confirming = true;
        peekPeak = 0;
      } else if (codecOnMic() == 0) {               // playing into the line input: on it (the codec on it already, settled)
        onMic = false;
        peeking = false;
        inputSource = INPUT_LINE;
      } else {
        toMic();
      }
    }
  } else if (idle() && (int32_t)(now - retryAt) >= 0) {                              // (the codec switched only between recordings)
    const uint32_t quietMs = (uint32_t)((uint64_t)lineQuietBlocks * AUDIO_BLOCK_SAMPLES * 1000 / AUDIO_SAMPLE_RATE_EXACT);
    const bool wantMic = mode == AUDIO_IN_MIC || (mode == AUDIO_IN_AUTO && (onMic || quietMs >= lineGateHoldMs));
    if (wantMic && (!onMic || gainSet != micGainDb())) toMic();   // (or its gain changed, or the last switch failed)
    else if (!wantMic && onMic) toLine();
    else if (onMic && mode == AUDIO_IN_AUTO && (int32_t)(now - nextPeekAt) >= 0 && barClear()) {
      peeking = true;                               // a peek at the line input: anything playing into it?
      confirming = false;
      inputHold = LINE_SETTLE;
      inputSource = INPUT_PEEK;
      if (codecTo(false)) {
        inputHold = LINE_SETTLE;
        peekPeak = 0;
        peekAt = millis();
      } else {
        toMic();
      }
    }
  }
  micIsInput = onMic;
}

#endif  // M8_MODEL == 2
