# Playback and variations

## Fit a loop to a project

1. Load the sample, check SAMPLE BPM and correct the first beat if needed. Set the host tempo in the DAW. Without a valid host tempo DS BOY uses FALLBACK. In standalone, enter the target tempo into SAMPLE BPM, choose Settings → Standalone tempo = sample BPM, then restore the original SAMPLE BPM.
2. Enable SYNC. A 100 BPM loop in a 140 BPM project runs at 1.4× with Speed at 1. SAMPLE BPM stays at 100. SYNC follows tempo while MIDI note-on determines the start. Host PPQ aligns the gate when available.
3. Turn on CLEAN to keep pitch independent of Speed and SYNC. Play a slice with a white key. Enable FULL to play the whole sample chromatically. MIDI 60 is the root. MIDI 72 plays an octave up. With CLEAN on, both keys have the same duration. With CLEAN off, the higher key finishes twice as fast.
4. Enable EDIT to adjust slice boundaries. Start and End trim each triggered region by fraction on the next note. LOOP repeats that trimmed range until release. Trigger again after editing. TRIPLET applies to rhythmic divisions. It leaves the sample BPM unchanged.
5. Use EXPORT WAV for a single pass of the processed selection. Enable a tail for echoes. The offline renderer uses the same CLEAN engine.

## Compare takes

Select a slice and open RANDOM. Each of the 12 takes shows pitch, speed and a REV flag when reversed. Choose a take to apply it and hear the selection once. FULL auditions the full trimmed sample. Reopen RANDOM to switch takes. An asterisk marks the current take.

* **Generate 12 more and play first** replaces the choices while retaining the original restore point.
* **Restore original** returns Pitch, Speed, Cutoff, Reverse, Attack and Saturation to their pre-bank values. This also undoes manual edits to those six parameters made during comparison. Other settings, MIDI notes, slice edits, colors and source audio remain untouched.
* **Keep current settings** ends the comparison. The next bank starts from those settings.

The bank stays in memory when the editor closes. Replacing the sample, loading a preset or unloading the processor ends the comparison. A saved project stores the current sound. The temporary alternatives and restore point are session-only. Takes change automatable controls, so disable host automation writing when browsing if you want to avoid recording knob movements.

## CLEAN behavior and limits

CLEAN uses waveform-similarity overlap-add on the resident source. Independent playhead and pitch increments let the source timeline advance at the requested rate. Every 18 ms a bounded search compares candidate overlaps near the playhead on the analysis channel. Both stereo channels use the same read positions. Reading ahead in already loaded audio adds no buffer of host latency. No external stretch library or network service is required.

Listen for repeated or softened attacks on percussion, very short slices and extreme ratios. Try smaller speed changes or slice individual hits. Pitch measurements on synthetic tones do not predict quality on full mixes. Live DAW timing, listening quality and CPU load at maximum polyphony still need Windows host testing.
