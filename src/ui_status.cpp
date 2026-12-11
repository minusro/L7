// ui_status.cpp — the status row: menu icon, scene, clock and tempo (see ui.h)
#include "ui.h"
#include "input.h"
#include "audio_follow.h"
#include "midi_in.h"

// Status row, in the pixel font, each cell framed like the tracks' when the
// row is selected:
// The labels (the "SCN" and "BPM" tags, the scene's position, the tempo) are light grey,
// white on the selected cell (the clock's: grey, light grey selected).
//   first cell: the scene, an inverted "SCN" tag and its position "3/7" (the
//     empty scene "0/7" grey, light grey held; the copy after the last "*/7" its * accent, held white, its /7 then accent). Both in the
//     accent colour while SHIFT is held, or B alone on the cell: SHIFT or B +
//     UP/DOWN step through the scenes. The position flashes with the beat (the accent colour, then grey) while
//     another scene is selected but not there yet: SHIFT (or B) still held on
//     it, or the change waiting for its switch point. Selected, A (let go) goes to the
//     next scene (the clock as it is); SHIFT+A duplicates it (as SHIFT+B twice).
//   second cell: the clock (bar.beat.step), after a small play icon (the
//     accent colour while it runs), centred together: stopped, 1.1.1 as the
//     other labels (grey, light grey when selected); running, grey with light grey on each beat's
//     first step (selected: light grey, white on the first step), in the
//     accent colour on 1.1.1. Selected, A starts / stops the
//     clock (as START; SHIFT+A as SHIFT+START).
//   third cell: the tempo, followed by an inverted "BPM" tag (both in the
//     accent colour while B alone is held there: B + arrows change it). With
//     audio follow on (SHIFT+A there), the tempo flashes with the beat (black until
//     their beat is locked, then the accent colour; then as it was): the clock's
//     while it runs, else the one heard (none found yet: at the tempo shown).
// Text and tags are redrawn whole each pass (their boxes clear what was
// there); the frames only when they change.
static constexpr int32_t CLOCK_BARS = 256;        // the clock wraps from 256.4.4 to 1.1.1
static constexpr int INSET = 2 * PX;               // text from the cell's edges (inside the frame)
// The scene's contents sit against the row's left end and the tempo's
// against its right; on the Model:02 they come two blocks further in, which
// its wider screen has room for. (The cells' inner edges keep INSET.)
#if M8_MODEL == 1
static constexpr int EDGE_INSET = INSET;
#else
static constexpr int EDGE_INSET = INSET + 2 * PX;
#endif

// The status row's cells: the scene's, the clock's and the tempo's (ui.h).
static constexpr int STATUS_CELLS = TEMPO_CELL + 1;
static const Cell &statusCell(int cell) {
  return cell == TEMPO_CELL ? TEMPO_BOX : cell == CLOCK_CELL ? CLOCK_BOX : cell == SCENE_CELL ? SCENE_BOX : MENU_BOX;
}

// ---- The master volume and balance: in the clock cell while B alone is held
// on it (B + UP/DOWN: the volume, LEFT/RIGHT: the balance). A vertical line
// per step in every other column, centred across the cell inside the border's
// block of space: each line's upper half the left channel's, its lower half
// the right's, lit in the accent colour as many as that channel's level (the
// volume less the balance away from that side; none at 0), black after them.
// Each half meters its channel's output over them: white up to its level, on
// the same scale (MASTER_VOLUME_UNITY lines: 0 dBFS), falling at
// MV_FALL_DB_PER_S. Under it in grey, the output as it would be without the
// master limiter (likewise): what the limiter takes off shows as grey lines
// past the white ones.
// Shown again, it starts from silence.
static constexpr int MV_COLS = CLOCK_BOX.w / PX, MV_ROWS = STATUS_H / PX;   // 47 x 13, the border's included
static constexpr int MV_LINES = MASTER_VOLUME_MAX;                          // (a line per step above 0)
static constexpr int MV_LEFT = (MV_COLS - (2 * MV_LINES - 1)) / 2;          // the first line's column (centred: 2 ... 44)
static constexpr int MV_HALF = (MV_ROWS - 4 - 1) / 2;                       // rows 2-5 left, 7-10 right
static_assert(MV_LEFT >= 2, "the lines inside the border's block of space");
static constexpr float MV_FALL_DB_PER_S = 24;

