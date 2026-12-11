// L7.ino — L7, a 7-track stereo looper for the Dirtywave M8 Model:01
//
// engine.cpp runs the master clock, varispeed playback, filters, mixing,
// input monitoring and MIDI clock; storage.cpp streams the tracks from SD and
// records new ones. app.* holds the shared state (board, tempo, selection),
// ui*.* draws the screen and input.* handles the keys; scenes.* keeps the
// scene list; this file sets things up and runs the main loop. Recordings are
// WAV samples in /L7 on the SD card and survive power-off, along with
// each track's settings, the scenes and the tempo. More in docs/.
//
// Behaviour:
//   * the input (LINE IN) is always heard
//   * recording is free length in whole bars (up to 32): stopped within a beat
//     after a bar line it ends there, otherwise at the end of that bar; it
//     starts on the bar line just passed (pressed within ~250 ms of it) or
//     the next one
//   * changing the tempo time-stretches the loops, keeping their pitch
//     (60-240 BPM, whatever they were recorded at)
//   * each track loops a range of its recording: any start beat, 1 beat up to
//     the whole loop, possibly across the loop's end
//   * scenes: snapshots of all tracks and the tempo, switched without gaps
//   * MIDI clock + start/stop go out on serial MIDI port 2
//
// Keys:
//   UP/DOWN          select a row: tracks 7 (top) to 1 (just above the status row),
//                      then the status row; it starts on track 1. Off the top or bottom row
//                      (a fresh press): the other screen (main / notes, its status row on top;
//                      on release); LEFT/RIGHT off a row's ends: the menu
//   LEFT/RIGHT       select a cell: waveform, filter, volume (on the status row: scene, tempo)
//   OPT twice        reset the current cell (waveform: whole loop; filter: open;
//                      volume: unity, balance centred)
//   OPT + arrows     change the current cell:
//                      waveform: LEFT/RIGHT move the loop range's start (a beat;
//                                  clips over 4 bars half a bar, over 16 a bar);
//                                  twice: by its own length, stopping at the clip edge
//                                UP/DOWN lengthen/shorten it (1/4, 1/2, 3/4, 1, 1 1/2,
//                                  2, 3, 4, 5 ... bars); twice: powers of two (3 x 2^n
//                                  doubles/halves)
//                      filter: LEFT/RIGHT move the band, UP/DOWN widen/narrow it
//                      volume: LEFT/RIGHT balance, UP/DOWN volume
//                      tempo: LEFT/RIGHT -/+ 0.1 BPM, UP/DOWN +/- 1 BPM
//   EDIT             empty track: record (once let go) / stop recording; full track: mute/unmute
//   EDIT held+UP/DOWN after a mute / unmute: swipe, the same to each track stepped onto
//                      (wrapping; muting stops on the last one heard: a solo; unmuting,
//                      on the one before the first)
//   SHIFT+LEFT/RIGHT the track's sample: previous / next by name (this project and
//                      track's first, then its other tracks', then other projects';
//                      empty track: its own last / first); keeps volume, filter, mute;
//                      whole-loop range
//   SHIFT+EDIT       cut the track's clip to the clipboard; on an empty track, paste it
//   OPT+EDIT         empty track: resample (record the output, from the next bar line; once EDIT is let go);
//                      then it moves to a new scene after this one (on the same track);
//                      tempo cell: the metronome's next setting
//   SHIFT+EDIT (tempo cell) audio follow on / off (the tempo and beat heard in the input
//                      followed, audio_follow.h; the tempo flashes with the beat)
//   SHIFT+UP/DOWN    newer / older scene (0*: empty; after the last, a copy of it);
//                    on the status row's scene cell B+UP/DOWN does the same
//                    (while playing: on the next bar line after SHIFT is let go; SCN
//                    flashes until then. To and from N+1*, the jumps to the ends, and
//                    cutting, pasting and duplicating scenes: at once, on the next beat)
//   SHIFT+UP twice   (second tap held a moment) straight to the copy after the last
//                    (N+1*); SHIFT+DOWN: to the empty scene (0*)
//   OPT, SHIFT, EDIT paste the scene clipboard after the current scene (OPT pressed first)
//   SHIFT, OPT, EDIT cut the scene (to the scene clipboard), go to the one before (SHIFT first)
//   EDIT/OPT (menu, project)   on release: load its project (empty slot: a new one), back to the looper
//   SHIFT+EDIT/OPT (menu, slot)      cut its project / paste one into an empty slot (on release; playing: copied in the background)
//   EDIT/OPT (menu list)             export Ableton project / storage mode (nothing yet)
//   SHIFT+OPT twice  insert a copy of the current scene after it
//   PLAY             start from 1.1.1 / stop
//   SHIFT+PLAY       start from 1.1.1, also while running (also SHIFT+EDIT on the status row)
//   EDIT (menu cell, the hamburger) open the menu (on release)
//   EDIT (scene cell) duplicate the scene (as SHIFT+OPT twice)
//   EDIT (clock cell) play / stop (as PLAY)
//   EDIT (tempo cell) tap tempo: the tempo follows the taps; stopped, the 5th tap
//                      starts the clock from 1.1.1
//   power (hold)     switch off
//
// Build: Teensyduino, board "Teensy 4.0", USB type "Serial", CPU speed 600 MHz.
// Libraries: ILI9341_t3n (KurtE), Audio, SD (bundled with Teensyduino).

