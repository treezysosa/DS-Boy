# DS BOY

A Windows x64 sampler and MIDI sketchpad for FL Studio. Version 0.1 is an engineering preview. The VST3 instrument and standalone app share the same JUCE processor.

[Download the tested preview](https://github.com/treezysosa/DS-Boy/actions/runs/51347449999/artifacts/17669646052) · [Build log](https://github.com/treezysosa/DS-Boy/actions/runs/51347449999)

[MIDI and presets](docs/PROJECTS.md) · [Playback and variations](docs/PLAYBACK.md) · [Sound design](docs/SOUND_DESIGN.md) · [Performance guide](docs/PERFORMANCE.md) · [Tempo guide](docs/TEMPO.md) · [Chopping guide](docs/CHOPPING.md) · [Sample guide](docs/SAMPLES.md) · [Interface guide](docs/INTERFACE.md) · [Compact playback](docs/Compact.png) · [Chromatic mode](docs/Large.png)

![Sampler with a generated pulse sequence](docs/Sampler.png)

## Download and install

Open [Windows Actions](https://github.com/treezysosa/DS-Boy/actions/workflows/windows.yml), select the latest successful tested build, and download **DS-Boy-x64** under Artifacts. GitHub may require sign-in. Extract the ZIP before launching anything.

* Install the [Microsoft Visual C++ x64 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe) if needed. The plugin and standalone use the dynamic MSVC runtime.
* Run **DS-Boy-Setup.exe** to install the standalone application and the VST3 bundle. The installer is unsigned. Check the source and provenance before running binaries.
* To install manually, copy the entire **DS BOY.vst3** folder into `C:\Program Files\Common Files\VST3`. Keep the Contents folder intact.
* In FL Studio, choose **Options → Manage plugins → Find installed plugins**. Add DS BOY to the Channel Rack as an instrument. Start with low monitor gain.
* The standalone app uses JUCE's audio and MIDI device settings. The Windows target is x64 on Intel or AMD, Windows 10 or 11.

## First loop

1. Press **LOAD** or drop a mono or stereo WAV, AIFF, FLAC, Ogg Vorbis or MP3. Decoding and analysis run in the background. The limit is 60 million frames. Keep the original file available.
2. Check the estimate against the sample. **SAMPLE BPM** is the working grid tempo. **TAP** sets it by ear. Alt-drag a range and press **FIND BPM** to analyze just that passage. **BPM OPTIONS** offers numeric half, normal and double tempos, first-beat alignment and fitting to a bar count. Reanalysis keeps the existing grid until you accept a correction. See the [tempo guide](docs/TEMPO.md).
3. Choose a method and press **AUTO CHOP**. **CHOP SETUP** controls sensitivity, spacing, quantization, snap and custom duration. Use Beat to follow nearby attacks or BPM for strict divisions. See the [chopping guide](docs/CHOPPING.md) for all eight methods.
4. Click the waveform to audition. With **EDIT** enabled, Shift-click adds a boundary, dragging moves one and right-click removes it. Wheel zooms and Shift-wheel pans. Orange ticks indicate attacks. Edits use frame indices and leave the audio unchanged.
5. Play the white keys from MIDI 60 (FL Studio C5). **BANK** moves in sets of 21 slices. With **FULL** enabled all MIDI pitches play the full sample chromatically, rooted at 60. Black-key effects are disabled in FULL.
6. **GATE** releases a voice on note-off, **LOOP** repeats the trimmed range while held and **REV** changes direction. Start and End are fractions of the current slice or full file. **SYNC** follows host tempo using the working sample BPM. Standalone uses Fallback, which can be set from the sample BPM in Settings. **CLEAN** uses waveform-matched stereo overlap-add. Listen for smearing or doubling, especially on attacks.
7. **RANDOM** offers twelve variations with preview, keep and regenerate actions. Choose Restore original in the same menu to undo those changes. **PRESETS** opens factory settings and user .dsboy project files. Select a user preset to load, rename, move or recycle it.
8. Before moving projects, use **Settings → Collect sample into Documents** to make a managed copy and wait for the collection confirmation. Save the project again. The reference is an absolute path. On another computer use LOCATE to relink a missing file.

## Performance keys

| MIDI number | Black key action |
| --- | --- |
| 61 | Reverse |
| 63, 66, 68 | Gate at quarter, eighth, sixteenth |
| 70, 73, 75 | Roll at quarter, eighth, sixteenth |
| 78, 80 | Half speed, double speed |
| 82, 85 | Tape stop, grain burst |
| 87, 90 | Filter sweep, delay throw |
| 92, 94 | Slower attack, longer release |

Hold the key for a momentary effect or enable LATCH and tap again to release. STOP clears held effects and voices. Shorter rhythmic subdivisions take priority. Attack applies to the early part of a note and release is captured at note-off. CC1 controls filter cutoff by default. Use Settings → MIDI Learn / mappings to assign any of the 34 panel controls.

Double-click knobs to reset. Filter Type values LP, HP and BP select low-pass, high-pass and band-pass. Crusher Amount controls quantization, Hold controls downsampling and CrushMix blends the result. Delay Beats overrides Time when positive. Set Echo above zero to send to the delay. Delay Mix at 0.50 preserves both direct and echo levels. Each channel holds a red warning for one second at full scale. There is no mastering limiter.

## Note Lab

![Note Lab with eight A4 events](docs/NoteLab.png)

Open **NOTE LAB** to work on the same sample in a separate resizable window. The upper panel shows FFT energy on a musical scale. Click an event to add a note, or click and drag in the lower roll. Drag the right edge to change length. Shift-click selects multiple notes, Shift-wheel adjusts selected velocities and right-click deletes. Wheel scrolls horizontally. Zoom, octave and range adjust the view.

**QUICK GRAB** replaces the roll with monophonic estimates. Orange notes indicate less reliable matches. Undo restores the previous roll. For best results use one clear pitched source. **CHORD** adds major thirds and fifths to a selected root. Quantize rounds starts to sixteenths. Paste shifts copied notes by a beat. PLAY auditions selected notes from the first selection, or the full roll from the left edge when nothing is selected. Select piano-like synthesis, synth or mute. MIDI saves a standard type 0 file with tempo and 960 ticks per quarter.

## Export

Choose the sample rate, bit depth, mono or stereo, normalization and optional six-second tail in Settings. **EXPORT WAV** renders the full processed sample, selected slice, all slices into a fresh folder or unprocessed source. The processed paths take a snapshot of current controls and effects, with loop disabled. A live MIDI performance is not recorded. Rendered tails have a fixed duration. CANCEL WAV can leave earlier completed slices in a batch.

Import a saved WAV from Explorer into the Playlist or import the MIDI file into the piano roll. Dragging from an export button after saving a single file uses JUCE's Windows external drag API. Host acceptance is unverified. There is no direct Playlist insertion.

## Build and test

Use Visual Studio 2022 with Desktop development with C++, the Windows SDK, CMake 3.24+, Git and Inno Setup 6. The first configure fetches JUCE 8.0.6. In PowerShell from the repository root run

```powershell
cmake --preset windows-x64
cmake --build --preset release
ctest --preset release --verbose
& "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" setup.iss
```

The preset selects Visual Studio 2022. For newer Visual Studio generators configure with the appropriate generator name, -A x64 and -DDS_CHECKS=ON, then build and run CTest in Release.

See [development progress](DEVELOPMENT_PROGRESS.md) and [architecture](docs/ARCHITECTURE.md) for the current phase and module boundaries.

Tests use generated A4 sine fixtures, a gated pulse sequence and in-memory MIDI. See [validation](VALIDATION.md) for scope and outstanding work. Review [JUCE licensing](https://juce.com/legal/juce-8-licence/) and applicable distribution terms before shipping. This repository does not grant a commercial JUCE licence.
