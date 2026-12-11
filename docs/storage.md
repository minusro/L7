# Storage and recording

SdFat through `SD.sdfs` (SDIO, DMA mode; `sdBegin()`, which also has files stamped with the Teensy's clock, as `SD.begin()` would: set by the Teensy Loader at every upload, kept through power-off only if the board's RTC is battery-backed; before 1980: no date). Everything lives in `/L7` (an
older card's `/looper` is renamed to it at boot), in four folders:

* `SAMPLES`: all the samples the tracks use; recordings end up here.
* `PROJECTS`: the 12 project files, `A.L7P` … `L.L7P` (an empty slot has none).
* `EXPORTS`: Ableton Live Sets (see ableton.h):
  `EXPORTS/L7 A05 Project/L7 A05.als` and its samples in `Samples/Imported/`.
* `DATA`: everything else the app needs, including the temporary audio files
  (recording space, and a recording's file until it's named and moved into
  `SAMPLES`).

An older card's layout (`/L7/samples`, `/L7/projects`, `/Ableton`, and the
unit, session and recording-space files) is moved into these at boot
(`storageBegin()`, `makeProjectFiles()`); the folders are renamed to upper
case if made in lower case. Export folders made before ("L7 A005") are left
as they are. DATA's files from the layout before (`NNNN.wav`, `TRACKn.UNIT`,
`SESSION.TXT`) are renamed to `.DAT` ones.

## Files

