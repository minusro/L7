# Controls and screen

M8 keys: arrows, SHIFT, PLAY (Start), OPT (= **B**), EDIT (= **A**), power.
Keys are on/off only (no pressure). The full key list is the header comment of
`L7.ino`; this page adds the details behind it.

## Keys

| Keys | Action |
|---|---|
| SHIFT and B with the arrows | Exclusive, for the arrows and the looks (not the action button): the one pressed last is the arrows' modifier (its arrow actions, its highlights); let go, the other one, if still held, takes over again (`arrowModifier()` in input.cpp) |
| UP/DOWN | Select row: tracks 7 (top) down to 1, then the status row (no wrapping); starts on track 1. A held arrow (repeating) stops at the top or bottom row: only a fresh press there switches. Any arrow off an edge switches once let go, or, still held, after 0.6 s (`SWITCH_HOLD_MS`); held on, it does nothing more (no repeats on the other screen) until let go. UP on track 7 or DOWN on the status row (a fresh press) opens the menu once let go (landing on its bottom item / top card row); in the menu, UP on the top card row (A–D) or DOWN on the list's last item goes back at once, on the press (while that arrow is held, the looper's edge line on the edge it came in by; the arrow doing nothing more until let go) (landing on the status row / track 1, at the column that row was last left on; with no project loaded: a new one in the first empty slot, the menu's selection staying where it was, as A there). (The notes screen, ui.h, isn't reached for now: every edge leads between main and the menu.) |
| LEFT/RIGHT | Select cell: waveform, filter, volume (status row: scene, clock, tempo; UP/DOWN between the tracks keeps the column, across empty tracks too; the tracks and the status row each remember their own: going to the other, the column it was last left on (the first time: the nearest, the scene cell below the waveform)); LEFT on a row's first cell or RIGHT on its last (a fresh press, not a held arrow repeating) opens the menu, to the looper's left, once let go (the clock goes on); in the menu, RIGHT off its right edge (a card row's right end, or on a list item) goes back at once, on the press (with no project loaded: a new one in the first empty slot) |
| LEFT + RIGHT held (0.3 s, `LR_HOLD_MS`) | Switch screens from anywhere: the menu opens, or closes (the looper's selection as it was; with no project loaded: a new one in the first empty slot; with every slot full: nothing; a project loaded from the menu still on its way: once it has come in). Only when the two were pressed within 200 ms of each other (`LR_WINDOW_MS`), nothing else held; the second one's press doesn't move the selection (it steps back where the first one moved it), and the looper's selection frame hidden while they're held; once switched, they do nothing more until both are let go (`switchHold()` in input.cpp) |
| A | Empty track: record / stop (another track recording: stop it, queue this one; the waveform cell is selected). A recording starts (or is queued) on the press, as stopping or cancelling one does. Full track: mute/unmute; **swipe**: A still held, UP / DOWN (each tap, and a held one's repeats) step a track up / down (wrapping from the top track to the bottom one and back, never onto the status row) and give each track with a clip stepped onto the start track's new mute (empty ones stepped over as they are); back round on the start track it stops there (a held arrow's repeats too). The other way from the first step undoes, a step at a time (each track's mute as it was when A was pressed; stopping back on the start, its own press kept; nothing further that way). Status row: the next scene on the scene cell, once A is let go (stopped: the clock started instead, the scene as it is; fewer than two scenes: nothing, the button grey) (1 … N, then round to 1; from N+1* or 0* to 1 too: neither is stepped onto; `sceneNext()`; as SHIFT+UP: on the next bar line while playing; icon: two small play triangles a block apart, a block right of centre), SHIFT+A there duplicates the scene (as SHIFT + B twice; icon: a + in a checkered square); A again with SHIFT still held clears the copy's tracks, its tempo kept (`sceneClear()`; icon: the checkered square alone); play / stop on the clock cell (icon play or stop; SHIFT+A as SHIFT+START), tap tempo on the tempo cell (B+A, on any of the status row's cells: the metronome on / off, the button showing the metronome while B is held there with no arrow (off, a project with no clips, none on its tracks or in any of its scenes, still clicks while the EMPTY PROJECT CLICK setting is on; an older session's auto: off, the setting doing the rest); icon: four beat dots, the first raised (the bar's), 10×10 blocks, crossed out while it would click with the clock running; SHIFT+A: **audio follow** on / off, playback.md (while on, B+DOWN halves the tempo and B+UP doubles it, the beat kept theirs; following any external clock, B+LEFT/RIGHT on the tempo cell set the clock's offset from it); icon: a jack plug coming in from the right under an arrow pointing in, 10×10 blocks, crossed out while it's on) |
| B twice | Reset the current cell (whole loop / filter open / unity, centre; the clock cell: master volume 100%, balance centred; the tempo cell: the current scene's saved tempo, the one it was made at or its latest recording's, if it has one) |
| SHIFT + B twice | Duplicate the scene |
| B (held) | On a cell it adjusts (B + arrows): the action button shows four small arrows round a small +, black on the accent colour; while an arrow is down (adjusting), or A is held with B, the pressed look, dark grey with the icon in the accent colour. A does nothing then (B+A on a cell: kept for finer adjusting later). On the tempo cell (no arrow down) the button shows the metronome and B + A goes to its next setting (see A, the status row). On an empty track (any cell) the button shows resample (the record dot with a plus) and B + A **resamples** (on the press, as recording; with no clip unmuted too: it records the input as heard): records the app's output (everything heard) from the next bar line, queued like a recording; when it's saved it moves to a new scene, on track 1 (scenes.md). Otherwise B + A does nothing (SHIFT+B+A: the scene clipboard, below). B then A held on a track (A pressed while B is held), any cell: no selection frame meanwhile (`optThenEdit()`); on a clip its waveform cell shows as edited (the range in the accent colour) whichever cell is selected, the others not, and the selection stays where it is. B + A on a clip, any of its cells (A pressed while B is held): its **fine rotate** (two parts, kept apart: a tap's quarter beats, the **step offset** (RIGHT earlier, LEFT later: the grid moves the arrow's way), shown as the range, start point, playhead and bar lines moved left over the waveform, exported as the clip's loop start and start moved back, wrapping round, a range then across the loop's end exported doubled; and a hold's ms, the **ms offset**, shown as the waveform turned, exported as before; the steps kept in the high 16 bits of the unit's version, `TrackUnit::steps`, older units 0 there): the clip turned later or earlier, its audio as it was (TrackUnit's `rotate`, frames, saved in the scene and the track's unit; `rotateTrack()`): RIGHT / LEFT later / earlier: a tap (let go before the arrows' repeats start, REPEAT_DELAY_MS) a quarter beat, on letting go; held, a repeat (every REPEAT_PERIOD_MS) five of 1 ms, five of 2, five of 4, then 10 ms each, instead; reaching none (or passing it, either way) it stops there, the held arrow's steps too (a fresh press goes on); LEFT and RIGHT both held: back to none; B twice (the range reset) too. While the keys are held the waveform drawn (turned as far right) and the ms shown follow each step; what's heard follows at each quarter beat crossing while playing (`serviceRotate()`), and once a key of the combo (B, A or the arrow) is let go: at once while stopped; playing, queued as a range is (`queueRange()`): the old range plays on, from the buffer, up to the first quarter beat the stream hadn't buffered yet, the new place read after it, so it's switched to only once its data is in (a whole buffer, ~0.35 s, ahead of where it's heard); meanwhile the tempo cell shows it in ms (the tag MS, in the accent colour; the number white for 100 ms as a held arrow's ms steps start, `clipRotateFlash()`; a tap's quarter beat: the start point solid white for 75 ms instead; past half the loop: as earlier; 10 s and more: seconds, the tag S). Another recording on the track (SHIFT+LEFT/RIGHT, a new one): not turned. In the Ableton export: the whole loop, its clip's start marker moved back by it (Live's looping wraps the audio); a range inside the loop, every warp marker's audio moved by it (ableton.cpp). B + A + UP/DOWN on a track with a clip, from any of its cells (A pressed while B is held; A first: a swipe), **moves it** up / down (its panel shown in the accent colour, up and down arrows on it in black): the track in its way takes its place (its clip, range, mute, filter, volume, balance; ), wrapping round the 7 (UP on track 7: to track 1); while playing on the next quarter beat after the lead, the clip in step with the clock (no gap); the selection goes with it (`swapTracks()` in storage.cpp). Not with a recording on (or queued for) either |
| A or B (menu, on a project slot) | At once, on the press: load its project (playing: at the next bar line, as a scene change; its tracks start over from their 1.1.1 positions there and the clock reads 1.1.1; a project with no clips, a new one too: at once, the clock started again from 1.1.1 (`loadFromMenu()`); stopped: it stays stopped, ready to play) the menu staying open (icon: the small arrow right; once loaded, held on: the menu closes too after 0.6 s, `menuHold()` in input.cpp; the clock stopped: it starts too, as START). While it's held its card shows as the loaded one, steady; once let go, until the new project has come in (playing: its switch point, the next bar line), its card flashes every eighth (loaded on the first half of each beat, so on at the switch, N.1.1; a project's outline on the second; `menuNoteLoad()`, `shownLoaded()` in ui_menu.cpp), then stays loaded. The one before shows as not loaded from the press on, but keeps the play icon (its letter 2 blocks left for it) until the switch, when the new one takes it (`playingCard()`). An empty slot: a new, empty project there, opened once let go (the menu closes, on track 1's waveform cell, the status row's kept cell the clock cell: DOWN goes to it; icon: the asterisk). On the loaded project's card: close the menu once let go, back to the looper (icon: the small arrow right). Back from the loaded project's card, the clock cell is selected. On either, held 0.6 s instead: the same then, without letting go, and the clock started if stopped (`openCard()`, `menuHold()`). While a project loaded here is on its way (playing: until its switch point, the next bar line), the menu can't be left: no edge leads out, and closing it (A on its card again, or holding) waits until it has come in, then happens by itself (`closeToLooper()` in input.cpp, `menuLoadPending()`). (With SHIFT, and on the list's items: once let go.) Loading not while recording |
| SHIFT + A or B (menu, on a slot) | On a project, held 1 s (its card wiping away from the left meanwhile; SHIFT or the action button let go sooner: nothing, the countdown cancelled, SHIFT pressed again not resuming it; `menuCutProgress()`; the hold through, before the cut itself: the card as an empty slot's, its outline and letter white for 100 ms (`menuCutFlash()`)), or on an empty slot once let go: cut its project to the project clipboard (the loaded one: its slot empties and an empty dummy project is loaded, for now), or paste the clipboard into an empty slot. A project with no clips is only emptied, the clipboard keeping what it had (so paste needs a project with clips on it). Not while recording |
| SHIFT + A | Cut the track to the clipboard / paste onto an empty track / on a recording (or queued) track: cancel it at once, the recording thrown away (its file back to the pool; a queued one starts from the next bar). Icon: X |
| SHIFT + LEFT/RIGHT | On a track (any of its cells; while SHIFT is held the selected cell keeps its frame (grey on the filter or volume cell) and the waveform cell shows the sample switch whichever cell is selected (`sampleSwitchShown()`): its frame in the accent colour, an arrow out of each side, and a label inside the frame: the sample's tempo (to a tenth), its file name and its place among all samples, X/N ("92.6 A013 13/24") (`sampleLabel()`; an empty track: none), black on an accent-coloured box a block round the text (the name and number dark grey for 100 ms as the sample is stepped), centred, its bottom row the bottom border's): previous / next sample in the order of their names (wraps; gapless; held, the repeats stop before the letter changes: right, on the letter's last, A009 before B001; left, on its first, A001): the same project and track's first, then the project's other tracks', then other projects' (storage.md); on an empty track, LEFT the loaded project's sample last stepped to or recorded (`touchedSample`, kept per project in the session), RIGHT the one after it (none yet: its own first / last); the selection stays where it is. Silent recordings (every sample within 256 of each other: silence, a constant level, a little noise; `EMPTY_SPAN`) are stepped onto like any other; DELETE UNUSED SAMPLES removes them |
| SHIFT + LEFT/RIGHT (status row) | Playing: nudged while held, as Live's nudge buttons — RIGHT faster, LEFT slower, by 1% at first and 3% more a second, at most 8% (in 0.25% steps). Our own clock: its tempo, set again once let go (the shift in phase stays), the tempo cell showing the nudged tempo in the accent colour meanwhile. Following an external clock: its offset moved as far as the nudge would have moved the clock (RIGHT earlier), the follower taking ours there; it stays once let go; the offset shown meanwhile, and for 1 s after (`nudgeService()` in input.cpp) |
| B + LEFT/RIGHT, B + UP/DOWN (tempo cell, following an external clock) | LEFT/RIGHT: our clock's offset from it, 10 ms a press or repeat, RIGHT later (L7's material plays later), LEFT earlier, within ±250 ms; each source its own, 0 by default, saved in the session (`offmidi=`, `offusb=`, `offaudio=`); both together: back to 0; while held, and for 1 s after it last changed, the tempo cell shows it (e.g. +20, the tag MS) in the accent colour (`syncOffsetMs`, `syncOffsetChangedMs` in midi_in.h). UP/DOWN: the tempo doubled / halved (fresh presses; within 30–240 BPM): audio follow's (playback.md), or a MIDI clock's taken times that (ours restarting on their next beat that fits; `midiScale()`) |
| SHIFT + UP/DOWN | Newer / older scene (see scenes.md); B + UP/DOWN does the same on the status row's scene cell (triple taps and holding B included) |
| SHIFT + UP/DOWN three quick taps (each within 0.2 s, `TRIPLE_TAP_MS`; no hold) | To N+1\* / 0\* (the first two step as ever) |
| B, SHIFT, A / SHIFT, B, A | Paste scene (B first) / cut scene (SHIFT first; a scene with no clips on its tracks is removed but doesn't replace the clipboard; cutting 0* empties the clipboard, 0* staying; pasting with the clipboard empty inserts an empty scene, the icon then SCENE_CLEAR, as SHIFT+A's second press on the scene cell) |
| PLAY | Start from 1.1.1 / stop |
| SHIFT + PLAY (or SHIFT + A on status) | Stopped: resume from the beat the clock last stopped in (`transportResumeBeat()`, the clock reading it, each track where it would be then, as a MIDI Continue; a project loaded since: 1.1.1); running: restart from 1.1.1 |

Tap tempo (A on the status row): the tempo follows the taps, each tap in a
series refining it (a least-squares fit of every tap since the series began,
not only the last few; a pause over 1.1 s or another key starts a new one; tapped, 60 BPM at least); with the
clock stopped, the 5th tap starts it from 1.1.1 (that tap not in the estimate: a fresh one starts from it) (running: no jump, but from the 3rd tap on the clock is eased onto the taps' bar, the run's first tap its beat one: PHASE_RATE, 6%, faster or slower until caught up, `phaseAlign()` / `phaseService()`).

### B + arrows on the waveform (loop range)

* LEFT/RIGHT: move the start on a grid — clips ≤ 8 bars: 1 beat; ≤ 16 bars:
  half a bar; longer: a bar; a range of the whole loop moves on the start
  position's own grid (`startGrid()`: half bars on clips ≤ 8 bars, bars on longer ones), so
  every press moves the start position. Off-grid starts snap to the next grid point.
  The start position (where 1.1.1 plays from) is then the range's first half
  bar or bar line on clips ≤ 8 bars, its first bar line on longer ones
  (playback.md).
* Held, LEFT/RIGHT step on (a step a repeat), on past the clip's edges (the range then straddles the loop's end; no stopping, no jumping). No double taps on the arrows.
* UP/DOWN: length steps 1/4, 1/2, 3/4, 1, 2, 3, 4, 5, 6 … bars (no 1 1/2).
* The start stays when the length changes.

