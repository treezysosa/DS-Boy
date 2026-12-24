# DS BOY

A Windows x64 sampler and MIDI sketchpad for FL Studio. Version 0.2.0 is an engineering preview. The VST3 instrument and standalone app share the same JUCE processor.

[Download DS BOY 0.2.0 for Windows x64](https://github.com/treezysosa/DS-Boy/actions/runs/51491695752/artifacts/17730390722) · [Wave editor and Mixer recording guide](docs/WAVE_EDITOR.md) · [Windows tests](https://github.com/treezysosa/DS-Boy/actions/runs/51491695752)

[Ten color skins](docs/SKINS.md) · [Window guide](docs/WINDOWS.md) · [Note Lab](docs/NOTE_LAB.md) · [WAV export](docs/EXPORT.md) · [MIDI and presets](docs/PROJECTS.md) · [Playback and variations](docs/PLAYBACK.md) · [Sound design](docs/SOUND_DESIGN.md) · [Performance guide](docs/PERFORMANCE.md) · [Tempo guide](docs/TEMPO.md) · [Chopping guide](docs/CHOPPING.md) · [Sample guide](docs/SAMPLES.md) · [Interface guide](docs/INTERFACE.md) · [Compact playback](docs/Compact.png) · [Chromatic mode](docs/Large.png)

![Wave editor](docs/WaveEditor.png)

![Sampler with a generated pulse sequence](docs/Sampler.png)

Click the skin name next to DS BOY to preview ten color palettes across both windows. Enable **Random Color on Startup** for a different palette when a new instance opens. [View all skins](docs/Skins.png).

## Download and install

[Windows setup, device selection and troubleshooting](docs/INSTALL.md)

Open [Windows Actions](https://github.com/treezysosa/DS-Boy/actions/workflows/windows.yml), select the latest successful tested build, and download **DS-Boy-x64** under Artifacts. GitHub may require sign-in. Extract the ZIP before launching anything.

* Version 0.1.1 links the Visual C++ runtime into both binaries.
* Run **DS-Boy-Setup.exe** to install the standalone application and the VST3 bundle. The installer is unsigned. Check the source and provenance before running binaries.
* To install manually, copy the complete **DS BOY.vst3** and **DS BOY FX.vst3** folders into `C:\Program Files\Common Files\VST3`. Keep the Contents folder intact.
* In FL Studio, choose **Options → Manage plugins → Find installed plugins**. Add DS BOY to the Channel Rack as an instrument. Start with low monitor gain.
* The standalone app uses JUCE's audio and MIDI device settings. The Windows target is x64 on Intel or AMD, Windows 10 or 11.

## First loop

Choose **SAMPLER** in the top-right of the wave editor to access the original controls.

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

![Docked Note Lab with eight A4 events](docs/Docked.png)

Open **NOTE LAB** as a floating window or choose **DOCK** to use it inside the sampler. Use **FLOAT** to detach it again. Settings includes docking and centering commands for window recovery. Click the sonogram to place a note or choose a confidence threshold and press QUICK GRAB for a monophonic estimate. Shift-click to select a phrase, drag it to transpose or move it and use PLAY and LOOP to audition it.

CREATE builds chords, a progression, a melody or a bassline from a seed note. MIDI exports the edited roll, a selection starting at beat one or the detector results. See the [Note Lab guide](docs/NOTE_LAB.md) for editing gestures, timing and limitations.

## Export

Choose format, channels, normalization and optional six-second tail in Settings. **EXPORT WAV** renders the processed full sample, selected slice, current RANDOM take, all slices or original audio. A batch publishes a new numbered set only after every file succeeds. CANCEL WAV stops the worker between blocks.

Choose **Show last export in Explorer** and drag the file into the Playlist. Single-file drag from EXPORT WAV depends on host support. Direct insertion is unavailable. See the [export guide](docs/EXPORT.md) for settings, timing and troubleshooting.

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
