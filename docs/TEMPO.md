# Tempo and beat alignment

## Read the three tempo values

* **Estimate** shows the detector result and a confidence score. BPM OPTIONS keeps the latest result available if another status message appears. REGION indicates that the result is for a slice or range.
* **SAMPLE BPM** is the working tempo used by the instrument. Type a value between 15 and 600 BPM or use the stepper for 0.1 BPM corrections. A new import uses a reliable estimate automatically. Otherwise the default working grid is 120 BPM. A restored project uses its saved tempo.
* **DAW BPM** is the tempo supplied by the host. **FALLBACK** appears when no valid host tempo is available. Choose Settings → Set fallback BPM to set the standalone tempo independently. Settings → Standalone tempo = sample BPM copies the sample tempo once. Fallback supports whole BPM values from 30 to 300.

Automatic analysis runs on import. **FIND BPM** recalculates from cached attacks in the background. Reanalysis never applies a new tempo, meter or first beat automatically. Review the result and choose **BPM OPTIONS → Accept** to use it. The saved working grid is independent of the detector result.

## Correct a loop

1. For a track with a long intro, Alt-drag over a steady passage in the waveform. The orange selection is an analysis range. It does not insert markers. Press FIND BPM. A normal waveform click or **Clear range** clears the selection. The menu also offers the entire file and the selected slice.
2. Choose a pulse in BPM OPTIONS. For example, a 90 BPM estimate offers 45, 90 and 180 BPM. The alternatives are rhythmic interpretations of the same pulse.
3. If the pulse is ambiguous, click **TAP** on consecutive beats. The first tap starts a sequence. The following taps update SAMPLE BPM. DS BOY averages up to eight intervals after excluding large deviations from their median. Pause for over 2.4 seconds to start fresh.
4. Set the **First beat** to the detected beat, selected slice, range start or file start. The detected time is measured from the beginning of the file, including when analyzing a range. Adjust it in 10 ms steps. The first matched beat is not necessarily the beginning of a bar.
5. Choose 3/4 or 4/4. A possible meter is shown only when a recurring accent supports it. The information strip estimates bars between the first beat and the file end. If you know that distance is exactly eight bars, enter 8 in BARS and use **Fit 8 bars from first beat to end**. This changes the working BPM. Trim trailing silence before importing if it should be excluded.
6. Check the grid against the waveform and Note Lab. Existing markers and notes stay in place. Use AUTO CHOP to regenerate slices or QUANTIZE in Note Lab to move note starts to the grid. Save the DAW project to retain working tempo, alignment and meter.

## Playback

With SYNC off, rhythmic gates, rolls, tape stop, filter sweep and beat-based delay use SAMPLE BPM. With SYNC on, these follow the host or fallback and the sampler and Note Lab scale playback by host BPM divided by sample BPM. At 100 BPM against a 140 BPM host this ratio is 1.4. Enable [CLEAN](PLAYBACK.md) to preserve pitch when changing speed.

TRIPLET adjusts rhythmic divisions, including Note Lab quantization. Delay Beats uses quarter-note units and overrides its free time when positive. LOOP repeats the trimmed audio range. Choose a beat-aligned slice for a musical loop. SYNC does not trim an arbitrary selection to exact bars.

## Detection limits

The estimator scores the periodicity of the amplitude and spectral onset train, refines candidate intervals using sample positions and fits a constant beat grid. The primary pulse search is about 40–200 BPM. Confidence summarizes periodicity, beat coverage, matched attacks and evidence length. It is a heuristic, not a probability of correctness.

A result needs at least four consistent attacks. Automatic adoption additionally requires six matched beats and a score of at least 65%. LOW CONFIDENCE requires manual confirmation. NO CLEAR BPM means there was insufficient evidence. Leave a sustained sound on a manual grid. Use shorter ranges for tempo changes. There is no variable tempo map. New projects retain the working grid and latest estimate, including a regional result. The temporary waveform selection itself is cleared on reload.