| Path | Contents |
|---|---|
| `SAMPLES/A001.wav` … | The recordings, named `XNNN.wav`: X the letter of the project loaded when it was recorded (A–L) or `M` for an imported one (below), NNN its number (001–999) **counting per project** (whichever track). Those named before this, `XYZZZZ.wav` (Y the track, ZZZZ counting per project and track: `A13333`, `A23333`), keep their names and play on; L7's order puts a project's `XNNN` ones before them (recordings from before that: just `NNNN.wav`; those named by the version before this one, `A10019.wav`, keep being known by their number, see `older` in storage.cpp). A recording is known (by the scenes) by this name from the moment it starts, but it goes into recording space (`DATA/NNNN.DAT`, made ahead; with no project letter, as in the dummy project, the recording gets the next plain number) and its file is moved to `SAMPLES/` under its name when it's cut down to size, stopped (open handles on it are reopened at the same position). The name is kept in the header too (after the overview), so one cut short by power-off is named at the next boot. One no project uses any more (no track of any scene in any project, the clipboards and the dummy project included, nor the tracks now) can be deleted by `deleteUnusedSamples()` (stopped only), which runs whenever the menu opens only if the feature flag `DELETE_UNUSED_SAMPLES` (config.h) is on; it is off for now, so unused recordings stay on the card. Defrag (the settings' DEFRAG SAMPLES, `defragSamples()`, stopped only): the recording space dropped first for room (`dropPool()`: its empty files deleted; made again while stopped, `serviceFiles()`), then each one not in one piece (`contiguousRange()`; on exFAT only files marked contiguous count, so ones a computer wrote are copied the first time) is copied to `X.NEW`, reserved whole with `preAllocate()` (none free that long: left as it is, counted "no room"), then `X.wav` renamed `X.OLD`, `X.NEW` renamed `X.wav`, the handles on it reopened, `X.OLD` deleted; at start, `recoverDefrag()` deletes any `X.NEW` and puts an `X.OLD` back as `X.wav` if that's missing (else deletes it). 16-bit stereo WAV; a 512-byte header whose JUNK chunk holds `SampleInfo` {magic `M8SM`, version 3, frames, spb, loopBars, order, preroll}, the waveform overview (`OVERVIEW_COLS` = 286 peaks) the name (letter, track, 16-bit number; zeros: none) and, for a recording made while the tempo changed, its bar lines (`BR`, the count, a spare byte, then bars 1 … loopBars' frames as 32-bit numbers, the last its end; none: evenly at its tempo), the loop's peak (`PK`, 16 bits) and its spectrum profile (`S`, then 10 octave bands from 20 Hz, each band's level below the loudest in 3 dB steps, a nibble each; zeros: not measured yet — measured as it records, and those from before by `serviceProfiles()`, a chunk per loop() pass while the clock is stopped, written in place). Audio starts at byte 512 (`WAV_DATA_OFFSET`). After the loop's `frames` come `preroll` (128) frames: the input just before the recording's first frame, used to crossfade the loop's end into its start (version 3; trimming keeps them). |
| `SAMPLES/M001.wav` … | Imported samples: any other WAV file put in `SAMPLES` (storage mode, or the card in a computer), converted by `importSamples()` after `scenesBegin()` at the start and on leaving storage mode (and after a card swap), its progress under the logo / in the storage screen's hint line ("Importing sample 2/5"). A candidate: a `.wav` (any case) not named as L7's (`parseSampleName()`), not starting with `.` (the Mac's `._x.wav`), or one named as L7's without its header (only looked for when `scanFolder()` counted one, `foreignNamed`). Read: RIFF chunks walked (odd sizes padded); `fmt ` PCM 8/16/24/32-bit or float 32/64 (WAVE_FORMAT_EXTENSIBLE's sub-format), 1–32 channels (mono: both sides; more: the first two), 4–768 kHz; `data` (a size of 0 or 0xFFFFFFFF, or past the end: to the file's end); `acid` (flags bit 0 one-shot, beats at 12, tempo at 20). Resampled to 44.1 kHz (what the headers say) with 4-point Hermite (no anti-alias filter: a 96 kHz file going down can alias a little), 16-bit, rounded. Its length in whole 4/4 bars, `convertWav()`: the ACID tempo (30–300; its beats if given, else from the length), else ACID beats alone, else a tempo in the name (40–300 next to "bpm": `120bpm`, `120 BPM`, `bpm_120`), else (none, or one-shot) the number of bars of 1, 2, 4 … 32 whose tempo is nearest the clock's (the loading project's, `pendingSpb`); shorter than half a bar at the clock's tempo: one bar at it, the rest silent; over twice too slow even at 32 bars: 32 bars at the clock's tempo, cut. 1 or 2 beats: repeated to fill a bar; other beats short of a whole bar: the rest silent; over `MAX_REC_FRAMES`: cut to the bars that fit. Written to `MNNN.NEW` (pre-allocated in one piece if a run's free; `recoverDefrag()` deletes one cut short), its overview and peak in the header (the profile measured later by `serviceProfiles()`; no pre-roll: a loop file is its own crossfade), renamed `MNNN.wav`, then the original deleted (one that couldn't be: imported again next time). One of L7's own under another name (`M8SM` header, playable): its header's name changed and renamed, the audio left. Numbered after the highest `M` on the card (up to 999). One that can't be read or written: left, logged, and tried again at the next start. Sorted after every project's, the older ones' and the plain-numbered (ids sort by tag), so SHIFT+LEFT/RIGHT reaches them last. DELETE UNUSED SAMPLES deletes the ones no project uses, as any. |
| `DATA/TRACK1.DAT` … `TRACK7.DAT` | 512 bytes each: the track's `TrackUnit` {magic `M8TU`, version, sample, rangeStart, rangeLen, rangePhase, muted, filterLo, filterHi, volume, balance}. Overwritten in place. |
| `PROJECTS/A.L7P` … `L.L7P`, `DATA/CLIP.DAT`, `DATA/NONE.DAT` | The project slots (a file only while the slot holds a project), the project clipboard and the dummy project, each created once at full size: block 0 the scene list (with the selected row and cell), blocks 1… one scene record each (see scenes.md). Overwritten in place. |
| `DATA/SESSION.DAT` | The session: tempo, the tempo last set by hand (new projects start with it; 120 before any), master volume (the loaded project's, kept by each project since; an older project takes it), loaded project, the menu (`bpm=…`, `newbpm=…`, `volume=…`, `project=…` 1-12, `project=0`: the dummy project; `menu=…` the menu's selected item or 100 + a status cell, + 1000 if open (the app starts in the menu then, else in the looper's view); `playing=1`: the clock was running (saved at power-off), started again at boot; `row=`/`cell=` the looper's selection, the app's: projects and scenes don't keep one; `metro=` the metronome, 0 off / 1 auto / 2 on). Rewritten only while stopped, ~2 s after a change, and at power-off. |

A sample's id (what scenes store, `TrackUnit.sample`) is its tag (project
letter and track) and number: `tag << 14 | number`; without a tag, the number
alone. The card's recordings are a sorted list of ids (`sampleIds`, up to 5000
in RAM2), so SHIFT+LEFT/RIGHT steps through them in the order of their names
(wrapping): from a track's sample, the next names are the same project and
track's, then the project's other tracks', then other projects' (older
`NNNN.wav` ones come first); an empty track starts from the first (or last)
of its own in the loaded project. (The `order` field, recording order, isn't
used for this any more.)