#include <Audio.h>
#include <SD.h>
#include "src/app.h"
#include "src/ui.h"
#include "src/usb_drive.h"
#include "src/input.h"
#include "src/midi_in.h"
#include "src/midi_usb.h"
#include "src/audio_follow.h"

AudioInputI2S        i2sIn;
LooperEngine         engine;
AudioOutputI2S       i2sOut;
AudioConnection      c1(i2sIn, 0, engine, 0), c2(i2sIn, 1, engine, 1);
AudioConnection      c3(engine, 0, i2sOut, 0), c4(engine, 1, i2sOut, 1);
AudioControlSGTL5000 codec;

// ---- Freeze detector (debugging): loop() and the audio interrupt both count
// their progress; a low-priority timer reports on Serial if either stalls for
// 1.5 s, naming the step loop() was in. It can only print while interrupts
// still run, so silence after a freeze means interrupts were off or it crashed
// (then CrashReport prints at the next boot).
static volatile uint32_t loopCount = 0;
static IntervalTimer freezeTimer;

static void freezeCheck() {
  static uint32_t lastLoop = 0, lastNow = 0, loopStill = 0, audioStill = 0;
  uint32_t lc = loopCount, now = transport.now;
  if (lc == lastLoop) {
    if (++loopStill == 15) Serial.printf("FREEZE: loop() stuck for 1.5 s in: %s\n", (const char *)debugStage);
  } else {
    if (loopStill >= 15) Serial.printf("loop() resumed after %lu ms\n", loopStill * 100);
    loopStill = 0;
    lastLoop = lc;
  }
  if (now == lastNow) {
    if (++audioStill == 15) Serial.printf("FREEZE: audio interrupt stopped (loop in: %s)\n", (const char *)debugStage);
  } else {
    if (audioStill >= 15) Serial.printf("audio resumed after %lu ms\n", audioStill * 100);
    audioStill = 0;
    lastNow = now;
  }
}

// ---- Power
// Everything saved (the recordings' headers, the session, the scenes).
static void saveAll() {
  flushHeaders();
  saveSessionNow();
  flushScenes();
}

// The battery empty: a message, everything saved, off. Empty is the fuel
// gauge at BATTERY_EMPTY_PCT or under with the voltage agreeing (a gauge
// wrong about its charge can't switch a full battery off), or the voltage
// under BATTERY_EMPTY_MV; not while it charges, and only once every reading
// for BATTERY_EMPTY_MS said so (a dip under load doesn't count). No reading
// of the voltage (variant A; the gauge not running): never.
static void handleLowBattery() {
  static uint32_t since = 0;
  static bool empty = false;
  int pct = board.batteryPercent(), mv = board.batteryMillivolts();   // (read every 5 s at most)
  bool now = !board.batteryCharging() && mv > BATTERY_SANE_MV &&
             (mv < BATTERY_EMPTY_MV || (pct >= 0 && pct <= BATTERY_EMPTY_PCT && mv < BATTERY_EMPTY_PCT_MV));
  if (!now) { empty = false; return; }
  if (!empty) { empty = true; since = millis(); }
  if (millis() - since < BATTERY_EMPTY_MS) return;
  Serial.printf("battery empty (%d%%, %d mV): saving, switching off\n", pct, mv);
  codec.volume(0.0f);
  board.tft().fillScreen(BG);
  const char *msg = "BATTERY EMPTY";
  drawText((SCREEN_W - textWidth(msg)) / 2, (SCREEN_H - FONT_H) / 2, msg, LIGHT, BG);
  uint32_t at = millis();
  saveAll();
  while (millis() - at < 2000) loopCount++;      // (the message: 2 s on screen)
  board.powerOff();
}

