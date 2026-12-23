# Playing DS BOY

Load a sample and press AUTO CHOP. Play MIDI 60 (C5 in FL Studio) to trigger the first slice. The 21 white keys from 60 through 95 trigger slices in order. BANK changes the assignments by 21. The numbers on the keys show the slice and MIDI note. A dash means that slot is empty.

Press near the lower edge of a key for a stronger hit. Drag across the keyboard to change keys. For mouse-only performance, enable LATCH, tap a black key, then play a white key. Tap the effect again to turn it off. The keyboard lights and status strip show active effects. In momentary mode, holding the same effect on two MIDI channels keeps it active until both release.

## Playing modes

* Leave GATE and LOOP off to play a slice through after releasing the key.
* GATE starts the release envelope on note-off. LOOP repeats the trimmed range while held and releases on note-off.
* Settings offers mono, 8, 16 or 32 voices. The Voices automation parameter accepts integer limits from 1 through 32. New notes take free voices first, then fading voices, then the oldest active voice.
* FULL switches to chromatic playback with MIDI 60 as the original pitch. This clears slice playback and gives the black keys to chromatic notes. Changing LATCH clears performance effects. STOP clears playback and the echo buffer.

## Black keys

| MIDI | Label | How to play |
|---|---|---|
| 61 | REV | Hold to invert the current playback direction. Hold before triggering to start from the opposite end. |
| 63, 66, 68 | G4, G8, G16 | Gate the signal for half of each quarter, eighth or sixteenth note. |
| 70, 73, 75 | R4, R8, R16 | Restart from the slice boundary every quarter, eighth or sixteenth note relative to note-on. |
| 78, 80 | HALF, 2X | Halve or double the playback rate. Holding both restores the base rate. |
| 82 | STOP | Slow to a halt over one beat. Release to resume. The separate toolbar STOP button ends playback. |
| 85 | GRAIN | Capture a 45 ms burst at the current position and repeat it with 3 ms edge fades. |
| 87 | SWP | Sweep the filter once per beat, even with FilterMix at zero. |
| 90 | DUB | Send the signal at full level to the delay. Release to return to the Echo setting while repeats decay. |
| 92 | ATK | Hold before triggering to set a 150 ms attack. |
| 94 | REL | Hold at note-off for a 1.5 second release, including in one-shot mode. The sample boundary can end it sooner. |

The fastest held gate and fastest held roll win independently. Gates shape the level of repeated audio. Grain repeats return to the captured position, even if a roll also retriggers the slice. TRIPLET shortens gate and roll periods to two thirds. SYNC uses the DAW or fallback tempo. With SYNC off, timing follows SAMPLE BPM.

## FL Studio listening check

Use a long, sustained sample and leave headroom for layered slices. In the Piano Roll, draw MIDI 60 for two bars and add MIDI 66 over the second bar. At 120 BPM with SYNC enabled, listen for four gate cycles per second during that bar. Replace 66 with 75 to hear eight restarts per second. Try 78 and 80 together, then release one. Check playback at different buffer sizes and stop the transport during a held note. Record the FL Studio version and any stuck notes, clicks or timing changes.
