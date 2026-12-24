# Windows validation

## Automated coverage

GitHub Actions configures the x64 MSVC Release targets. The smoke suite in tests/Checks.h decodes five synthetic audio files, constructs the JUCE editor, analyzes repeated 440 Hz pulses, checks equal slicing, verifies 21 white and 15 black assignments and delivers a MIDI event at sample 128. It exercises each effect for finite output and release, then reopens a rendered WAV and a MIDI file. A successful run verifies those cases only. It does not establish perceptual quality or host compatibility.

## FL Studio acceptance pass still required

Run on Windows 10 and 11 with an x64 Intel and AMD PC. Record the Windows build, FL Studio version, CPU, driver, audio block size and sample rate with each result.

1. Install into a clean profile. Scan in FL Studio with plugin verification enabled. Check that the instrument appears once and loads with stereo output and MIDI input. Start and quit the standalone app with and without a MIDI keyboard.
2. Try 44.1, 48 and 96 kHz at 64, 256 and 1024 frames. Compare attack timing in live play and offline bounces. Check low notes, overlapping gates, voice stealing, bank changes, latched effects, note-off, panic and rapid automation.
3. Load mono and stereo loops, a sustained note, silence and a long compressed file. Cancel, replace and close the editor during analysis. Confirm the newest file wins. Compare beat estimates and transient locations to labeled recordings and inspect uncertain responses.
4. Edit boundaries, automate cutoff, save an FLP, restart FL Studio and reopen it. Check project recall, missing-file recovery, managed copies, preset browsing and multiple independent instances.
5. Open both windows, change DPI from 100% to 200%, move between monitors and close each window. Test Quick Grab on isolated melody and polyphonic material. Verify the orange confidence markings, selection editing and MIDI import at different project tempos.
6. Export all resolutions and channel modes. Compare lengths, sample peaks, panning, tails and normalized output against live playback. Test Explorer import, drag-out to Playlist and MIDI drag-out separately.
7. Repeat host loading and recall in Live, Studio One, Cubase, REAPER and Bitwig. Test uninstall and confirm user samples and presets survive.

## Preview boundaries

* The working grid assumes a fixed tempo. Confidence combines onset correlation with grid coverage and beat matches. It is not a calibrated probability. The user chooses the meter with optional accent-based suggestions. Beat mode follows nearby attacks around a fixed grid. It does not track cumulative tempo drift.
* CLEAN is a granular prototype. Extreme ratios, interleaved effects, short loops and abrupt changes can cause artifacts. Timing, click suppression, CPU headroom and sound quality still need profiling and listening tests.
* Quick Grab estimates one pitch at a time. It can miss short notes and confuse harmonics. Piano audition uses generated partials. Selected groups support copy, paste, velocity and deletion. Drag edits affect one note. Playback uses the sample duration.
* The sample is memory-resident. Project restoration is asynchronous, so immediate offline bounce before loading completes can miss notes. Sample collection copies the file on demand and is not a portable embedded project. User presets use native file management.
* Audition, file drag, standalone device handling, live window lifetime and installer behavior require interactive Windows validation. No real DAW session is part of CI.

## Preview build beb6d6b

