# DS BOY development progress

## Phase 1 / Windows x64 foundation

Baseline 13883d9 already contains a playable preview. Its last Windows package came from beb6d6b. Existing preview features remain available while each phase is reviewed against the finished specification.

### Plan

1. Require Visual Studio 2022 or newer, MSVC, a Windows 10 or newer SDK and x64. Pin the JUCE source revision and share a Release preset between CI and developers.
2. Separate background sample loading, tempo detection and secondary window ownership. Preserve parameter identifiers, project schema, MIDI mapping and plugin identity.
3. Register automated checks with CTest. Exercise multiple processors, block sizes, sample rates, invalid files and the actual VST3 factory in addition to the existing smoke suite.
4. Run Windows CI including installation, inspect the package, record the results and identify Phase 2 work.

### Status

Phase 1 foundation verified at [7016a33](https://github.com/treezysosa/DS-Boy/commit/7016a33). Phase 2 results follow below. The instrument remains a preview. Later features present in the baseline have not passed full acceptance.

### Build and test results

[Windows run 51209254825](https://github.com/treezysosa/DS-Boy/actions/runs/51209254825) passed on the windows-2022 runner. MSVC Release x64 produced the standalone, VST3 and Inno Setup installer. The silent install check found both installed targets. The downloaded [ZIP](https://github.com/treezysosa/DS-Boy/actions/runs/51209254825/artifacts/17611532474) passed integrity and SHA-256 comparison.

* CTest instrument passed. Generated fixtures exercised five decoders, missing and invalid inputs, a stale generation, sample analysis, equal slicing, MIDI timing, key mapping, effect activation, finite output and reopening WAV and MIDI exports.
* Two independent processors were exercised in sequence at 44.1, 48 and 96 kHz with 32, 127, 512 and 1024 frame buffers. These are isolation checks, not concurrent stress measurements.
* CTest vst3_factory passed in a separate process. The Windows loader initialized the actual module, found Audio Module Class / DS BOY and unloaded it.

### Remaining work and limitations

* Phase 2 scope was to audit the current layout at multiple sizes and DPI settings, fix crowded octave labels and check control feedback. No reference artwork was supplied. Keep one layout for all skins.
* Phases 3–5 need large-file and cancellation stress tests, broader chop coverage, beat tracking and tempo accuracy evaluation beyond synthetic pulses.
* Phases 6–9 need listening and automation tests, FIFO overflow handling, improved stretching, full preset management and reliable recall during immediate bounce. The current CLEAN implementation is experimental. Audio is memory-resident and sample recall is asynchronous.
* Phases 10–12 need host drag tests, export comparisons, broader Note Lab editing and pitch tests, monitor placement and secondary-window lifetime work.
* Phase 13 needs the ten shared skins and persisted random startup behavior. Phase 14 needs device tests, installer options, licensing review, performance profiling and real DAW testing. FL Studio is first. No DAW, Windows 10/11 client machine or physical audio device has been tested in this run.

See [architecture](docs/ARCHITECTURE.md), [dependency review](docs/DEPENDENCIES.md) and [validation plan](VALIDATION.md).

## Phase 2 / Main sampler interface

Baseline 562798b has the functional editor, seven parameter panels and both workspaces. The overview uses 10 ms peaks even when zoomed. The keyboard labels unmapped keys as slices and black keys do not show chromatic activity in FULL. Note Lab overdraws octave labels.

Plan: preserve control order and parameter IDs, refine shared hardware styling, add faders and live status, improve the waveform and keyboard, correct octave labels, then verify layout bounds, automation and rendering in the Windows Release build. No new reference artwork was supplied.

### Phase 2 result

Current phase 2 implemented at d34280a. [Windows Release build](https://github.com/treezysosa/DS-Boy/actions/runs/51212155508) passed both CTest suites and silent installation. ZIP integrity verified. See [interface guide](docs/INTERFACE.md).

* Preserved the seven panels, MIDI mapping and parameter IDs. Added a metallic frame, custom controls, four output faders, segmented meters, selection and zoom feedback, cached waveform detail and active slice, effect and chromatic key indicators. Corrected the Note Lab octave labels.
* Verified control bounds, 150% snapshot dimensions at four editor sizes, zoom, EDIT state, two-way Volume binding and MIDI feedback. Windows screenshots revealed small stepper symbols being truncated. The compact view now draws them directly.
* The expanded playback test caught residual audio after All Sound Off in run 51211555883. Explicit sampler panic now clears filter and held samples and invalidates delay history in constant time. Both the original timing assertion and the new silence test passed.
* Remaining validation includes real FL Studio interaction, physical monitor scaling changes, automation across the full control set and visual review with representative music. Skin selection remains Phase 13. Phase 3 will focus on asynchronous sample loading, replacement, cancellation and large-file behavior.

## Phase 3 / Sample loading and management

Baseline 6052070 decodes five formats in chunks and publishes the analyzed sample to both editors. Audit found generic errors, left-only pitch analysis, shared cancellation for export and loading, synchronous collection, and state replacement during reanalysis.

Plan: separate import and export controls, add full-source preview and staged feedback, improve stereo and large-input handling, preserve edits and project references across failure and reanalysis, and verify actual worker completion and replacement in Windows CI.

### Phase 3 result

Current phase 3 implemented at 8d4a67b. [Windows Release run](https://github.com/treezysosa/DS-Boy/actions/runs/51213655870) passed the instrument and VST3 factory tests, silent installation and installed-path verification. The downloaded ZIP matched the GitHub SHA-256. See the [sample guide](docs/SAMPLES.md).

* Added PREVIEW, staged progress, targeted errors, single-file drag filtering, LOCATE and independent sample and WAV cancellation. Decoding, analysis, tempo rescoring and managed copies run in the worker pool. Reanalysis retains ongoing edits. Both editors change to the completed sample together.
* Verified all five fixture formats through the editor import handler, mono and stereo, right-only pitch analysis, cancellation after decoding, superseded jobs, failed replacement, preview start and stop, byte-identical collection, relinking with cuts and notes, and clearing during loading.
* Remaining limits include memory-resident audio, unverified near-limit memory pressure, and no live FL Studio or Windows Explorer session. The preferred analysis channel is a heuristic. See VALIDATION.md for test scope.
* Next is Phase 4. Audit all eight chopping modes, spacing and snap rules, beat placement, manual edits, history and banking against synthetic rhythms.

## Phase 4 / Automatic chopping and manual slicing

Baseline 8391dd5 offered eight menu entries but Beat followed a rigid grid, Custom duplicated Equal, and Smart could pull distant markers onto unrelated attacks. Maximum-length splits could leave short tails. Manual snap ignored division, and history lost the selected slice and bank.

Plan: refine transient frames in background analysis, distinguish each mode, expose duration, timing and snap choices, enforce valid spacing without modifying audio, restore marker history and banks together, test synthetic signals and MIDI mapping, then verify the Windows package.

### Phase 4 result

Phase 4 implemented at 26ca6fa. [Windows Release run](https://github.com/treezysosa/DS-Boy/actions/runs/51215270712) passed the instrument suite, VST3 factory registration and installer check. The downloaded ZIP matched GitHub's SHA-256. See [chopping guide](docs/CHOPPING.md).

* Added attack-aware Beat, rigid BPM divisions, phrase and energy cues in Smart, Custom duration, partial quantization, optional zero crossing and balanced maximum-length splits. The dedicated CHOP SETUP menu shares space with CANCEL WAV during export.
* Manual changes now preserve bank and selection in the edit history. Waveform selection follows its MIDI bank. Drag releases without movement leave undo intact. Edits do not write to source audio.
* Synthetic tests cover all eight methods at three sample rates, straight and triplet divisions, quantization, spacing, snap targets, manual edits, bank 2 playback and marker restoration. The compact Windows capture shows CHOP SETUP within the existing layout.
* Remaining limits include the 8,192-slice ceiling, a 64-edit history per open editor, fixed-tempo beat anchoring and unverified results on real music. No FL Studio or interactive Windows mouse session was run.
* Next is Phase 5. Assess confidence, half/double estimates, first-beat alignment, tap tempo, region analysis and ambiguous or non-rhythmic inputs.

## Phase 5 / Tempo analysis and beat alignment

Baseline 4df119d estimates tempo in whole 10 ms lag steps without phase or meter tracking. Tap tempo uses one interval and requires reopening a menu for each tap. Region analysis is restricted to one slice.

Plan: score periodic attacks and refine the beat period at sample resolution, reject weak evidence, suggest first beat and meter, add a multi-tap control and arbitrary analysis range, retain user overrides, align effects and Note Lab to the working grid, and verify synthetic signals plus the Windows build.

### Phase 5 result

Implemented in 2bfce54. The detector now fits a constant beat grid, reports confidence and suggests a meter when accents support one. Added range analysis, tap averaging, tempo alternatives, first beat adjustments and bar fitting. See the [tempo guide](docs/TEMPO.md).

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51216947427) passed both CTest targets and the installer check. Verified the downloaded archive checksum and reviewed the compact screenshot. FL Studio playback and real music remain untested. Tempo drift requires manual range selection. Next is Phase 6 keyboard and performance effect verification.

## Phase 6 / Performance keyboard

Baseline a225dcf has 21 slice keys, 15 effect bindings and basic finite-output tests. Grain burst retriggers the slice origin, tape stop can freeze at DC, latch transitions can strand effects and reducing polyphony leaves excess voices running.

Plan to correct those behaviors, separate mouse and MIDI ownership, improve voice stealing and transitions, then test audible changes, rhythmic timing and release behavior in Windows Release.

### Phase 6 result

Implemented mouse velocity and sliding, independent effect holds, latch cleanup, release-aware voice stealing, short fades on voice retirement and immediate voice limit changes. Grain Burst captures a local window. Tape Stop reaches silence. Sweep works with a dry filter. Release duration is captured on note-off. See the [performance guide](docs/PERFORMANCE.md).

The first Windows test exposed a one-frame grain timing error. Commit d253b94 uses integer frame counts and passed both [Windows Release tests and installation](https://github.com/treezysosa/DS-Boy/actions/runs/51218828021). Real controller, FL Studio and listening checks remain open, including clicks during rapid effect combinations. Next is Phase 7 review of the seven sound design panels and DSP.

## Phase 7 / Sound design and DSP

Baseline 413f4d6 has seven panels and 33 dials. Echo sets send level only. Delay tap changes jump, release can continue rising during attack, smoothing and peak decay depend on rate or block size, and a transient clip can vanish before repaint.

Plan to add a compatible delay balance, crossfade tap changes, capture release level, normalize smoothing and metering, guard against invalid inputs, and verify panel output plus previous phases on Windows.

### Phase 7 result

Commit 7759492 adds Delay Mix at the end of the parameter list, crossfades delay taps, blends filter mode transitions, normalizes smoothing by sample rate and captures the envelope level at release. Start and End apply at the next trigger. Input parameters and output samples have finite-value checks. Each channel has an independent one-second clip warning.

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51220201291) passed 2/2 CTest targets and installation verification. Checked the archive digest and compact screenshot. See the [panel guide](docs/SOUND_DESIGN.md). Listening tests, CPU profiling and FL Studio automation remain open. The processor reads automation targets once per block. Next is Phase 8 playback, tempo synchronization, CLEAN and variations.

## Phase 8 / Playback and variations

Baseline 42f877d reads host PPQ, transport, meter and tempo and supports chromatic triggering, editable trims and looping. CLEAN blindly overlaps two grains. RANDOM repeats fixed seeds, can leave looping previews active and loses the restore point when the editor closes.

Plan to implement bounded waveform-matched overlap-add on the resident sample, retain separate pitch and playhead clocks, test live and offline timing, improve transport edge cases and add reversible, regenerated variation banks.

### Phase 8 result

Commit 87563fd implements stereo waveform-matched CLEAN, corrected gate phase for negative PPQ and reversible 12-take banks. Preview a slice or FULL source once, regenerate, keep or restore across editor reopen. See [playback guide](docs/PLAYBACK.md).

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51345681089) passed both CTest targets and installation verification. The ZIP passed integrity and checksum checks. Real music listening tests, FL Studio integration and high-polyphony profiling remain open. Very short slices and large ratios may repeat or soften transients. Next is Phase 9 MIDI, automation, presets and project restoration.

## Phase 9 / MIDI, automation, presets and project restoration

Baseline abbb546 includes timestamped note events, APVTS and a single cutoff mapping, three factory patches, file dialogs and asynchronous project restore. Preset management relies on Explorer. Restores trust filenames, and an immediate save can miss a just-learned controller.

Plan to extend controller learning across the sound panels without changing automation IDs, add preset library operations and validation, version project snapshots, verify decoded audio before attaching edits and exercise round trips and failure cases on Windows.

### Phase 9 result

Commit 57ec5df adds per-instance MIDI Learn for 34 dials and faders, coalesced parameter notifications, user preset browsing, renaming and recycling, schema 2 session snapshots and decoded audio checks. Existing parameter IDs remain unchanged. The [project guide](docs/PROJECTS.md) explains collecting, relinking and migrating older saves.

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51347449999) passed 2/2 CTest targets, VST3 module loading and the installer check. Verified the ZIP and checksum. FL Studio automation recording, physical controllers and Recycle Bin behavior still need manual validation. Older saves cannot verify source identity. Skin preferences and independent monitor placement await phases 12 and 13. Next is Phase 10 WAV export and FL Studio workflow.

## Phase 10 / WAV export and Playlist workflow

Baseline 6f3e393 has a background WAV renderer, external file drag and basic round-trip tests. Progress restarts per file and normalization pass, a cancelled batch can leave partial output, active repeats can retrigger into tails, and the selected variation lacks an explicit export action.

Plan to isolate export requests, protect sources and existing destinations, stage batches, separate terminal states, add a current-take action, improve rate conversion and verify generated files with the Windows decoder. FL Studio Playlist acceptance needs an actual host.

### Phase 10 result

Commit 058640a adds current variation export, original-audio rate conversion, staged batches, aggregate progress, separate cancellation and failure messages, export preference recall and a shortcut to the last destination in Explorer. Voice repeats stop before the optional six-second decay. See the [WAV guide](docs/EXPORT.md).

The [Windows Release build](https://github.com/treezysosa/DS-Boy/actions/runs/51348937633) passed both CTest targets and installation verification. Verified archive integrity and checksum. FL Studio Playlist import, external drag and live CPU performance require hands-on validation. No direct Playlist insertion. Next is Phase 11 Note Lab.

## Phase 11 / Note Lab

Baseline 3f433fd includes a shared FFT view, basic pitch extraction, note editing, a major triad shortcut and MIDI output. SYNC transposes audition notes, selection loops use the full file, pitch detection follows strong harmonics, and edits can exceed the visible timeline.

Plan to improve monophonic detection, separate audition clocks, implement phrase loops and group edits, add scale-based generation and MIDI export choices, then test generated signals, project edits, audition and exported tracks in Windows Release.

### Phase 11 result

Commit 732c41b adds normalized difference pitch estimation, confidence filtering, FFT band display, group editing, six generation choices, selected phrase loops, independent oscillator timing and three MIDI export choices. See the [Note Lab guide](docs/NOTE_LAB.md).

[Windows Release](https://github.com/treezysosa/DS-Boy/actions/runs/51350755961) passed 2/2 CTest targets, VST3 loading and the installer check. Reviewed the Windows Note Lab snapshot and verified the archive digest. Quick Grab remains monophonic. Real recordings, FL Studio MIDI import and external drag require manual checks. Next is Phase 12 independent connected windows.

## Phase 12 / Connected windows

Baseline fac3e1d owns Note Lab inside the sampler editor. Closing the sampler destroys the floating view, placement is lost and there is no docked fallback. Both already use one processor and shared sample.

Plan to move the workspace lifetime to the processor, reparent one Lab between a native window and an embedded view, remember bounds in logical pixels, recover unavailable displays, and exercise editing, host editor recreation, isolation and cleanup on Windows.

### Phase 12 result

Commit 5feb969 retains a shared Note Lab through sampler editor recreation, adds docking and floating, saves logical window bounds and handles unavailable displays. The header shows the shared file, waveform and tempos. The sampler follows Note Lab playback. See the [window guide](docs/WINDOWS.md).

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51352784558) passed both CTest targets and installation verification. Verified the archive checksum and reviewed the docked view. Main editor placement is host-controlled. Physical mixed-DPI monitor changes and FL Studio wrapper behavior remain untested. Next is Phase 13 color skins.

## Phase 13 / Ten color skins

Baseline 4266e9a uses global aqua and violet constants, fixed button colors and a precolored FFT image. There is no preference storage or skin selector.

Plan to centralize ten palettes per processor, provide live preview with cancellation, persist manual and random startup settings independently of project state, recolor both workspaces and test layout, audio, MIDI, state and instance isolation on Windows.

### Phase 13 result

Commits 1d4b5ab and 9c19826 add ten color palettes with live preview, cancel, default reset and Random Color on Startup. Each instrument shares one theme manager between the sampler and Note Lab. Appearance preferences persist separately from audio presets. See the [skin guide](docs/SKINS.md).

[Windows Release](https://github.com/treezysosa/DS-Boy/actions/runs/51355899281) passed both CTest targets and installer verification. The first gallery was blank. Flushing drawing before PNG capture fixed it. Verified the new archive checksum and reviewed the gallery. Simultaneous launches in separate processes can still repeat a color. Next is Phase 14 optimization, testing and installation.

## Phase 14 / Windows validation

Baseline c1a7f1c installs both formats unconditionally and tests registration. Plan to reduce per-voice work, exercise two instances across buffer sizes, validate the installed VST3 with pluginval, add optional shortcuts and offline documentation, then test removal and preservation of user files. Physical devices and FL Studio require a Windows workstation.

### Phase 14 result

Build f005964 passed both Windows CTest targets, installed VST3 pluginval level 5, 18 dual-instance playback configurations and full and selective install/uninstall checks. See [test results](VALIDATION.md) and [setup guide](docs/INSTALL.md). The DSP loop now respects the configured voice limit, shares pitch conversion across voices and skips unused filter modulation. Standalone fallback tempo has an independent selector. ASIO configuration requires a local SDK.

Status is engineering preview. Next verify FL Studio on physical Windows machines, test WASAPI, MIDI and optional ASIO, profile long sessions, check other hosts and complete licensing and code signing review. Those checks remain open.

## 0.1.1 / FL Studio loading investigation

A user reported an error adding the instrument. The exact cause remains unknown. Remove the external MSVC runtime dependency and test processing before preparation, with invalid sample rate or undersized output, and after release. Keep VST3 IDs unchanged. Verify the installed module with pluginval and check binary imports.

[Build 8bf8a39](https://github.com/treezysosa/DS-Boy/actions/runs/51477136814) passed Windows CTest, installation and pluginval level 5 including cold and warm loads and opening the editor while processing. Inspected both packaged binaries and confirmed no MSVCP140 or VCRUNTIME140 imports. ZIP SHA-256 33fb51652f03cf898af85fc357bc12a8a0a895fcb0c39a2c005f8e7602cdf125. FL Studio Channel Rack loading still needs confirmation on the affected PC.

## 0.1.2 / Compact sampler

The user confirmed 0.1.1 opens in FL Studio. Reduce the default from 1260 × 850 to 945 × 638 and the minimum to 756 × 510. Keep host DPI handling separate, scale the original panel and test button hit positions at three sizes. Keep floating Note Lab independent.

[Build 64a363d](https://github.com/treezysosa/DS-Boy/actions/runs/51487986129) passed Windows CTest, pluginval and installer checks after making the test editor visible and correcting half-pixel rounding. Verified the 945 × 638 capture and archive checksum. Check the new size and resize handle in FL Studio on the user's display.

## 0.2 / Wave editing and recording

The 0.1.2 instrument has no input bus. Keep its identity, add a separate stereo Mixer effect and use one editor for both. Add waveform selection, asynchronous edits, range transport, undo, and input capture. Check pass-through, triggered recording, editing, restoration and both installed modules on Windows.

[0.2.0 build b7c0fbf](https://github.com/treezysosa/DS-Boy/actions/runs/51491695752) passed CTest, installation checks and pluginval level 5 for both modules. [Editor](docs/WaveEditor.png) and [FX recorder](docs/Recorder.png) reviewed. Verify FL Studio routing, host transport and keyboard focus on Windows next. This implementation covers common editing and capture workflows. See the guide for differences from Edison.

## 0.2.1 / Sampler-only release

Remove the secondary workspace, pitch analysis, note audition and export, and the separate Mixer recorder. Retain legacy note state for project compatibility, keep the instrument ID and replace the sampler shortcut with WAVE. Test upgrade cleanup with a simulated previous FX bundle and preserve user content.

[Build 4c54117](https://github.com/treezysosa/DS-Boy/actions/runs/51493526087) passed CTest, pluginval level 5, simulated legacy bundle cleanup and installer tests. Verified the ZIP and reviewed both toolbars. Upgrade removes the old Mixer module from the standard install path. Export important MIDI or Mixer work in the old version before upgrading. FL Studio host confirmation remains open.
