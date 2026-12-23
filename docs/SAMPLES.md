# Samples in DS BOY

## Import and preview

Use **LOAD** or drop one local audio file onto the sampler. Supported extensions are .wav, .wave, .aif, .aiff, .flac, .ogg and .mp3. Ogg support is for Vorbis. A supported extension alone does not guarantee that the decoder understands the contents.

1. **Decoding** reads blocks of up to 32,768 frames. The first 30% of the progress scale represents this step.
2. **Analyzing** builds the waveform, spectral display, onset information and monophonic pitch candidates. Peaks include both stereo channels. Spectral and pitch analysis uses the channel with the greater total energy to avoid cancellation between channels. The result can miss events confined to the quieter side.
3. **Finishing** estimates tempo and hands the completed sample to the main sampler and Note Lab together. Percentages track work units, not elapsed time.

During loading, both windows continue to show the existing sample. Press **CANCEL** to discard the request or start another import to supersede it. File operations already in progress can take time to return. A failed replacement leaves the previous sample and edits intact. A successful new import starts a new set of cuts and clears the previous roll. Save a preset first if you need those edits later.

**PREVIEW** plays the entire loaded source once at its original pitch and speed. It bypasses the slice, pitch, effect and loop controls. It follows Volume and Master and uses short edge fades. Press it again to stop preview. Other voices can sound at the same time. Use **STOP** for the sampler and Note Lab transport. Click the waveform to audition a processed slice instead.

**CLEAR** cancels any sample job and removes the sample, cuts and notes from the current instance. It leaves files on disk untouched. A running WAV export has its own snapshot and **CANCEL WAV** control.

## Tempo and edits

**FIND BPM** scores the onset information cached in memory. Use **BPM OPTIONS** to analyze the selected slice or accept an estimate. Tempo rescoring does not reload the file or replace edits. To import changes made in an external audio editor, save your project and reload the source explicitly.

## Storage and recovery

The instrument keeps decoded data in RAM, with a limit of 60,000,000 frames per file. This is about 20 minutes 50 seconds at 48 kHz. At the limit stereo float audio alone takes about 458 MiB. Replacement can temporarily hold both samples. Allow additional space for analysis, active exports and other instances. Use mono or stereo audio at 8–384 kHz.

For a managed copy, choose **Settings → Collect sample into Documents**. Keep the source accessible and unchanged until the copy completes. The file is copied under Documents/DS BOY/Samples. Wait for the success message and save the DAW project or preset again. The saved path is absolute. The audio is not embedded.

If a project opens with a missing file, press **LOCATE** and select the original file. The saved grid, valid frame boundaries and notes are reapplied. DS BOY does not search for substitutes. New saves check decoded audio before restoring edits. Verify the source manually for older projects. See the [project guide](PROJECTS.md). Use **CLEAR** before importing an unrelated file.

## Troubleshooting

* **File rejected** — Check the extension, encoding, duration and channel count. Convert unsupported encodings to PCM WAV before import.
* **Insufficient memory** — Shorten the audio or reduce the sample rate in an audio editor and retry.
* **No clear BPM** — Enter a working tempo manually. Sustained and ambient material may lack regular attacks.
* **No preview** — Wait for the filename strip, check Volume and Master, and verify the host is processing audio. In standalone mode check the selected audio device.