[Windows run 51207817730](https://github.com/treezysosa/DS-Boy/actions/runs/51207817730) passed the smoke suite, silent installer execution and installed-path checks on Windows Server 2022. The archive contains the installed x64 app and VST3 bundle. The plugin exports GetPluginFactory. The octave captions on the small piano keys can be hard to read at default height. Use Range to show fewer octaves or enlarge Note Lab.

ZIP SHA-256 is `8baf1c710f9e949f7dadfb16aec4d3510a4618521470d7d5db6a3057a0f6a8ac`.

## Phase 1 build 7016a33

[Windows CI](https://github.com/treezysosa/DS-Boy/actions/runs/51209254825) passed both CTest suites and verified the installed paths on Windows Server 2022. See [the progress log](DEVELOPMENT_PROGRESS.md) for the test matrix and limits. The ZIP includes the documentation snapshot at build time. For current commands use the repository README.

ZIP SHA-256 is `38615089623794b9684dc4490602d2393d291c67a7bc12821bb7a95593166983`.

## Phase 2 build d34280a

[Windows CI](https://github.com/treezysosa/DS-Boy/actions/runs/51212155508) passed the instrument and VST3 factory suites, installer execution and installed path checks. Interface tests rendered at 150% for logical sizes 1080 × 720, 1260 × 850, 1680 × 1050 and 2120 × 1400. The compact and large screenshots use actual MIDI events with synthetic pulses. The control bounds check covers visible direct editor children excluding the resize handle. Live host and monitor transitions remain untested.

ZIP SHA-256 is `3adf011027b03e9c3cd2f6cfe220bc97766d8845fbccaf5f90eed5b86534d31f`.

## Phase 3 build 8d4a67b

[Windows CI](https://github.com/treezysosa/DS-Boy/actions/runs/51213655870) passed both suites and the installer check. tests/Samples.h exercises the editor drop handler with WAV, AIFF, Ogg Vorbis, FLAC and MP3 fixtures and waits for background jobs before applying results. The generated 64-second stereo WAV contains 3,072,000 frames at 48 kHz with a silent left channel. The test checks a pitch of A4, stereo preview isolation, cancellation, replacement, failed imports, managed copy integrity and missing-file relinking. The 60,000,000-frame threshold is a metadata test. The export cancellation isolation test simulates an active render flag. Native file dialogs, actual Explorer drag-and-drop, full memory pressure and FL Studio remain unverified.

ZIP SHA-256 is `97d8fb0a904f8c00e44eb6d569ce53c2f1e2bade43a9d428afd80f5acc38bf69`. For the current sample instructions use the repository guide, which was written after the build.

## Phase 4 build 26ca6fa

[Windows CI](https://github.com/treezysosa/DS-Boy/actions/runs/51215270712) passed both CTest suites and installation. tests/Chopping.h uses synthesized stereo pulses including an off-grid right-channel attack at 44.1, 48 and 96 kHz. It checks all eight modes, two meters, five divisions, triplets, phase offset, quantization, short tails and rejected spacing. The 48 kHz case also exercises editor actions for marker insert, move, erase, reset, history, stored options, encoded cuts and MIDI 60 on bank 2. Tests invoke editor methods rather than driving native mouse input. Smart Chop accuracy on representative recordings and host workflow remain unverified.

ZIP SHA-256 is `894028c5b5a7ee1af2a5cf7d71c5446b7805cf14723db7431076ea9c1856780c`. Use the repository chopping guide for the latest instructions.

## Phase 5 build 2bfce54

[Windows Release run](https://github.com/treezysosa/DS-Boy/actions/runs/51216947427) passed both tests including the VST3 module check and subsequently verified installation. [Download archive](https://github.com/treezysosa/DS-Boy/actions/runs/51216947427/artifacts/17613607896) verified against GitHub SHA-256 `47d6eec416f27b5846a5c3146539936fb361627a386de5a41f0bf37abc262c29`.

Generated pulse tests covered eight tempos from 45 to 180 BPM at 44.1, 48 and 96 kHz. Checks included uncertain inputs, mixed-tempo region selection, beat alignment, meter, tapping and manual corrections. A simulated 140 BPM host with a 100 BPM sample exercised sync. Listening tests on music and FL Studio validation remain open.

## Phase 6 build d253b94

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51218828021) passed 2/2 CTest targets and the installation check. The downloaded [ZIP](https://github.com/treezysosa/DS-Boy/actions/runs/51218828021/artifacts/17615756709) passed integrity checks and matched GitHub SHA-256 `9701d09d8ec3c6f91d1e4c731b5d638f437296e6e048c4e5c27602fc4af734b4`.

The first run of ba59979 failed the 45 ms grain repeat comparison. The corrected renderer passed the original tolerance and ten mid-slice repeat comparisons at 48 kHz. An isolated numerical harness also checked 100 grain periods each at 44.1, 48, 88.2, 96 and 192 kHz.

tests/Performance.h compares all 15 black-key effects with a dry signal and checks specific timing or level behavior for gates, rolls, tape stop, grain burst, delay throw and release. It also exercises velocity, effect ownership, latch clearing, voice limits, stealing, one-shot and loop behavior. Audio differences alone cannot establish musical quality. Mouse gestures, hardware MIDI and FL Studio still require hands-on testing.

## Phase 7 build 7759492

[Windows build and tests](https://github.com/treezysosa/DS-Boy/actions/runs/51220201291) passed both CTest targets, including VST3 module loading, and verified the installed app and VST3 paths. Extracted the [ZIP](https://github.com/treezysosa/DS-Boy/actions/runs/51220201291/artifacts/17615927826) and verified its SHA-256 `9f1f2a265c6b2d5b4c7f365f0b993f55fd6f3a5d956bd147aff034ccc70ca1c6`.

tests/SoundDesign.h changes one of 34 dials at a time on a synthetic stereo patch and checks that rendered audio changes. Additional tests check filter passbands, quantization and hold, per-channel clipping, invalid input, and parameter bounds. At 44.1, 48 and 96 kHz the suite checks alternating stereo echoes, delay tap transitions, smoothing time, release during attack and finite output under rapid filter changes. tests/Interface.h checks the new Mix attachment and control bounds at four editor sizes. Reviewed the 1080 by 720 Windows snapshot.

These checks do not measure perceptual quality, CPU load, audible clicks under host automation or FL Studio compatibility.

## Phase 8 build 87563fd

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51345681089) passed 2/2 CTest targets, VST3 module loading and installer verification. The [archive](https://github.com/treezysosa/DS-Boy/actions/runs/51345681089/artifacts/17668263188) passed ZIP integrity testing and matched SHA-256 `41babe872025e0965bdfe0579c74d276038afcf774d0ff1753ca88489bd74b61`.

tests/Playback.h checks 18 combinations of MIDI 48, 60 and 72 at 75 and 140 BPM against a 100 BPM source at 44.1, 48 and 96 kHz output. All measured frequencies were within 1 Hz of target and durations within five frames. Opposite-polarity channels remained aligned. Additional checks covered trimmed loops, one-shot auditions with LOOP enabled, all 12 variation selections, regeneration, editor reopening, restore and keep. tests/Checks.h reopened a 1.5× CLEAN render and verified 128000 output frames from 192000 input frames.

Synthetic pitch and duration checks do not cover perceived quality on music, host transport behavior in FL Studio or worst-case real-time CPU load.

## Phase 9 build 57ec5df

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51347449999) passed 2/2 CTest targets and verified installation of the VST3 and standalone application. Checked [archive](https://github.com/treezysosa/DS-Boy/actions/runs/51347449999/artifacts/17669646052) integrity and SHA-256 `f8686558464a849bbb2cb959496758caf66c66b49e77b4bda9c752ad7e01c748`.

tests/Projects.h learns CC74 at sample offset 128, saves before the UI timer runs and opens the preset in a second processor. It checks independent assignments, legacy CC migration, library discovery, rename collision handling, malformed input, host state replay, audio mismatch rejection and relinking. Restored values include DSP parameters, working and detected tempo, grid offset, meter, cuts, edited MIDI and Note Lab settings.

The suite injects MIDI through JUCE. It does not operate physical devices, the Windows Recycle Bin, native file dialogs or FL Studio. See [manual checks](docs/PROJECTS.md).

## Phase 10 build 058640a

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51348937633) passed 2/2 CTest targets, VST3 module loading and installation verification. The [download](https://github.com/treezysosa/DS-Boy/actions/runs/51348937633/artifacts/17669980857) passed ZIP integrity checks and matched SHA-256 `b36472801cad35e719a374f6887b842b54e0101a8e1b60e5a75a24c5cbc9aa7a`.

tests/WaveExport.h reopens generated mono and stereo files at 44.1, 48 and 96 kHz in 16-bit PCM, 24-bit PCM and 32-bit float. It checks headers, lengths, channel levels, processed slice gain and pan, normalization, throw and roll tails, invalid destinations, cancellation, batch ordering, folder collision cleanup and variation snapshot isolation. The live processor also receives a note during the background export test.

These tests do not establish glitch-free operation under host load. Verify Windows file dialogs, drag acceptance, tempo alignment and FL Studio Playlist playback manually using the [export guide](docs/EXPORT.md).

## Phase 11 build 732c41b

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51350755961) passed both CTest targets and installation verification. Extracted the [archive](https://github.com/treezysosa/DS-Boy/actions/runs/51350755961/artifacts/17669218766) and verified SHA-256 `8b60fa4e396a70320cbd33d2855ed27a3cd0b56b23b24a632415e508d72a80c8`. Reviewed the [Note Lab screenshot](docs/NoteLab.png).

tests/NoteLab.h checks a four-note sequence with a dominant second harmonic at 44.1, 48 and 96 kHz. Checks include FFT display energy, pitch, timing, duration, confidence, velocity, group movement, copy and paste, quantization, undo and redo, six pattern choices and three export scopes. A reopened type 0 MIDI file retained the selected triad, note lengths, 960 PPQ, 120 BPM and 3/4 meter. A simulated 140 BPM host against 100 BPM source material exercised A4 pitch stability, phrase wrap, mute and stop.

The test inputs are generated monophonic signals. Performance on recordings, native mouse interaction, DAW MIDI import and drag acceptance remain unverified.

## Phase 12 build 5feb969

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51352784558) passed 2/2 CTest targets, VST3 module loading and installation verification. Extracted the [package](https://github.com/treezysosa/DS-Boy/actions/runs/51352784558/artifacts/17670472908) and verified SHA-256 `2bf404cb3641dc83ea945ce198423d8b9220e9516d2d700c2598fb6a2a65858b`.

tests/Workspaces.h exercised native windows for two processors, independent resize, hiding and reopening, sampler editor destruction and recreation, undo and redo, docking and floating, serialized placement, sample replacement and peer cleanup. Synthetic work areas covered negative coordinates and unavailable displays. A 150% component snapshot verified scaled dimensions. Reviewed the [docked screenshot](docs/Docked.png).

An actual multi-monitor DPI transition and FL Studio wrapper behavior still need [manual checks](docs/WINDOWS.md). The standalone app exits when its main application window closes.

## Phase 13 build 9c19826

[Windows x64 Release](https://github.com/treezysosa/DS-Boy/actions/runs/51355899281) passed both CTest targets and installation verification. Extracted the [package](https://github.com/treezysosa/DS-Boy/actions/runs/51355899281/artifacts/17673260521) and verified SHA-256 `42ed8453558c010d442263e67973a8323ef9fa9ed0aca9e94cd7c8df6618829d`.

tests/Skins.h captures all ten skins in both workspaces, compares control bounds, verifies the original spectrum and serialized project state, and compares stereo output sample by sample with a second instance during playback. It also checks preview cancellation, preference persistence, 16 successive randomized starts, editor reopening and default restoration. See the [gallery](docs/Skins.png) and [picker](docs/SkinPicker.png).

These checks use synthetic audio and an isolated preferences file. FL Studio, physical hardware and simultaneous multi-process startup remain untested.

## Phase 14 Windows x64 preview f005964

[Windows Server 2022 runner](https://github.com/treezysosa/DS-Boy/actions/runs/51357907539) built MSVC Release x64. Both CTest targets passed. The installed bundle passed Tracktion pluginval 1.0.4 at strictness 5, seed 0x3064074. See pluginval.txt in the [ZIP](https://github.com/treezysosa/DS-Boy/actions/runs/51357907539/artifacts/17673781184). Verified archive integrity and SHA-256 `505686573db33fb5fcef4cf7d13ba09ca8309b34a3e5f6d863785f035e4a0771`.

Two processors played staggered looped notes using the synthetic pulse sample. Each combination checked independent starts, sustained voice activity and finite stereo output. The table shows elapsed milliseconds spent in both callbacks combined for about one second of audio. This is a light offline workload. It does not establish worst-case performance or device latency.

| Hz / frames | 32 | 64 | 127 | 256 | 512 | 1024 |
|---|---:|---:|---:|---:|---:|---:|
| 44100 | 13.86 | 13.28 | 12.93 | 12.98 | 13.09 | 12.86 |
| 48000 | 14.70 | 14.30 | 14.21 | 14.02 | 13.87 | 14.77 |
| 96000 | 26.27 | 25.47 | 24.61 | 24.25 | 23.68 | 24.73 |

Silent full, VST3-only and standalone-only installation and removal passed. The workflow checked the manual, desktop shortcut selection, preservation of a preset marker and a WAV checksum. For reproduction see README.md and .github/workflows/windows.yml.

Pending manual verification on Windows 10 and 11 includes normal-user launch, device changes, mixed-DPI screens, long sessions, high polyphony and project recall. Run [the FL Studio checklist](docs/INSTALL.md) first, then repeat the instrument workflow in Ableton Live, Studio One, Cubase, REAPER and Bitwig Studio. No DAW or hardware compatibility is certified. The optional ASIO configuration was not built. Review licensing and signing before distribution.

## 0.2.0 wave editor / b7c0fbf

[Windows run](https://github.com/treezysosa/DS-Boy/actions/runs/51491695752) passed CTest, pluginval strictness 5 on DS BOY and DS BOY FX, and the installer workflow. Verified the ZIP SHA-256 `edf3c6782a26a43c09a691a5a6e6be9b6fabe9197d839078dca1f8f4c5151c79`. tests/Desk.h checks stereo pass-through, silence before triggering, recorded sample count and amplitude, range looping, reverse, undo, redo, saving a 200-frame selection and a cut/paste round trip. Both module logs are in the package.

Manual testing still needed for FL Studio Mixer routing and transport, APPEND, long recordings, key interception, real audio devices and older project recall. The previous instrument was user-confirmed in FL Studio. The new effect has only been validated in automation.

## 0.2.1 / Sampler only

[Windows x64 run](https://github.com/treezysosa/DS-Boy/actions/runs/51493526087) passed CTest, instrument validation and installer checks. The runner staged the previous FX bundle layout with test files and verified removal. The archive contains one VST3, standalone and installer. SHA-256 `09f4f8592b274c6e06c1701245b8025de75aa5882385ec181b8b479f3629a2c9`. FL Studio project migration remains untested.
