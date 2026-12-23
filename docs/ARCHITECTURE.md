# Windows architecture

## Build boundary

CMake generates a Visual Studio x64 solution. The VST3 and standalone wrappers link the same JUCE processor. DS BOY targets Windows 10 and 11 on Intel and AMD x64. The build requires MSVC 19.30 or newer and the Windows SDK. CMake fetches JUCE 8.0.6 and checks the checkout revision. Set FETCHCONTENT_SOURCE_DIR_JUCE to an existing Git checkout of that revision for local dependency reuse. Compilation and installation use the network only for setup dependencies. Runtime DSP and analysis are local.

The code currently uses one production translation unit. The headers below are organized by responsibility and included from Plugin.cpp in dependency order. They are not independently linkable libraries. Presets.h is included inside Editor. Keep the existing manufacturer code, plugin code and parameter identifiers stable for project recall.

| Responsibility | Files under src |
| --- | --- |
| Host integration, audio callback, asynchronous handoff | Plugin.cpp, Base.h |
| Background decode, waveform peaks, FFT and monophonic pitch | SampleLoader.h, Analysis.h |
| BPM scoring and slicing | Tempo.h, Chop.h |
| Note mapping, voice playback, performance keys and sound processing | Midi.h, Engine.h, Effects.h |
| Parameter layout, user presets and project serialization | Controls.h, Presets.h, State.h |
| Offline WAV renderer and MIDI writer | Export.h |
| Main editor, waveform and shared controls | Editor.h, Wave.h, Theme.h |
| Piano roll and secondary window | Lab.h, LabWindow.h |

The Windows installer is defined in setup.iss. The CI workflow installs into the temporary runner and copies the installed bundle and executable to the artifact.

## Thread boundaries

* Each processor owns its parameters, model, queue, engine and worker pool. The sampler and Note Lab share the processor. The processor retains one LabWorkspace. The host manages the sampler editor.
* Worker jobs decode into private storage in chunks. A generation number invalidates earlier loads. Each job has a separate progress counter. Completion passes through a protected mailbox to the message-thread timer. Replacement, progress and error handling do not require disk operations in processBlock.
* Collection and tempo rescoring use the same per-request generation guard as decoding. The collector copies to a temporary file before switching the saved path. A separate cancellation flag belongs to the offline WAV renderer.
* The message thread publishes a sorted immutable project. The single audio reader pins and rechecks the published pointer. The publisher retains the pinned snapshot and reclaims old snapshots away from the callback. This protocol assumes one processBlock call at a time per instance.
* Mouse events use a fixed single-producer FIFO. Host events use offsets in the MIDI block. The callback reads atomic parameter values, runs preallocated voices and updates atomic meter and playback fields. Delay memory is prepared before playback. Voice stealing and Note Lab polyphony are bounded. The FIFO currently drops events on overflow. Dedicated stress and allocation tracing are outstanding.
* Project restoration stages the host state, then loads the referenced audio asynchronously. Wait for analysis before rendering immediately after reopening. Offline WAV export snapshots project data and runs a separate engine on a worker.
* At shutdown the processor stops its timer and waits for its worker pool. The callback does not join worker threads.

## Tests

The release preset builds the instrument smoke harness and FactoryCheck. The latter runs in a separate Windows process without linking the instrument. It loads the built VST3 module, initializes it, queries its registered classes and unloads it. This covers the factory boundary. A DAW still needs to instantiate and exercise the processor and editor. Use VALIDATION.md for the manual acceptance pass.

## Phase 8 playback

The original fixed two-head blend could cancel mismatched phases. A Fourier phase vocoder would need per-voice spectra and frame buffering. For random-access PCM the implementation instead uses bounded time-domain matching in Stretch.h. Each active stretched voice stores two cursors and a hop counter. The search uses fixed-size local arrays, 16 comparison points and at most 82 candidate offsets per hop. No sample copies, new libraries, FFT plans or worker waits are introduced. Host latency compensation is unnecessary for this resident-source path. Synchronized voice starts can concentrate the search work in one callback. Profile that case before release.

Variations.h lives on the message thread inside the processor. Presets.h updates six existing APVTS parameters and queues an audition with source 17, separate from the mouse and MIDI channels. The audition ignores looping and roll retriggers. Processor and editor share a single bank.

## Phase 9 state and MIDI

Controllers.h keeps independent atomic bindings and pending values per processor. Message-thread learning arms a single target. Each matching CC updates the current block at the event offset. The processor timer publishes coalesced updates through existing APVTS IDs. State capture overlays pending controller values on a copy so it can save a movement before the next timer tick.

Schema 2 stores mappings by parameter ID in a Controllers child and retains the legacy cutoff assignment. Restoring older state migrates the single CC field and supplies the historical balance for patches predating Delay Mix. PresetFiles.h handles library files on the UI thread. The host and preset paths queue the same validated parameter tree. Source decoding, content tagging and analysis use the sample worker. Matching is required before editing data is applied to a tagged source.

## Phase 10 WAV rendering

WaveExport snapshots an immutable source reference plus copied project and control data. A processor-owned worker uses a separate Engine, resetting the delay history, noise generator and voices between passes and slices. Normalization progress advances across both passes and across files with equal weight per slice. Original-rate audio is read directly. Rate conversion for original audio uses a 64-tap windowed sinc. Processed output runs the live DSP at the destination sample rate.

The worker owns temporary files until the WAV writer flushes and closes. Batch staging uses a unique sibling directory and a final directory move. Individual files and batch directories have distinct success states. The UI owns the destination path and initiates Windows file drag. The audio callback performs no file I/O.

## Phase 11 Note Lab

Analysis.h computes the FFT, captures peak energy across each musical bin range and passes gated frames to Pitch.h on the sample job. The pitch detector uses averaged decimation, a cumulative mean normalized difference function, parabolic period refinement and a spectral harmonic consistency check. Twenty-millisecond observations merge into editable note candidates. The original candidates belong to the shared sample. Project notes remain separately editable.

Patterns.h generates bounded phrases relative to a tonic. LabTools.h holds selection editing and MIDI export choices. An audition snapshot carries the selected events and time bounds without replacing the saved roll. The audio thread advances its score cursor in sample time and its 32 fixed oscillator ages in output seconds. This keeps the note frequency stable when SYNC changes the playback rate.

## Phase 12 window ownership

LabWorkspace is a processor-owned component created on demand. It owns one Lab editor. The DocumentWindow borrows the workspace via setContentNonOwned, and the embedded mode parents it to a weakly tracked sampler editor. Detachment removes the old parent before installing a new one. Host editor destruction leaves the floating window alive and disables docking until a new editor attaches. Hiding the workspace stops its redraw timers. Processor teardown releases the native peer and its listeners before destroying the underlying state.

LabPlacement uses JUCE logical display work areas, including negative monitor coordinates. The sampler stores width and height only. Note Lab stores its own floating rectangle and docking preference. The host retains control of the top-level VST3 editor position. The audio callback has no window responsibilities.

## Phase 13 appearance

Palette.h defines the ten shared color sets. Each processor creates a ThemeManager once. The active index belongs to the instance. A small XML preference file supplies defaults to future instances. SkinPicker.h stages a preview and can revert it without touching the project tree. The sampler, waveform, both Lab containers and JUCE look-and-feel read the same manager. Change notifications invalidate the views on the message thread. The Lab display maps cached FFT brightness through a 256-entry color table when gain or palette changes. The original spectrum and source samples remain unchanged.

The audio callback never reads the theme, performs preference I/O or chooses random colors. Color previews do not publish a project snapshot or reset DSP voices.