FLASHMEM static void drawMasterVolume(bool full) {   // (flash: RAM1 is full)
  static uint16_t shown[MV_LINES][2];
  static float meterDb[2] = {-200, -200}, rawDb[2] = {-200, -200};
  static uint32_t lastMs = 0;
  auto &t = board.tft();
  const int top = rowTop(STATUS_ROW);
  float peak[2], raw[2];
  takeOutputPeaks(peak[0], peak[1], &raw[0], &raw[1]);
  if (full) peak[0] = peak[1] = raw[0] = raw[1] = 0;   // (what played while hidden: not shown)
  uint32_t now = millis();
  float fall = (now - lastMs) * (MV_FALL_DB_PER_S / 1000);
  lastMs = now;
  if (full) {
    t.fillRect(CLOCK_BOX.x + PX, top + PX, CLOCK_BOX.w - 2 * PX, STATUS_H - 2 * PX, rowGround(STATUS_ROW));   // (inside the border)
    meterDb[0] = meterDb[1] = rawDb[0] = rawDb[1] = -200;
  }
  auto lines = [](float db) { return db < -150 ? 0 : constrain((int)floorf(masterSteps(db) + 0.5f), 0, MV_LINES); };
  const int vol = masterVolume(), bal = masterBalance();
  const int levels[2] = {vol - max(0, bal), vol - max(0, -bal)};
  for (int ch = 0; ch < 2; ch++) {
    float db = peak[ch] > 0 ? 20 * log10f(peak[ch]) : -200.0f;
    meterDb[ch] = max(db, meterDb[ch] - fall);
    float rdb = raw[ch] > 0 ? 20 * log10f(raw[ch]) : -200.0f;
    rawDb[ch] = max(rdb, rawDb[ch] - fall);
    // (Line j: step j + 1's level, masterStepDb(j + 1) dB.)
    const int lit = lines(meterDb[ch]), rawLit = lines(rawDb[ch]);
    for (int j = 0; j < MV_LINES; j++) {
      bool inLevel = j < levels[ch];                 // (0: none)
      uint16_t color = j < lit && inLevel ? INK : j < rawLit ? DIM : inLevel ? ACCENT : BG;   // (unlimited, under it: grey)
      if (!full && color == shown[j][ch]) continue;
      shown[j][ch] = color;
      t.fillRect(CLOCK_BOX.x + (MV_LEFT + 2 * j) * PX, top + (2 + ch * (MV_HALF + 1)) * PX, PX, MV_HALF * PX, color);
    }
  }
}

// The transpose (B held on the clock cell, LEFT/RIGHT pressed since: input.h
// clockTransposeShown()), in the master volume's place: the semitones and the
// keys a clip recorded in C major / A minor is in then, "+2 DM Bm", in the
// accent colour, centred, a space's width between the parts (4 blocks; down to
// 2 where that wouldn't fit a block inside the border: "-11 C#M A#m").
FLASHMEM static void drawTranspose(bool full) {
  static int shownSemis = 1000;
  const int semis = transpose();
  if (!full && semis == shownSemis) return;
  shownSemis = semis;
  auto &t = board.tft();
  const int top = rowTop(STATUS_ROW);
  const uint16_t G = rowGround(STATUS_ROW);
  t.fillRect(CLOCK_BOX.x + PX, top + PX, CLOCK_BOX.w - 2 * PX, STATUS_H - 2 * PX, G);   // (inside the border)
  char parts[3][8];
  snprintf(parts[0], sizeof parts[0], semis > 0 ? "+%d" : "%d", semis);
  const char *keys = transposeKey(semis), *space = strchr(keys, ' ');
  snprintf(parts[1], sizeof parts[1], "%.*s", (int)(space - keys), keys);
  snprintf(parts[2], sizeof parts[2], "%s", space + 1);
  int text = 0;
  for (auto &p : parts) text += textWidth(p);
  int gap = 4 * PX;                                // (a space's width; less where it wouldn't fit a block inside the border)
  while (gap > 2 * PX && text + 2 * gap > CLOCK_BOX.w - 4 * PX) gap -= PX;
  const int GAP = gap, w = text + 2 * gap;
  int x = CLOCK_BOX.x + (CLOCK_BOX.w - w) / 2 / PX * PX, y = top + (STATUS_H - FONT_H) / 2 / PX * PX;
  for (auto &p : parts) {
    drawText(x, y, p, ACCENT, G);
    x += textWidth(p) + GAP;
  }
}

