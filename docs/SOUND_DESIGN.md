# Sound design

Load a sample and trigger a white key to hear the processing. PREVIEW auditions the source. Double-click a dial to reset it or edit the value below it. The sampler applies playback and the amplitude envelope per voice, then processes the stereo sum through Texture, Filter, Crusher, Delay and Output.

## Try a dotted echo

1. Leave Mix at 0.50 and set Echo to 0.35, Feedback to 0.30 and Stereo to 1.00.
2. Set Beats to 0.75 with TRIPLET off. Turn on SYNC to use the DAW or fallback tempo. With SYNC off, the sample tempo determines the delay.
3. Trigger a short slice. At 120 BPM the first repeat arrives 375 ms later. Use a left-heavy source to hear the repeats alternate sides. Centered mono audio sounds centered even with the channels swapped.
4. Reduce Mix toward 0 for less echo or raise it toward 1 to remove the direct sound. Leave some headroom when combining the signals.

## Panel reference

**Texture** — Raise Saturation before adjusting Drive or Character. Drive pushes the signal into soft saturation. Character offsets the saturation curve for asymmetric distortion. Noise adds independent noise to each channel, including during silence. Texture blends the whole stage with the input. Turn Noise down for silent gaps.

**Play** — Pitch is in semitones and Fine in cents. Speed is a multiplier. Start and End are fractions of the current slice or full sample, applied on the next trigger. Keep End above Start. REV flips direction. GATE, LOOP and FULL select playback behavior as described in the [keyboard guide](PERFORMANCE.md). See [CLEAN and variations](PLAYBACK.md) for pitch preservation and its limits.

**Filter** — Type selects LP, HP or BP. Cutoff accepts Hz or a value such as 2.5k. Resonance emphasizes the cutoff region. Motion sweeps down from the selected frequency over each beat. FilterMix blends dry and filtered audio. The SWP performance key temporarily overrides the cutoff and mix.

**Crusher** — Use Bits for quantization depth and Amount for its strength. Hold captures one value for a specified number of frames. At 48 kHz a Hold of 4 updates the signal 12,000 times per second. CrushMix blends the held and quantized result with the input. Start with Bits at 6, Hold at 4 and CrushMix at 0.4.

**Delay** — Set Beats to zero for free Time in seconds. For rhythmic timing, 0.25, 0.5, 1 and 2 beats correspond to sixteenth, eighth, quarter and half notes. TRIPLET multiplies the period by two thirds. Timing changes crossfade over 12 ms. Echo controls the send, Feedback recirculates repeats and Stereo blends between normal and swapped channels. Mix at 0.50 preserves the original direct and echo levels. At 1 only repeats are audible, so raise Echo or use DUB. Turning Mix down leaves the delay buffer running. STOP clears it.

**Amp Env** — Attack, Decay and Release are seconds. Sustain is the level after decay. Enable GATE to hear release on note-off. Releasing during attack starts the fade from the level already reached. A slice can end before the release finishes.

**Output** — Volume and Master are linear multipliers. Gain is in dB. Pan attenuates the opposite channel. Fade softens both ends of each voice in seconds. Separate L and R peaks turn red at full scale and hold that warning for one second of processing. Reduce Gain or Volume if the red segment lights. There is no output limiter.

## Automation and compatibility

Existing parameter IDs are unchanged. The new Delay balance uses the Mix parameter. Most continuous controls approach their targets with a 7 ms time constant. The processor reads host targets at block boundaries. Very fast changes can sound different across host buffer sizes. The largest delay uses a 16-second preallocated stereo buffer, approximately 5.9 MiB per instance at 48 kHz.