Other cells with B + arrows: filter (LEFT/RIGHT move, UP/DOWN width; width
scales from the edge at the edge; the track's level compensated for what the
filters take away: `filterCompOf()`, from the clip's spectrum profile (storage.md),
the gain bringing the filtered clip back to its unfiltered energy, x1 with
the filters open or not measured yet, at most +12 dB `FILTER_COMP_MAX`, then half of that in dB,
`FILTER_COMP_STRENGTH` (so at most +6 dB); applied before the mix,
`Track::comp`, in float: the track's own headroom unlimited, the master
limiter catching the mix, playback.md; the volume cell not showing it;
exported in the clip's gain), volume (UP/DOWN: 0–10, each step a half line, on the clip's own scale: the
top step plays it peaking at 0 dBFS, its unity step — where it starts — plays it as
recorded, as many 1.875 dB steps below the top as its peak is below 0 dBFS, rounded
up, the step just below the top taking what's left; 1.875 dB steps below unity (20 in all, unity 16; shown two to a half line, an odd step's last half dotted, every other pixel row lit, the meter lighting it the same way: none lit only when off; saved volumes from before, with half as many steps, are not converted); 0
off; a clip peaking under ~-48 dBFS counts as peaking at 0 dBFS. The track keeps
its volume as steps from unity, so another clip plays at its own level as
recorded. Its meter: the top half at 0 dBFS. `volumeStepOf()` in engine.cpp; the
clip's peak is kept in its WAV header, older ones' taken from their overview) and balance (while B is held on it: its level lines light grey, the meter in the accent colour; stopped or muted, no meter: the level all in the accent colour; LEFT/RIGHT: ±20, two steps a half line, an odd one dotting it; each step moves the
other channel's level by a half line, so every press shows; all the way one side, that way again: the volume up a step; UP at the top step, panned: the balance a step back to the centre),
tempo (LEFT/RIGHT ±0.1, UP/DOWN ±1 to the nearest integer; 60–240 BPM),
the clock cell: the master volume and balance, each project's own (new ones: 100 %, centred) (UP/DOWN the volume a step, LEFT/RIGHT the balance, ±22, all the way: the other side silent; past it, the volume up a step; UP at full volume, panned: the balance a step back; B twice: back to 100% and centred, as B twice resets any cell; saved in the session as `out=` and `pan=`, older `gain=`, `level=`/`balance=` and `volume=` converted).
**Branch `transpose`:** no master balance (always centred, whatever a project or the session saved); B+LEFT/RIGHT on the clock cell **transpose** every clip a semitone down / up (-12 to +12, stopping there; `stepTranspose()`, engine.h `transpose()`), each project's own (new ones: 0; kept with its master volume in the scene list, `MASTER_KEPT_T`, scenes.cpp; B twice resets the volume only). The cell shows it in the master volume's place from the first such press on, while B stays held (that first press only shows it; the ones after, while it's shown, step it): the semitones and the keys a clip recorded in C major / A minor is in then ("0 CM Am", "+2 DM Bm", "-1 BM G#m", "+12 CM Am"), in the accent colour, centred (`drawTranspose()`, ui_status.cpp); B+UP/DOWN step the volume and show it again, so holding B both can be switched between; B let go: the clock again, and B pressed again starts on the volume (`clockTransposeShown()`, input.cpp).

Timing constants (input.cpp): key repeat after 200 ms, every 50 ms;
double tap within 200 ms (100 ms was too short); edge-jump hold 350 ms.

## Screen

320×240, no frame buffer: everything is drawn over its own background and
only what changed is redrawn (`uiGeneration` forces a full redraw, e.g. after
the menu or splash). 8 rows: 7 tracks of 30 px from the top of the screen, a 4 px (two-block) gap,
then the status row (y 214–239, to the screen's bottom edge, its cells framed all round); cells waveform | filter | volume | button (square). Columns:
waveform x 0–187, filter 186–245, volume 244–291, then a block's space
before the buttons (x 294–319); the status row's four cells share
x 0–291 (menu x 0–17, scene 18–119, clock 118–211, tempo 210–291). Cells share a one-block border
with their neighbours (left, right, above and below; a cell only shares a
side with one right next to it): the selection frame is drawn there (`borderAt()` in ui.cpp), so
content uses the cell's full size.

The rows draw the tracks from a copy of their looks (`shownTrack()`,
`followTracks()` in ui.cpp), not the tracks themselves: while a change is on
its way to any track (a scene's, a project's, a move; from its request until
its switch point has passed: some of a track's data changes ahead of that, as
the stream takes the new clip on), the tracks it's on its way to keep their
looks; once none is on its way, they all take the new ones together and their
rows (cells and buttons) are redrawn in that same pass. So the old scene's
waveforms, filters, volumes and badges go and the new one's come at one
moment; what's the same in both stays. The playheads follow the range shown
(the old clip's until the switch).

Style (after Elektron's screens): seven colours (`colors.h`) — black (`BG`),
17% grey (`DARK`: background detail — outside the loop range, unlit volume lines, muted volume lines and filters), 44% grey
(`DIM`: inactive — muted clips, idle icons and text; filter fills, the selection frame while B is held), light grey (`LIGHT`, 81%: unselected waveforms, labels, selected fills and lines, the selection frame), white (`INK`: active,
selected) and the accent (`ACCENT`: the loaded project's colour, green turquoise 48/230/170 before one is loaded; `ACCENT_DARK` at half brightness, light grey's role while editing: recording
and a scene change on its way). Everything sits on a grid of 2×2-pixel blocks
(`PX`), a 160×120 screen of chunky pixels. Selection: a light grey frame on the
selected cell only (grey while B is held, with or without other keys:
adjusting; white while only arrows are held and the last press moved the
selection: not at an edge). An empty track (no clip, not recording) has its three cells too,
all empty for now (its filter and mixer cells as while recording) (borders shared with the rows above and below are drawn by place on the screen); all the selected track's cells take their selected look
(the frame stays on the selected one, and B's editing look too), on a dark grey ground
(`rowGround()`): a rectangle as tall as the frame (its band and the block below; shared border
rows go dark grey when either row is selected), the screen's whole width, under the button
too (round its panel and badges); the status row's ground the same when it's selected (from the scene cell's left edge to the tempo cell's right one, all its corners cut a block, the selection frame's too; but only its
selected cell takes the selected look); anything dark grey on it is drawn black instead (a
muted clip's filter fill and volume level, its waveform outside the range). The selected track's button gets a 50% grey panel behind its number (from a block in to a block short of the screen's right edge,
the button's height: two blocks of border above, left and below the 7×9
badge; its bottom left corner cut a block; the accent colour while A is held, with the
action button, showing just the number then, in black).
None while the status row is selected. The status
button (the action button) is the accent colour with black icons (dark grey with icons in the accent colour while A is held; grey with a black icon, held or not, when its action can't act now: paste with the clipboard empty, resample with nothing playing, ...), as tall as the status cells, a block in from the left like the track panels, its top left and bottom left corners cut (a block each). On a track with a clip its icon is a speaker: crossed out while the track plays (A mutes it; a block right of the other), with sound waves while it's muted (A unmutes it).
A recording track's waveform area is in the accent colour (a block of black between it and the cell's border), the waveform growing on it in white, its bar lines in the dark accent.

* Waveform (`ui_wave.cpp`): 90 columns, inside a block of space within
  the frame (drawn in pixels, not blocks: 180 pixel columns, a 2-pixel
  centre line, the peaks up to 11 pixels each way, symmetric; square-root scale); light grey inside the loop range (white on the selected track), 50% grey outside (muted:
  50% grey range, dark grey outside). On every track (recording too), a black line the
  waveform's height, a block wide, just before the start of each bar but the first (on the
  same column edges as the range, so the range's colour stops at them). The
  start position, on every track: a dotted line the waveform's height (a block wide, a checkerboard of 1-pixel squares in white and black, over the waveform, while editing the range too; in the column a bar line there would take, so on a bar start it sits on the bar line). While B
  is held on the selected waveform cell, the range is in the accent colour,
  muted or not. Playheads are accent-coloured lines, a block taller than the waveform
  each way (white while the
  range is in the accent colour); on muted clips black lines cutting through
  the waveform. A
  recording's record head inverts its column.
* Filter (`ui_filter.cpp`): inside a block of space within the frame, the
  response filled from the curve down, under a
  line 2 pixels thick, the curve drawn in pixels (not blocks). Fill / line: grey / light grey;
  the selected track: light grey / white; muted: dark grey, no line; B held on it
  (muted or not): the dark accent / the accent colour.
* Volume (`ui_mix.cpp`): 5 straight vertical lines a side, every other
  column (a column short of the cell's edges), longer further out, each two
  1-pixel halves (10 a side, lit from the inside out). A channel's level in
  halves is the volume step minus its balance cut (one per step of either);
  the meter lights them by the half too. Up to
  the level / the outer lines: grey / dark grey; the selected track: light grey / grey;
  muted: dark grey / black. The meter: white. B held on it (muted or not, other keys too):
  the level in the accent colour, the outer lines grey, the meter still white over them (unmuted).
* Editing (B held on the selected cell, with other keys or not, so B + arrows change it): white turns to the accent colour and light grey to the
  dark accent (`ACCENT_DARK`, the same for the filter fill and the volume
  level): the loop range, the filter line and fill, the volume meter and
  level (`editingCell()` in ui.h).
* Icons (`ui_buttons.cpp`): bitmaps of blocks; "TAP" in the pixel font, condensed (T and A touching), plain black letters, their bottom row left out (4 rows, once, centred in the button; a block lower while A is held). Cut:
  an arrow pointing up from a line below it; paste: an arrow pointing down to
  the line; the scene versions the same with a checkered square right round them.
* Text (`ui_font.cpp`): a 3×5 pixel font (upper case, digits, a few signs;
  the splash's lower case and ©) and tags (plain / outlined / inverted).
  An arrow held that switches screens once let go (any of the four, off an edge): on the looper, the selected track or cell shown as not selected meanwhile (no frame, ground, panel, white or accent looks: `shownSelected()`, ui.h), and a line along the edge's whole length, a block wide, grey, light grey for its first 50 ms (the arrow just pressed) (both screens alike), drawn along the screen's edge that way, in the menu too (over its corner logo): gone again if let go without switching (`drawEdgeLine()`, ui.cpp).
  Status row (labels 50% grey, light grey on the selected cell): the scene cell, from the screen's left edge
  (an inverted SCN tag with the scene position,
  flashing while a change waits; both white for 100 ms once another scene is selected, stepped to or come in), then the clock cell (the clock
  centred), then the tempo cell (the tempo followed by an inverted BPM tag),
  then the button. In the accent colour: the scene's tag
  and number while SHIFT is held, or B alone on the scene cell; the tempo and
  its tag while B alone is held on its cell. The clock: stopped, as the scene's and tempo's labels (grey; light grey on the selected cell); running, 50% grey with
  light grey on each beat's first step (selected: light grey, white on the
  first step; while the metronome clicks, the accent colour on each beat's first
  step instead), the accent colour on 1.1.1; before it a small play icon, in
  the accent colour while it runs; while the metronome is on (it clicks, or would with the clock
  running), two grey dots 2 × 2 blocks a block in from the cell's right inner edge, one over the other a block
  apart: while the clock runs the top one white for 100 ms from each bar's first beat (X.1.1), the
  bottom one light grey from the other beats'. While B alone is held on the clock
  cell it shows the master volume and balance instead: 22 vertical lines across the
  cell (one per step 1–22, evenly ~2.0 dB apart, as the meter's: 16 100 % — the default, about three quarters of them lit —, 22 400 %, +12.04 dB; 0 off; saved volumes on the scales before converted by level;
  balance ±20), their upper halves the left channel's, the lower halves the right's:
  in the accent colour, as many as that channel's level (the volume less the balance away
  from it; none at 0), black after it; each half meters its channel (white, line 16
  0 dBFS — the master limiter holding it just under —, falling back from peaks), the
  output as it would be without the master limiter (one, on the summed mix) metered under it in grey (its
  peaks, the pre-volume mix through the master volume, `takeOutputPeaks()`'s raw
  ones, falling likewise): what the limiter takes off shows as grey lines past the
  white ones, also past the level's end,
  from silence each time it shows (`drawMasterVolume()` in ui_status.cpp).
* Track buttons: the track's number (tracks count from the bottom: 1 is
  the row just above the status row, 7 the first) — dark grey on an empty track (black when selected, on the panel); in a grey-outlined
  square on a muted one (number grey); in a square filled with the accent
  colour on one playing (number black). The recording (or queued) track shows
  its recording icons instead (small, in the accent colour; the record dot 5×5, while resampling the record dot with a plus). After a recording
  the selection stays on the track (`SELECT_NEXT_AFTER_RECORDING` in config.h,
  off for now, moves it on to the next empty track up).
* Colours: all in `colors.h`.
* Working on the look without the device: `tools/ui_preview` renders the real
  drawing code to PNGs (see build-and-test.md).
* Menu (`ui_menu.cpp`): the app starts where it was left (the session's `menu=`): in the looper, its
  selection as it was, or in the menu, on the loaded project's card (with the dummy project loaded:
  always the menu, on the first empty slot's), with the clock stopped. Opened with any arrow off the looper's edges (LEFT on a row's first cell, RIGHT on its
  last, UP on track 7, DOWN on the status row), it takes the whole screen; it has no
  action button (nothing in that place). Opening and leaving the menu never starts or stops the clock;
  exporting to Ableton and storage mode stop it first, and start it again (from 1.1.1) when done if it was running. On its items A and B both act
  (SHIFT with them: cut and paste); START starts / stops the clock there too (SHIFT+START: resume, as in the looper). A new project opens with the selection on track 1 (another project: the selection as it was). Loading a project, or making a new one, doesn't start the clock either
  (playing: the project comes in on the next bar line; one with no clips at once). On its items A
  runs the item's action when let go; B does nothing. The way out
  is loading a project (A on the loaded one: just back), or RIGHT off its right edge (on a card of the right column, or on a list item), LEFT off its left edge (on a card of the left column, or on a list item), UP off its top (on the top card row) or DOWN off its bottom (on the list's last item), once let go; with no project loaded those make a new one in the first empty slot (the menu's selection staying where it was) and go back (all slots full: nowhere to go); with the dummy
  project loaded, one has to be loaded or made first. Opening the menu
  with a project that has no clips at all (not recording) deletes it: its
  slot empties and the dummy project is loaded, that slot selected (however the menu was entered).
  The menu's ground is dark grey (`MENU_BG`), the whole screen's.
  Twelve project cards (three rows of four, 21×15 blocks, 3 apart across and 3 down, centred):
  rectangles with the bottom right corner cut diagonally (3 blocks), lettered
  A-L from the top row. Each slot has its colour (`PROJECT_COLORS`: twelve
  pastels, mint round to seafoam, picked by the author; the loaded project's is the
  app's accent colour, `ACCENT_DARK` at half its brightness; before one is
  loaded, the splash's turquoise). The loaded project's card is filled with
  it, its letter (the project's name) black; another
  project's is a thick outline (two blocks) in its colour, the letter in it too.
  While the clock runs, the playing project's card shows a small play icon two blocks right of its letter (both 2 blocks left of centre), solid black (another card, not filled: solid in its own project's colour; no beat flash): the loaded one's, or while another is on its way in, the one still heard. An empty slot is a grey outline, its letter in the slot's colour. In the bottom
  left corner, the logo small (full resolution, 55 × 26 px: the status row's height; a block
  in from the left edge, on the status row's line: `CORNER_LOGO_X/Y`), always
  in the colour the action button had for the item (`actionRestColor()`). In the top right
  corner, two blocks in, a tiny grey battery (11 × 7 blocks and a tip a block wide, 3 tall): its
  outline, a block of space, its fill in sevenths of its charge (90 % and up: full; charging, `board.batteryCharging()`, the fuel gauge's current
  flowing in (the charger's CHRG_STAT without it): its inside filled whole, a lightning bolt cut out of it) (`board.batteryPercent()`: the
  fuel gauge's state of charge while it runs, else from the charger's battery voltage, read
  every 5 s; always shown: with no reading, variant A too, full; at `BATTERY_LOW_PCT` (10 %) and under, not charging: red, `BATTERY_LOW`, in the storage mode screens too). The battery empty (`handleLowBattery()`, L7.ino, called from `handlePowerButton()`: watched wherever the power key is, the card and error screens and storage mode too): the gauge at `BATTERY_EMPTY_PCT` (3 %) or under with the voltage under 3.6 V too (a gauge wrong about its charge can't switch a full battery off), or the voltage under `BATTERY_EMPTY_MV` (3.3 V; `board.batteryMillivolts()`), not charging, at every reading for 15 s: the output muted, the screen black with BATTERY EMPTY in light grey at its centre, everything saved as the power key does (`saveAll()`), and off 2 s after the message went up. No voltage reading (variant A; the gauge not running and no charger answering): never. The settings popup (`menuSettings()`, app.h's settings, saved with the session: `monitor=`,
  `playnew=`, `nextfree=`, `emptyclick=`): over the menu, rising from SETTINGS (a small grey
  arrow down to its label, over its first S), grey all over, from four blocks under the screen's top (each corner cut: its block and the two next to it), centred; the menu's own selection frame (round SETTINGS) hidden while it's open; its items from
  the bottom up: MONITOR AUDIO IN (the input heard in the mix: the line out and USB 1-2;
  recorded either way), PLAY NEWLY RECORDED (off: a new clip comes in muted), SELECT NEXT FREE
  TRACK (on: as a recording's stop is pressed, or after a resampling once in its scene, the next empty track up is selected, none empty: the next muted one, `selectAfterRecording()`; off: the selection stays on the track just recorded), EMPTY PROJECT CLICK (the
  metronome, off, still clicks in a project with no clips), each ON or OFF right of its label; at the top a command, DELETE UNUSED SAMPLES: A or B empties the clip, scene and project clipboards, takes every silent recording off every scene of every project and off the tracks (their tracks emptied there), then deletes from the card those and every recording no project's scenes, the tracks now, the clip clipboard, the scene clipboard or the project clipboard use (the clock stopped first; `deleteUnusedSamples()`), a light grey bar the line's height growing over it as it goes, its label inverted, then the bar full with "DELETED N SAMPLES" (none: "DELETED NO SAMPLES") inverted on it, in its place for 2 s (or until another item is selected or the popup closes); then the item is DEFRAG SAMPLES (A or B: each recording in SAMPLES not in one piece on the card copied into a run of free space reserved whole and put in its place, `defragSamples()`, storage.md; the same bar, by bytes, then "DEFRAGGED N SAMPLES", "ALL IN ONE PIECE" (none in pieces: nothing done), or "DEFRAGGED N, M NO ROOM" when no free run was long enough for some, for 2 s likewise), and after that DELETE UNUSED SAMPLES again; the popup opens on DELETE
  (on at first; ON light grey, OFF dark grey). Its items' frames as the
  list's, two blocks of space round them (white selected; while A or B is held, dark grey, light grey for the press's first 100 ms). UP/DOWN go through it; A or B turns
  the item on / off at once, on the press (the action button: a tick); DOWN off its bottom item, UP off its top one (a fresh press, not a held one's repeats; the list's item above SETTINGS selected then),
  or LEFT / RIGHT, close it; no edge leads out of the menu while it's open (LEFT + RIGHT held
  still does, closing it). The items under it aren't drawn meanwhile.
  The help pages (`menuHelp()`, ui_help.cpp, drawn from help_slides.h: tools/help/make_help.py):
  12 pages over the whole screen, from HELP, on the page last shown. Each page: the menu's ground,
  a one-line title top left in the page's project colour (A-L by page), an action button icon
  left of it (in that colour too; not on the first page), under it down to the
  rule a black area holding one to three screenshots (full-size strips of the screen, numbered in blocky circles of that colour, their
  accent turned to its hue) with captions, two lines
  of text under a rule of that colour (the first page: the logo, HOW TO and three lines); then
  the page row (from x 8, the first page's too: its content left-aligned as the others'): a
  square each, 16 px apart, the pages seen filled in their colour, the others a grey outline, the shown one in
  its colour, two blocks wider each side, from the others' top down to the screen's bottom, with two blocks more space either side. LEFT / RIGHT turn the pages
  (held, repeating at half the usual rate, stopping at the ends); A or B go
  back to the menu; UP or DOWN too, and LEFT on the first page or RIGHT on the last (no wrapping), once let go (or held SWITCH_HOLD_MS), the edge line shown meanwhile. The pages seen and the last one shown are
  saved with the session (`helpseen=`, a bit each; `helppage=`).
  Left with A or B on a card (to the looper: the loaded one, a new project, or held after a
  load), the menu comes back on the loaded project's card, whichever edge it's opened from
  (`menuNoteLeave()`); left off an edge, it lands where that arrow leads, as ever.
  No mark for the
  way out (any edge, `menuLeavesOn()`); while an arrow is held that leaves it once let go,
  the selection frame is hidden. Under them
  a list, "EXPORT ABLETON SET" (in the loaded project's colour, selected or not; grey with nothing to export), "STORAGE MODE", "SETTINGS" (A or B, once let go: the settings popup, below) and "HELP" (A or B, once let go: the help pages, below; the action button a question mark), up to four in view at a time (scrolling once it has more; the last level with the logo; `MENU_EXPORT`... in ui.h). Export
  (the loaded project, if it has clips; on release) writes it as an Ableton
  Live Set to `/L7/EXPORTS/L7 A05 Project/` (ableton.h), its label showing "EXPORTING
  3/14" (samples copied, then the set) and then "SAVED AS L7 A05" ("SAVED AS" grey,
  the name in the project's colour) until the project changes (an edit,
  a recording, a scene cut / pasted / duplicated, the tempo; `projectEdits()`) or another one
  is loaded: closing the menu, storage mode and moving the selection leave it ("EXPORT
  FAILED" goes when the menu closes); while it shows,
  the export item's action button is greyed and A does nothing. Storage mode (A or B, on release):
  writes everything out, starts the card again (`cardRestart()`: another may have been put in
  since; none: "INSERT AN SD CARD" in the state's line, an empty card reader to the computer,
  until one is; checked twice a second, `cardResponds()`, a card taken out or swapped meanwhile:
  the computer told it's gone, then that the new one arrived; the computer connected but not asking
  about the drive for 3 s, its disk driver having given up on it: the USB connection dropped for
  300 ms, once per card, so it looks afresh), then shows the card to a computer over USB as a
  mounted drive (USB mass storage, see usb_drive.h; it mounts like a flash
  drive on macOS, Windows and Linux) under a grey screen with the title (the L7 logo,
  in the menu's corner place and size, in the same colour at all times):
  light grey until the computer is connected, then going round the hues; the
  connection's state under it in white, the hint in black (the messages that replace it, "EJECTED", "RESTARTING", too),
  all left-aligned with the menu's list ("STORAGE MODE"), the hint ("PRESS ANY KEY TO EXIT"; the messages
  replacing it in its place), the
  title at y 78, the state 32 px under it, the menu's battery in its place top right (dark grey), the hint on the screen's bottom line, level with the menu's HELP label (`menuHelpY()`; the status row's text, the corner logo's row), every line left-aligned with HELP's label (the list's edge);
  and the connection ("CONNECT A USB CABLE" / "WAITING FOR THE
  COMPUTER" / "CONNECTED"); ejecting the drive on the computer, or pressing any key,
  leaves it with "WAIT" ("EJECTED" after an eject): the app drops everything it knew of the card
  and reads it all again, as at a start (the computer may have changed any
  file), and the menu is back as it was. Four in
  view at a time (an item
  every 12 rows, the last place in the status row's); moving, the list scrolls so the item past the selection that way
  stays in view where there is one, never past its ends (no empty places);
  with four or fewer, from the top of the room: a box as wide as
  the longest label, centred, labels left-aligned, light grey (white when
  selected). The item's colour (the corner logo's): on a card, its
  slot's; on project-level items (export) the accent (grey, the label too, with
  nothing to export: no clips in the project's tracks or scenes, or the dummy
  project); on system-level ones (storage mode) light grey. The selected item's frame looks and behaves as the
  looper's cells': light grey, white while the arrows move it, grey while A
  is held (not B; on a card, an action button A or B held turns it to the project's
  colour), corners cut; round a card one block out (following its
  diagonal); round the list's box, three blocks out. On a card A loads (an empty
  slot: new); with SHIFT, cuts or pastes (nothing when it can't: recording, another copy
  under way, clipboard empty). LEFT/RIGHT go along a card row (not on to
  another; RIGHT or LEFT off its ends leaves the menu, as they do on a list item); UP/DOWN go card row
  to card row and on into the list (back up: to the column it came from, on
  the I–L row). Switching screens, each screen keeps its own selection, row
  and column (the menu's: a card or list item, or its status row; the
  looper's: its row and cell, the tracks and the status row each their own
  column). With LEFT+RIGHT or A on the loaded project's card it's where it was
  left. Off an edge it lands on the other screen's far edge, as if they wrapped
  round: UP/DOWN onto its bottom / top row at the column that row was left on
  (UP off track 1: the menu's last list item; DOWN off the status row: the A–D
  row, at the card column last selected; UP off the A–D row: the looper's
  status row; DOWN off the last list item: track 1), LEFT/RIGHT onto its right
  / left side in the row it was left on (LEFT off the looper: the menu's right
  column, D H L, a list item or its status row as it was; RIGHT off the menu:
  the looper's row's first cell; LEFT off the menu's left side: its last).
  `menuLand()` in ui_menu.cpp, `leaveMenu()` in input.cpp. The menu's
  selection is kept across power cycles; if it was open at power off it
  opens again at boot (DATA/SESSION.DAT).
* Splash (`ui_splash.cpp`): the "L7" logo (italic, the 7's right edge one
  45° line to a sharp corner, two equal cuts near the bottom; design options in
  `docs/design/`), drawn in full resolution from its shape (`drawL7()`, at any
  scale: 138×65 px here, 12 px right of the middle; the menu's corner: 55×26),
  fading in (0–0.5 s) while the L slides in from the left and the 7 from the
  right (from 600 px off: still about at the screen's edges once well lit;
  cubic ease-out, in place at 1 s), its hue going
  once round, with "© 2026 Daniel Stanciu" centred near the bottom in light grey, fading in (1.5–2 s) as it rises 8 px from level with the status row's text (where the clock's is) into place (cubic ease-out, in place at 2.5 s), in
  the app's 3×5 block font (2×2 px blocks; 7×7 ©). This intro (2.5 s) plays through
  first (`splashIntro()`); the startup work comes after it, everything still meanwhile
  (startup messages print under the logo), and the fade out (0.5 s) starts once that's
  done, not before 3.5 s.
* Headphones plugged in → speaker off (sense pin 22 < 300).
