# DS BOY Note Lab

## Capture a phrase

1. Load a sample in the sampler and check SAMPLE BPM. Open NOTE LAB. The top display shows FFT energy on a musical frequency scale. The lower display is the editable piano roll. Both views use the same audio timeline.
2. Start with a solo bass, voice or lead. Choose a minimum confidence with the **GRAB** button at the lower left. The default is 55%. Press **QUICK GRAB** to replace the roll with matching detections. Use UNDO to recover your previous roll.
3. Orange notes have a score below 80%. Click one to inspect the first selected note's name, start in seconds, duration, velocity and score. The score describes waveform periodicity and agreement with the spectrum. It is a heuristic, not a probability of correctness.
4. Click the piano keys to hear a reference. Choose PIANO for a synthesized, decaying piano-like timbre, SYNTH for a sustained tone or MUTE for silent editing. Click a bright band in the sonogram to add a note at that pitch and time.
5. Shift-click several notes and press PLAY. LOOP repeats the range from the earliest selected onset through the latest selected end. Click the time ruler to clear selection and cue the roll. STOP resets the cue.

## Edit the roll

| Gesture or control | Result |
| --- | --- |
| Click empty roll space | Add a half-beat note |
| Drag a new note | Set its length |
| Shift-click an existing note | Add or remove it from the selection |
| Drag the body of a selected note | Move the group in time and pitch |
| Drag its right edge | Change group durations together |
| Shift-wheel | Change selected velocities in steps of five |
| Right-click a note or use DELETE | Remove the selected notes |
| COPY and PASTE | Duplicate the selection one beat later |
| QUANTIZE | Align selected starts to sixteenths, or the full roll if nothing is selected |
| UNDO and REDO | Revisit roll edits during this session |
| ZOOM and mouse wheel | Magnify time and scroll horizontally |
| RANGE and OCT | Switch between 24, 48 and 96 rows and move the pitch range |
| GAIN | Adjust sonogram brightness |

The vertical grid follows the sampler's first beat, tempo and meter. TRIPLET changes the subdivision to six per quarter. SYNC follows the DAW or fallback tempo while audition pitch stays independent. Timing edits stay within the source duration. The selected phrase loops without the rest of the file. Whole-roll playback loops over the sample.

## Create musical patterns

Select a seed note and open **CREATE**. With no selection the tonic is MIDI 60 at the visible left edge or the first beat, whichever is later. Leave four beats of space for a full pattern. Events beyond the sample end are trimmed or omitted.

* **Major triad**, **Minor triad** and **Major seventh** harmonize the root and reuse its duration.
* **I – V – vi – IV** creates four chords, one per beat.
* **Minor pentatonic melody** creates an eight-note ascending and descending phrase.
* **Bass / roots and octaves** follows the progression in the bass register with an octave pickup on each beat. The seed remains in the roll.

The new phrase is selected for audition or export. Use UNDO before trying another pattern if you want to replace the previous one.

## Export MIDI

Click **MIDI** and choose the edited roll, selected phrase or Quick Grab detections. Selected export moves the earliest selected start to tick zero and keeps relative timing. Detections export includes all accepted detector candidates before the GRAB display threshold and manual edits. The edited roll includes generated notes.

Save a standard type 0 file with 960 ticks per quarter note, sample tempo and 3/4 or 4/4 meter. Import it in the target instrument's piano roll. Drag from the MIDI button after saving if your host accepts external file drops. FL Studio import and drag acceptance require hands-on validation.

## Limits and recall

Quick Grab estimates one pitch at a time. Chords, percussion, vibrato and noisy audio can produce gaps or octave errors. The search covers approximately MIDI 24–96. Events shorter than about 70 ms are discarded. The spectrum has 96 musical rows and up to 4096 time columns. Zoom enlarges existing analysis.

The project stores the edited roll, view, confidence threshold, loop setting and audition mode. The original detection candidates and sonogram are rebuilt from source audio. The clipboard, selection and undo history belong to the current editing session.
