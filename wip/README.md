# wip — test builds, not releases

Builds here are for testing before they're released; releases are on GitHub's
releases page.

To download one, open the file and use its "Download raw file" button:
right-click → "Save link as" on the folder page saves GitHub's HTML page,
which TyUploader rejects with an IHEX parse error on line 1.

## `L7-M8-Model02-diag-linein-2026-11-06.hex` — Model:02 only, not L7

A diagnostic: does the Model:02 have anything that senses a cable in its
LINE IN jack? L7's mic input (the mic used when nothing is plugged in)
depends on the answer. It's built from `src/m02_diag.h` with `M02_DIAG` 1.
It doesn't touch the SD card.

1. Flash it the way you flash L7. It starts straight on a diagnostic screen.
2. **A check first:** put headphones in and take them out. `A22` should light
   up (green). If it doesn't, stop and tell me: the diagnostic isn't working.
3. Press any key to clear it. Plug a cable into **LINE IN** and pull it out,
   three times (the other end can be connected or not). Take a photo.
4. Press any key. Plug in a cable from a source that's **switched off or
   silent**, wait 5 seconds, take a photo. Pull it out, wait 5 seconds, take
   another photo.
5. Clap or talk near the M8 and take a photo (the `MIC` peak should jump).
6. Send the photos, then flash L7 back. The power button switches it off.

SHA-256: `0a7162aa966526dd8359ed9ccd933d66188bc9ec4edd5ff811930a51e0de499e`

## `L7-M8-Model02-mic-2026-12-04.hex` — L7 with the built-in mic, Model:02 only

L7 using the Model:02's built-in mic when nothing is playing into LINE IN. It
replaces the 2026-11-06 build, which could start playing the mic through the
speaker (feedback) until a reset: don't use that one.

In the menu's **SETTINGS**, from the bottom up:

- **AUDIO IN**: **AUTO** (the default: the line input, and the mic once the line
  input has been silent for about 2 seconds), **LINE** or **MIC**. AUTO reads
  `AUTO: LINE` or `AUTO: MIC`.
- **MIC GAIN**: 12 to 42 dB, 6 dB a press. 30 at first; the last build was at 42.

The mic is recorded but never heard, and a resampling leaves it out.

Please try, and say which step doesn't match:

1. With **nothing in LINE IN**: AUDIO IN goes to `AUTO: MIC` within a few seconds
   and **stays there**.
2. **No headphones in**, left alone for 5 minutes or more: no feedback. Then use
   it for a while: none either. Reset it: no burst of feedback.
3. Record the mic on the **first** track, then on others: each has it.
4. Find the **MIC GAIN** that suits talking near the M8.
5. **Play a source into LINE IN**: within 2 or 3 seconds you hear it and AUDIO IN
   reads `AUTO: LINE`.
6. Metronome: in a new project it clicks until the first loop is complete, then
   stops. OPT+EDIT on the bottom row turns it on for good. Does it still stop?

SHA-256: `155a1394e2ced0c4a19e247643124a996b8940f2b172c756c64a2acef0bba6a7`