// The power key held a second: everything saved, off. (And the battery:
// watched wherever the power key is.)
static void handlePowerButton() {
  handleLowBattery();
  if (!board.powerButtonPressed()) return;
  uint32_t start = millis();
  while (board.powerButtonHeld()) {
    if (millis() - start >= 1000) {
      codec.volume(0.0f);
      saveAll();
      board.powerOff();
    }
  }
  board.powerButtonPressed();
}

static void fatal(const char *msg) {
  auto &t = board.tft();
  t.setTextColor(TEXT_ERROR, BG);
  t.setTextSize(1);
  int y = splashBottom() + 16;                   // under the logo, a line per '\n'
  for (const char *line = msg; line; y += 12) {
    const char *end = strchr(line, '\n');
    t.setCursor(4, y);
    t.printf("%.*s", end ? (int)(end - line) : (int)strlen(line), line);
    line = end ? end + 1 : nullptr;
  }
  for (;;) handlePowerButton();
}

// No card (taken out, or none at a start): a screen asking for one, until a
// card answers (the power key still works meanwhile).
static void waitForCard() {
  auto &t = board.tft();
  t.fillScreen(BG);
  const char *msg = "INSERT AN SD CARD";
  drawText((SCREEN_W - textWidth(msg)) / 2, (SCREEN_H - FONT_H) / 2, msg, LIGHT, BG);
  Serial.println("SD card: none, waiting for one");
  while (!cardRestart()) {
    for (uint32_t at = millis(); millis() - at < 300;) {
      loopCount++;
      handlePowerButton();
    }
  }
  Serial.println("SD card: in");
  t.fillScreen(BG);
}

// Back from storage mode, or another card put in: everything the app knew of
// the card is dropped and read again, as at a start (the computer may have
// changed any file; another card has other files); the menu stays as it was.
// No card: waits for one. WAV files put in SAMPLES from elsewhere imported
// (progress: messages for the screen; none: the serial log only).
static void reloadFromCard(void (*progress)(const char *) = nullptr) {
  for (;;) {
    storageForget();
    scenesForget();
    if (storageBegin([](const char *msg) { Serial.println(msg); })) break;
    if (cardResponds()) fatal(storageFailure());
    waitForCard();
  }
  beginSession();
  transport.spb = spbForBpm(bpm);
  scenesBegin([] { return bpm; }, loadTempo, sessionProject(), newProjectTempo);
  importSamples(progress ? progress : +[](const char *msg) { Serial.println(msg); });
  if (DELETE_UNUSED_SAMPLES) deleteUnusedSamples();
}

FLASHMEM void setup() {
  Serial.begin(115200);
  if (CrashReport) Serial.print(CrashReport);
  AudioMemory(12);
#if defined(AUDIO_UAC2)                            // USB audio (the patched USB type, usb_audio_l7): a computer's audio mixed into
  usbAudioRead = [](uint32_t *frames) { return usb_audio_rx_block(frames) != 0; };   // the input, the mix and the tracks to it
  usbAudioWrite = usb_audio_tx_block;
  usbAudioWritten = usb_audio_tx_written;
#endif
  board.begin();
  board.powerButtonPressed();                        // the press that switched us on
  for (int i = 0; i < 6 && !codec.enable(); i++) delay(10);
  codec.inputSelect(AUDIO_INPUT_LINEIN);
  codec.lineInLevel(5);
  codec.volume(0.6f);

  board.tft().setTextWrap(false);
  showSplash();
  splashIntro();                                   // (seen whole: the start-up work comes after it)
  auto progress = [](const char *msg) {          // under the logo
    auto &t = board.tft();
    t.setTextColor(TEXT_PROGRESS, BG);
    t.setTextSize(1);
    t.setCursor(4, splashBottom() + 16);
    t.printf("%-50s", msg);
    Serial.println(msg);
    splashTick();
  };
  while (!storageBegin(progress)) {                  // (no card: wait for one)
    if (cardResponds()) fatal(storageFailure());
    storageForget();
    waitForCard();
    showSplash();
  }
  progress("");
  splashTick();
  beginSession();                                  // the tempo and the selection
  splashTick();
  transport.spb = spbForBpm(bpm);
  scenesBegin([] { return bpm; }, loadTempo, sessionProject(), newProjectTempo);
  importSamples(progress);                         // WAV files put in SAMPLES from elsewhere
  progress("");
  if (DELETE_UNUSED_SAMPLES) deleteUnusedSamples();   // recordings no project uses
  if (MIDI_OUT_ENABLED) midiBegin(board.midiOutBegin());
  if (MIDI_OUT_ENABLED && MIDI_IN_ENABLED) midiInBegin(board.midiInBegin());
  if (MIDI_OUT_ENABLED && MIDI_USB_ENABLED) midiUsbBegin();   // (the same clock over USB, in and out)
  usbDriveTick = [] { loopCount++; handlePowerButton(); };   // (storage mode's own loop)
  usbDriveReload = [] { reloadFromCard(usbDriveMessage); };   // (its imports' progress in the hint's place)
  usbDriveBegin();
  freezeTimer.priority(255);
  freezeTimer.begin(freezeCheck, 100000);
  hideSplash();
  // The app starts where it was left: in the looper (its selection as it
  // was), or in the menu, on the loaded project's card (the dummy project
  // loaded: always the menu, on the first empty slot's; none empty: the first card).
  if (sessionMenu() >= 0 && sessionMenu() < 1000 && projectCurrent() >= 0) {
    board.tft().fillScreen(BG);
    uiGeneration++;
    for (int i = 0; i < ROWS; i++) drawTrack(i);
  } else {
    restoreMenu(1000 + (projectCurrent() >= 0 ? projectCurrent() : max(menuFirstEmptySlot(), 0)));
  }
  // (The clock stopped, whatever it was: START starts it, the project's tracks
  // already loaded and ready to play.)
}