## The rule: no file-system changes while the transport runs

Creating, resizing, deleting or renaming files stalls the card for hundreds of
ms to seconds and starves the streams. So:

* **Pool**: `POOL_SIZE` = 24 empty sample files (each 22.6 MB = 32 bars at
  60 BPM, `MAX_REC_FRAMES`, ~540 MB; fewer if the card hasn't the space),
  made ahead of time and refilled while stopped (run out while playing, a
  recording makes its own, stalling the card ~0.7 s: dropouts). A card whose free
  space is in pieces (no 21 MB in one run: preallocating fails) grows one a chunk
  at a time instead, while stopped (`growPoolFile()`); only a write failing means
  the card is full. One grown part way (power off) is removed at the next boot. They are named from the lowest free numbers (`DATA/0001.DAT` …
  `0008.DAT`, never ever higher ones: a recording's file is renamed into
  `SAMPLES` anyway, which frees its number). A card with more of them, or
  numbered higher, is brought down to those at boot (the extra ones removed).
  A recording takes the lowest-numbered one. The next pool file is kept
  **open** (`poolNext`) so starting a recording costs no SD access.
  Only if the pool runs out while playing is a file created on the spot
  (logged as `no recording space left: creating … while playing`; ~0.7 s
  stall — this was the cause of the big dropouts seen on hardware with a pool
  of 4; 8 is a compromise on card space).
* Finished samples are **trimmed** to their length the next time the
  transport stops.
* Edits' small writes (a track's unit, a scene's block, the list; `smallWriteDue()`) go at once while stopped, and while playing one every 2 s at most (the streams topped up first): each is a sector and its file's directory entry, and a run of them (a held arrow on a cell) kept the card busy long enough for a stream's read to time out (1 s), every track running dry.
* Unit files, sample headers and `scenes.dat` blocks are written in place
  (512 bytes), and only when the playback buffers are topped up
  (`storageMayWrite()` / `streamsTopped()`).
* Legacy per-track `trackN.wav` files are migrated at boot (recordings become
  samples, empty ones pool files).

## Recording

* `recordPress(t)` on an empty track: starts on the bar line just passed if
  pressed within `START_GRACE_FRAMES` (~100 ms) of it (read back from the input
  history, `INPUT_FRAMES` ~560 ms; a resampling: from the mix history,
  `MIX_FRAMES` ~110 ms, kept always and copied into the input history then),
  otherwise waits for the next bar line (`WaitBar`). Stopped: the
  transport starts and recording begins on bar 1.
* Recordings are shifted by `LATENCY_FRAMES` (153, measured round trip).
* **The tempo may change while recording** (by hand, tap tempo): the
  interrupt keeps the clock's tempo marks from the recording's first bar line
  (`recording.marks`: at each change, the transport sample, the beat position
  there and the samples per beat; up to 32). The clip is written as it comes
  (input sample `startSample + k` is frame k, no stretching). The marks say
  where its bars fall: the bars it's stopped at count the clock's beats, its
  length is the input from its first bar line to its last, and a queued
  recording starts on the input sample of the end's bar line. It plays at its
  **average tempo** (its `spbNative` = its length / its beats), so it keeps in
  step with the clock over the whole loop, while its bars drift inside it.
  Each bar line's frame is kept in its header (see Files) and exported as
  Ableton warp markers (beat 4·b at that frame), so Live plays every bar at
  the tempo it was played at (`recBeatsAt()`, `recFramesAtBeats()`,
  `recBarFrames()` in storage.cpp; the simulator checks a 4-bar take with
  changes to 100 and 140 BPM). With no change, nothing differs from before
  and no bar lines are stored.
* Stop: the loop is whole bars. `targetBars()`: if stopped within
  `SNAP_THRESHOLD_MS` (100 ms) after a bar line it ends there (trimmed),
  otherwise it carries on to the end of the current bar (`Finishing`).
  Longest: 32 bars at 60 BPM and over, 16 bars below (`maxBarsNow()`: 16 bars at 30 BPM still fit a file).
* Playback of the new loop is gapless: the loop's beginning is copied into the
  track's ring while recording, so it can play the moment the loop wraps
  (`armRecordedLoop`).
* **Queued recording**: pressing record on another empty track while one
  records stops the current one and queues the new one; it starts exactly
  where the first ends (same sample, from the input history if needed —
  up to `INPUT_FRAMES - 2 * CHUNK_FRAMES` behind). Its file is taken at queue
  time.
* **Resampling** (`recordPress(t, true)`, B+A on an empty track, offered only
  while a clip is playing unmuted): records the
  app's output instead of the input — the engine writes each output frame
  into `inputRing` while it's on (`recording.resample`), no latency shift. The
  master volume isn't in it: neither the playing tracks (with their own
  volume, balance and filters) nor the audio input are scaled by it.
  Always starts on a bar line (the history before the press holds input). A
  recording queued behind one of the other kind starts on the next bar line
  instead of where it ends. Stopped: the other playing tracks go quiet where
  the loop ends (`silencedTracks` from `silenceFrom`, in the interrupt; each
  track's bit clears at its next clip switch, all on transport stop; a muted
  clip carried into the new scene is cleared by `hearAgain()`), so the
  new loop takes over from what it recorded. Saved: `takeResampled()`
  reports it once, and the app makes the new scene (scenes.md).