// A cell's border (the frame), each side in its colour (borderAt(): the
// two cells share the side between them).
static void drawFrame(int cell) {
  auto &t = board.tft();
  const Cell &c = statusCell(cell);
  int top = rowTop(STATUS_ROW), rows = STATUS_H / PX, cols = c.w / PX;
  t.fillRect(c.x + PX, top, c.w - 2 * PX, PX, borderAt(STATUS_ROW, cell, 0, 1, rows, cols));
  t.fillRect(c.x + PX, top + STATUS_H - PX, c.w - 2 * PX, PX, borderAt(STATUS_ROW, cell, rows - 1, 1, rows, cols));
  t.fillRect(c.x, top + PX, PX, STATUS_H - 2 * PX, borderAt(STATUS_ROW, cell, 1, 0, rows, cols));
  t.fillRect(c.x + c.w - PX, top + PX, PX, STATUS_H - 2 * PX, borderAt(STATUS_ROW, cell, 1, cols - 1, rows, cols));
  for (int r : {0, rows - 1})                      // and its corners (top: cut; bottom: the frame's, not cut)
    for (int k : {0, cols - 1})
      t.fillRect(c.x + k * PX, top + r * PX, PX, PX, borderAt(STATUS_ROW, cell, r, k, rows, cols));
}