// A loop() pass's time, part by part (the serial log: a pass over
// SLOW_PASS_MS, playing, its parts; a pass that long can starve the streams
// at a high tempo).
static constexpr uint32_t SLOW_PASS_MS = 60;
static const char *passPart[12];
static uint32_t passAt[12];
static int passParts = 0;
static void passMark(const char *part) {
  if (passParts < 12) {
    passPart[passParts] = part;
    passAt[passParts++] = micros();
  }
}
static void passReport() {
  static uint32_t reportedAt = 0;
  passMark("end");
  const uint32_t total = passAt[passParts - 1] - passAt[0];
  if (transport.running && total >= SLOW_PASS_MS * 1000 && millis() - reportedAt >= 200) {
    reportedAt = millis();
    char b[200];
    int n = snprintf(b, sizeof b, "slow pass: %lu ms:", (unsigned long)(total / 1000));
    for (int i = 0; i + 1 < passParts && n < (int)sizeof b - 24; i++) {
      uint32_t ms = (passAt[i + 1] - passAt[i]) / 1000;
      if (ms >= 5) n += snprintf(b + n, sizeof b - n, " %s %lu", passPart[i], (unsigned long)ms);
    }
    Serial.println(b);
  }
  passParts = 0;
}

void loop() {
  board.chargeGuard();
  loopCount++;
  passMark("power");
  debugStage = "power button";
  handlePowerButton();
  // Another card (hot swap: stopped, nothing recording): checked twice a second;
  // a card not answering (taken out, or another put in) is waited for and
  // everything read again from it.
  static uint32_t cardCheckAt = 0;
  if (!transport.running && recording.mode == Recording::Idle && millis() - cardCheckAt >= 500) {
    cardCheckAt = millis();
    debugStage = "SD card check";
    if (!cardResponds()) {
      Serial.println("SD card: gone (taken out, or another one put in)");
      reloadFromCard();
      uiGeneration++;
      if (menuOpen()) drawMenu();
      for (int i = 0; i < ROWS; i++) drawTrack(i);
    }
  }
  passMark("storage");
  debugStage = "storage";
  serviceStorage();
  passMark("phones");

  // Speaker off while headphones are plugged in (a computer recording the
  // M8's USB audio leaves it on).
  static bool phonesIn = false, speakerOn = true, first = true;
  bool phones;
  if (board.headphonesChanged(phones)) {
    phonesIn = phones;
    Serial.printf("headphones %s\n", phones ? "in" : "out");
  }
  bool usbRecording = false;
#if defined(AUDIO_INTERFACE)
  usbRecording = usb_audio_transmit_setting != 0;
#endif
  if (first || speakerOn != !phonesIn) {
    first = false;
    speakerOn = !phonesIn;
    board.setSpeaker(speakerOn);
    Serial.printf("speaker %s%s%s\n", speakerOn ? "on" : "off", phonesIn ? " (headphones in)" : "", usbRecording ? " (streaming to USB)" : "");
  }

  passMark("midi, follow");
  debugStage = "MIDI in";
  midiInService();                                 // an external clock: its start, stop, tempo and beat
  audioFollowService();                            // the tempo and beat heard in the input
  // Back on the internal clock (an external one no longer followed): the
  // scene's own tempo again (the external one never changed it).
  static int lastSource = SYNC_NONE;
  const int source = syncSource();
  if (lastSource != SYNC_NONE && source == SYNC_NONE) {
    float b = sceneSavedTempo();
    if (b > 0) loadTempo(b);
  }
  lastSource = source;
  serviceUsbLatency();                             // USB audio's latency measured (its beats' sharp sounds)
  // While USB audio comes in: the line input's levels on the serial log every
  // 5 s (its gate's level is set from the quietest, nothing plugged in).
  static uint32_t lineLogAt = 0;
  if (usbAudioIn && millis() - lineLogAt >= 5000) {
    lineLogAt = millis();
    float peak = lineInPeak, floor = lineInFloor;
    lineInPeak = 0;
    lineInFloor = 1;
    Serial.printf("USB audio in; line input: quietest block %.1f dBFS, loudest %.1f dBFS (gate %s)\n",
                  20 * log10f(floor + 1e-9f), 20 * log10f(peak + 1e-9f), floor < 0.0015f ? "can close" : "open");
  }
#if defined(AUDIO_UAC2)
  // USB audio's rings on the serial log (checked every 5 s while streaming): when anything ran short.
  static uint32_t usbLogAt = 0, usbLogged = UINT32_MAX;
  if ((usb_audio_transmit_setting || usb_audio_receive_setting) && millis() - usbLogAt >= 5000) {
    usbLogAt = millis();
    usb_audio_l7_stats st;
    usb_audio_l7_get_stats(&st);
    uint32_t trouble = st.txUnderruns + st.txDropped + st.rxUnderruns + st.rxOverruns;
    if (trouble != usbLogged) {                      // (and the first time)
      usbLogged = trouble;
      Serial.printf("USB audio: out %s (fill %.0f, %.1f Hz, %lu short, %lu dropped); in %s (fill %.0f, %.1f Hz, %lu short, %lu over)\n",
                    usb_audio_transmit_setting ? "on" : "off", st.txFill, st.txRate, (unsigned long)st.txUnderruns, (unsigned long)st.txDropped,
                    usb_audio_receive_setting ? "on" : "off", st.rxFill, st.rxRate, (unsigned long)st.rxUnderruns, (unsigned long)st.rxOverruns);
    }
  }
#endif
  if (LOG_ENGINE_LOAD) {                           // the audio interrupt's CPU use, every 5 s
    static uint32_t loadAt = 0;
    if (millis() - loadAt >= 5000) {
      loadAt = millis();
      float avg, most;
      takeEngineLoad(avg, most);
      int stretching = 0, playing = 0;
      for (const auto &tr : tracks) if (tr.live) { playing++; stretching += tr.stretch; }
      Serial.printf("engine: %.1f%% of the CPU on average, %.1f%% at most (%d tracks playing, %d stretched)\n",
                    avg * 100, most * 100, playing, stretching);
      static uint32_t batteryAt = 0;               // (the battery, raw, every 30 s: checking its reading)
      if (millis() - batteryAt >= 30000) {
        batteryAt = millis();
        board.batteryPercent();
        board.batteryLog();
      }
    }
  }
  passMark("battery, usb");
  pollKeys();
  passMark("keys");
  saveSessionWhenIdle();
  serviceScenes();
  passMark("scenes");
  // The click (the metronome setting, app.h), and on through a recording
  // started with it until that's completely recorded (not just when it's
  // told to stop: the end of the bar is still to come).
  static bool clickedRecording = false;            // a recording started with the click on
  if (recording.mode == Recording::Idle) clickedRecording = false;
  else if (metronomeOn) clickedRecording = true;
  metronomeSteady = metronomeMode() == METRO_ON;
  metronomeOn = (clickedRecording || metronomeWanted()) && !menuOpen();   // (the metronome setting, app.h; not in the dummy project, nor while the clock isn't shown: the menu)
  clickFromBeat = menuLoadPending() ? sceneSwitchBeat() : INT32_MIN;   // a project switch waiting for its bar line: no click until it (a scene switch: it clicks on)

  // Report dropouts with what the storage code was doing (debugging).
  static uint32_t lastDropCheck = 0, lastDrops[NUM_TRACKS] = {};
  if (millis() - lastDropCheck >= 250) {
    lastDropCheck = millis();
    for (int t = 0; t < NUM_TRACKS; t++) {
      uint32_t d = tracks[t].underruns;
      if (d != lastDrops[t]) {
        Serial.printf("dropout: track %d +%lu samples (loop was in: %s, recording: %d)\n", t + 1,
                      d - lastDrops[t], (const char *)underrunStage, (int)recording.mode);
        lastDrops[t] = d;
      }
    }
  }

  followRecording();

  passMark("screen");
  debugStage = "screen";
  uiRefresh();
  passReport();
}