* **Cancel** (`cancelRecording(t)`, SHIFT+A): stops a recording at once,
  running or finishing, and throws it away: the track is empty again and its
  file goes back to the pool (no header was written, so it's an empty pool
  file again; nothing is deleted while the transport runs). A queued
  recording then starts from the next bar line.
* The pre-roll (the 128 input frames before the first one) is copied from
  the input history once recording is under way and written after the
  loop's frames when it finishes.
* Writes are 16 KB chunks aligned to 16 KB file offsets (the first one is
  shorter because audio starts at byte 512).
* **Overruns**: if the card falls so far behind that the input history
  overflows, the lost stretch is skipped and remembered as a gap; gaps are
  written as silence when the card has time, always before the recording
  finishes (never left as old card data, which played back as noise).
  Logged as `recording fell behind (...)`.
* While recording, the live waveform's scale shows the room as powers of two
  (1, 2, 4, 8, 16, 32 bars); once stopped it shows the real length.

## Track units, clipboard

* `unitOf(t)` gives a track's unit (a change on its way counts);
  `setTrackUnit(t, u)` applies one (scenes use it).
* Clipboard: SHIFT+A cuts a track's unit (the sample stays on the card) or
  pastes it onto an empty track, keeping its alignment.
* `trackChanged(t)` marks the unit file dirty and lets the current scene
  follow (not while a scene is being applied: `applyingUnit`).

## Changing cards

Cards can be swapped while the clock is stopped and nothing records: twice
a second loop() asks the card for its status (`cardResponds()`, CMD13,
microseconds); one taken out (or another put in, which doesn't answer to the
old one's address) is noticed, "INSERT AN SD CARD" is shown until a card
answers (`waitForCard()`), and everything is read from it as after storage
mode (`reloadFromCard()`: projects, samples, the session; a card without
/L7 gets a fresh one). Edits not yet written to the old card when it was
taken out are lost. At a start with no card: the same screen, then the
start goes on. Storage mode starts the card again on entry and follows
swaps while open (usb_drive.cpp).