FLASHMEM void drawStatus() {                    // (flash: RAM1 is full; the status row is drawn every 30 ms at most)
  if (menuOpen()) return;                          // (the menu: only the action button shows on the status row)
  static uint64_t shownBorders = 0;                // the cells' borders (bordersOf())
  static uint32_t drawn = 0;                       // uiGeneration when the cells were last cleared
  auto &t = board.tft();
  int top = rowTop(STATUS_ROW);
  // Selected: on a dark grey ground (rowGround()); only the selected cell in
  // its selected look (not the whole row's, as on a track).
  const uint16_t G = rowGround(STATUS_ROW);
  static uint16_t shownGround = BG;
  bool cleared = drawn != uiGeneration || G != shownGround;
  if (cleared) {
    drawn = uiGeneration;
    shownGround = G;
    for (int c = 0; c < STATUS_CELLS; c++)        // (the ground under the cells: the scene cell from the screen's left edge)
      t.fillRect(statusCell(c).x, top, statusCell(c).w, bgHeight(STATUS_ROW), c == MENU_CELL ? BG : G);
    shownBorders = ~0ull;
  }
  uint64_t borders = 0;
  for (int c = 0; c < STATUS_CELLS; c++) borders = borders * 31 + bordersOf(STATUS_ROW, c);
  if (borders != shownBorders) {
    shownBorders = borders;
    for (int c = SCENE_CELL; c < STATUS_CELLS; c++) drawFrame(c);   // (MENU_CELL: none, nothing drawn)
  }

  char text[24];
  // The tempo. A scene's tempo waiting for its switch point: the one playing until then.
  noInterrupts();
  bool tempoWaiting = transport.pendingSpb && transport.spbAtBeat >= 0;
  uint32_t playingSpb = transport.spb;
  interrupts();
  uint32_t nowSpb = transport.pendingSpb ? transport.pendingSpb : playingSpb;
  float shown = tempoNudging() ? roundf(bpmForSpb(nowSpb) * 10) / 10            // (nudged: the tempo it plays at meanwhile)
              : tempoWaiting ? roundf(bpmForSpb(playingSpb) * 10) / 10 : bpm;
  snprintf(text, sizeof text, "%.1f", shown);
  // B+LEFT/RIGHT held on the tempo cell following an external clock: its
  // offset instead (ms, "MS" in the tag's place), in the accent colour; and
  // for a second after it last changed.
  const uint8_t k = mainKeys();
  const int src = syncSource();
  const bool offsetShown = selected == STATUS_ROW && !menuOpen() && src != SYNC_NONE && (k & (m8::BTN_LEFT | m8::BTN_RIGHT)) &&
                           !(k & m8::BTN_EDIT) &&
                           ((bArrows() && selectedCellIn(STATUS_ROW) == TEMPO_CELL) || shiftArrows()) ||   // (B+LEFT/RIGHT on the tempo cell; SHIFT+LEFT/RIGHT: nudged)
                           (src != SYNC_NONE && !menuOpen() && syncOffsetChangedMs && millis() - syncOffsetChangedMs < 1000);
  if (offsetShown) snprintf(text, sizeof text, syncOffsetMs[src] ? "%+d" : "%d", syncOffsetMs[src]);   // (none: 0, no sign)
  // B then A on a clip's waveform: its fine rotate instead (ms; past half its
  // loop: as earlier), as the offset.
  const bool rotateShown = clipRotating();
  if (rotateShown) {
    int32_t loop = tracks[selected].loopFrames();
    const TrackUnit su = unitOf(selected);         // (the ms offset: the turn less its whole quarters, the step offset)
    const int64_t stepFrames = (int64_t)(su.steps + clipRotatePendingSteps(selected)) * (tracks[selected].spbNative / 4);
    int32_t f = (int32_t)((((int64_t)su.rotate + clipRotatePending(selected) - stepFrames) % loop + loop) % loop);   // (held, not heard yet: counted)
    if (f > loop / 2) f -= loop;
    int ms = (int)lroundf(f * 1000.0f / AUDIO_SAMPLE_RATE_EXACT);
    if (abs(ms) < 10000) snprintf(text, sizeof text, ms ? "%+d" : "%d", ms);   // (the number's room: "+8888" at most; none: 0, no sign)
    else snprintf(text, sizeof text, "%+.1f", ms / 1000.0f);      // (10 s and more: seconds, the tag S)
  }
  const bool inSeconds = rotateShown && strchr(text, '.');
  int cell = selected == STATUS_ROW && !(menuOpen() && !menuOnStatus()) && !screenSwitchPending() && !scenePreviewing() ? selectedCellIn(STATUS_ROW) : -1;   // (an arrow held off an edge: no selection shown)
  auto labelInk = [&](int c) -> uint16_t {        // (only the selected cell: not the whole row, as on a track)
    if (c == TEMPO_CELL && src != SYNC_NONE && src != SYNC_AUDIO) return cell == c ? LIGHT : DIM;   // (an external clock's tempo, MIDI or USB: grey, light grey selected)
    if (c == SCENE_CELL || c == TEMPO_CELL) return cell == c ? INK : LIGHT;   // (the scene and the tempo: light grey, white selected)
    return cell == c ? LIGHT : DIM;
  };
  int tagY = top + (STATUS_H - TAG_H) / 2 / PX * PX, textY = top + (STATUS_H - FONT_H) / 2 / PX * PX;   // (on the block grid)
  {
    // The tempo, then an inverted "BPM" tag at the cell's right edge (like the
    // scene's "SCN"): both in the accent colour while B alone is held on the
    // cell (B + arrows change the tempo).
    const Cell &box = TEMPO_BOX;
    int right = box.x + box.w - EDGE_INSET;
    uint16_t ink = (cell == TEMPO_CELL && bAlone()) || offsetShown || rotateShown ? ACCENT : labelInk(TEMPO_CELL);
    // Tap tempo (A on the cell): the tag in the accent colour while A is held,
    // the number for TAP_FLASH_MS after each tap.
    constexpr uint32_t TAP_FLASH_MS = 50;
    const bool tapHeld = cell == TEMPO_CELL && (k & m8::BTN_EDIT) && !(k & (m8::BTN_OPT | m8::BTN_SHIFT)) && !audioFollowOn();
    const bool tapped = cell == TEMPO_CELL && lastTapMs() && millis() - lastTapMs() < TAP_FLASH_MS;
    int tagX = right - tagWidth("BPM");
    drawTag(tagX, tagY, inSeconds ? "S" : offsetShown || rotateShown ? "MS" : "BPM", TAG_INVERTED, tapHeld ? ACCENT : ink, G, tagWidth("BPM"));
    static const int tempoW = textWidth("+8888");  // the widest number (a tempo, an offset in ms): its box clears any other
    int numRight = tagX - PX, numLeft = numRight - tempoW, w = textWidth(text);
    t.fillRect(numLeft, tagY, numRight - numLeft + PX, textY - tagY, G);   // round the text: what was there
    t.fillRect(numLeft, textY + FONT_H, numRight - numLeft + PX, tagY + TAG_H - textY - FONT_H, G);
    t.fillRect(numLeft, textY, tempoW - w, FONT_H, G);
    t.fillRect(numRight, textY, PX, FONT_H, G);
    uint16_t numInk = rotateShown && clipRotateFlash() ? INK                                             // (the fine rotate's steps starting, a tap taken: white a moment)
                    : offsetShown || rotateShown || tempoNudging() || tapped ? ACCENT                      // (nudged, the offset, or just tapped: the accent colour)
                    : audioFollowFlash() ? (audioFollowLocked() ? ACCENT : BG) : ink;   // (audio follow: the beat; black until locked)
    drawText(numRight - w, textY, text, numInk, G);
  }

  // The clock, or the master volume while B is held on its cell (A too or
  // not), or the transpose instead once LEFT/RIGHT are pressed (UP/DOWN: the
  // volume again).
  static int shownVolume = 0;                      // (0: the clock; 1: the volume; 2: the transpose)
  bool volume = cell == CLOCK_CELL && bArrows();   // (A held too or not)
  if (volume) {
    const int mode = clockTransposeShown() ? 2 : 1;
    if (mode == 2) drawTranspose(shownVolume != 2 || cleared);
    else drawMasterVolume(shownVolume != 1 || cleared);
    shownVolume = mode;
  } else if (shownVolume) {
    t.fillRect(CLOCK_BOX.x + PX, top + PX, CLOCK_BOX.w - 2 * PX, STATUS_H - 2 * PX, G);   // (the clock again)
    shownVolume = 0;
  }
  noInterrupts();
  int32_t beat = transport.beat - transportOrigin();   // (from a project switch's bar line)
  uint32_t step = (uint64_t)transport.sampleInBeat * 4 / transport.spb;   // quarter beats
  uint32_t inBeat = transport.sampleInBeat;
  bool running = transport.running;
  interrupts();
  if (running)
    snprintf(text, sizeof text, "%ld.%ld.%lu", (long)(beat / BEATS_PER_BAR % CLOCK_BARS + 1), (long)(beat % BEATS_PER_BAR + 1), (unsigned long)(step + 1));
  else
    snprintf(text, sizeof text, "1.1.1");          // where it starts from
  // Stopped: as the scene's and tempo's labels (grey; light grey selected). Running: grey, light grey on each
  // beat's first step (x.y.1) (selected: light grey, white on x.y.1; while the
  // metronome clicks, the accent colour instead); the accent colour on 1.1.1.
  bool first = beat % (BEATS_PER_BAR * CLOCK_BARS) == 0 && step == 0, here = cell == CLOCK_CELL;
  bool clicking = metronomeOn && transport.beat >= clickFromBeat;   // (silent while a switch waits for its bar line)
  uint16_t clockInk = !running ? labelInk(CLOCK_CELL) : first ? ACCENT
                    : step == 0 ? (clicking ? ACCENT : here ? INK : LIGHT) : (here ? LIGHT : DIM);
  if (!volume) {
    // A small play icon (in the accent colour while the clock runs), then the
    // text, centred together (on the block grid); what longer text left
    // either side cleared.
    static const char *const PLAY[5] = {"#..", "##.", "###", "##.", "#.."};
    const int iconW = 3 * PX, gap = 2 * PX;
    int w = textWidth(text), inL = CLOCK_BOX.x + INSET, inR = CLOCK_BOX.x + CLOCK_BOX.w - INSET;
    int x = CLOCK_BOX.x + (CLOCK_BOX.w - iconW - gap - w) / 2 / PX * PX, tx = x + iconW + gap;
    x -= PX;                                       // (the icon a block further left)
    // The metronome on (it clicks, or would with the clock running): two dots
    // 2 x 2 blocks, one over the other a block apart, a block in from the
    // cell's right inner edge; grey, while the clock runs the top one white for
    // CLICK_FLASH_MS from each bar's first beat (X.1.1), the bottom one light
    // grey from the others'.
    constexpr uint32_t CLICK_FLASH_MS = 100;
    const int dx = inR - 3 * PX;
    const bool dots = metronomeOn, flash = running && clicking && inBeat < (uint32_t)(CLICK_FLASH_MS * AUDIO_SAMPLE_RATE_EXACT / 1000);
    const bool barBeat = beat % BEATS_PER_BAR == 0;
    const uint16_t topInk = !dots ? G : flash && barBeat ? INK : DIM, bottomInk = !dots ? G : flash && !barBeat ? LIGHT : DIM;
    t.fillRect(inL, textY, x - inL, FONT_H, G);
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 3; c++)
        t.fillRect(x + c * PX, textY + r * PX, PX, PX, PLAY[r][c] == '#' && running ? ACCENT : G);
    t.fillRect(x + iconW, textY, tx - x - iconW, FONT_H, G);
    t.fillRect(tx + w, textY, dx - tx - w, FONT_H, G);   // (up to the dots: not under them, no flicker)
    t.fillRect(dx, textY, 2 * PX, 2 * PX, topInk);
    t.fillRect(dx, textY + 2 * PX, 2 * PX, PX, G);
    t.fillRect(dx, textY + 3 * PX, 2 * PX, 2 * PX, bottomInk);
    t.fillRect(dx + 2 * PX, textY, inR - dx - 2 * PX, FONT_H, G);   // (the block right of them)
    drawText(tx, textY, text, clockInk, G);
  }

  // The scene. Its box reaches the cell's inner edge: the position's text
  // (up to "250*/250") always fits, and clears any longer text before it.
  const Cell &box = SCENE_BOX;
  // The tag and position in the accent colour: SHIFT held (SHIFT + UP/DOWN
  // step through the scenes), or B alone on the cell (B + UP/DOWN do).
  bool sceneAccent = shiftArrows() || (cell == SCENE_CELL && bAlone());
  // (Stepping: the tag 5 blocks wider, the up and down arrows at its left
  // inside its border, a block of space, then SCN; drawn below, with them.)
  static constexpr int ARROWS_W = 5 * PX;          // (a block, the arrows, 3 blocks, and a block of space)
  const int tagW = tagWidth("SCN") + (sceneAccent ? ARROWS_W : 0);
  static bool wasWide = false;                     // (the wider tag shown: once narrow again, what it covered past the plain one cleared)
  if (!sceneAccent && (wasWide || cleared)) t.fillRect(box.x + EDGE_INSET + tagWidth("SCN"), tagY, ARROWS_W + PX, TAG_H, G);
  wasWide = sceneAccent;
  int scene = sceneCurrent(), count = sceneCount();
  // Another scene selected (stepped to, or come in): the tag and position
  // white for 100 ms.
  static int picked = -2;                          // (the scene last selected; -2: none yet)
  static uint32_t pickedAt = 0;
  if (scene != picked) {
    if (picked != -2) pickedAt = max(1u, millis());
    picked = scene;
  }
  const bool sceneFlash = pickedAt && millis() - pickedAt < 100;
  if (!sceneAccent) drawTag(box.x + EDGE_INSET, tagY, "SCN", TAG_INVERTED, sceneFlash ? INK : labelInk(SCENE_CELL), G);
  if (scene > count) snprintf(text, sizeof text, "*/%d", count);   // the copy after the last
  else snprintf(text, sizeof text, "%d/%d", scene, count);       // (0: the empty scene)
  uint16_t ink = sceneAccent ? ACCENT : labelInk(SCENE_CELL);
  if (sceneHeld() || sceneChangeWaiting()) {
    noInterrupts();
    bool firstHalf = transport.sampleInBeat < transport.spb / 2;
    interrupts();
    ink = firstHalf ? ACCENT : DIM;
  }
  if (sceneFlash) ink = INK;
  int x = box.x + EDGE_INSET + tagW + PX;
  t.fillRect(x - PX, tagY, PX, TAG_H, G);          // (the block between the tag and the position: the position, moved, left nothing there)
  // 0*: grey; held (stepping), light grey. N+1*: its "*" in the accent colour,
  // its "/N" as any position's; held, the "*" white, the "/N" in the accent colour.
  if (scene == 0) {
    drawText(x, textY, text, sceneAccent ? LIGHT : DIM, G, box.x + box.w - INSET - x);
  } else if (scene > count) {
    const int w1 = textWidth("*") + PX;
    drawText(x, textY, "*", sceneAccent ? INK : ACCENT, G, w1);
    drawText(x + w1, textY, text + 1, sceneAccent ? ACCENT : ink, G, box.x + box.w - INSET - x - w1);
  } else {
    drawText(x, textY, text, ink, G, box.x + box.w - INSET - x);
  }
  // Stepping (the accent colour on): the wider tag, its up and down arrows
  // stacked, in black (both, whether that way goes on or not).
  if (sceneAccent) {
    const int tx = box.x + EDGE_INSET;
    drawTag(tx, tagY, "", TAG_INVERTED, sceneFlash ? INK : ACCENT, G, tagW);   // (the box alone: its contents placed below)
    static const char *const ARROWS[5] = {".#.", "###", "...", "###", ".#."};
    const int ax = tx + 2 * PX, ay = tagY + 2 * PX;  // (two blocks in from the tag's edge; its text's rows)
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 3; c++)
        if (ARROWS[r][c] == '#') t.fillRect(ax + c * PX, ay + r * PX, PX, PX, BG);
    drawText(tx + 2 * PX + ARROWS_W, ay, "SCN", G, sceneFlash ? INK : ACCENT);
  }

}

