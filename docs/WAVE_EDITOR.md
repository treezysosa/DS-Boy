# DS BOY Wave Editor

Install the VST3 component, then rescan in FL Studio with Verify plugins enabled. The installer includes two separate plug-ins. Each instance has its own project, undo history and clipboard.

| Where | Choose | Use |
|---|---|---|
| Channel Rack | DS BOY | Open files, edit and perform with MIDI |
| Mixer effect slot | DS BOY FX | Capture incoming stereo audio and edit it in the same instance |
| Windows app | DS BOY | Edit files and play the sampler |

## Capture a take

Put DS BOY FX on the Mixer insert carrying your audio. It passes incoming stereo through and adds audition audio. Monitor at low volume. Stop the source before previewing to avoid hearing both together. The instrument and standalone do not record Mixer input.

1. Click the trigger button to cycle through ON INPUT (first peak at or above 0.001), ON PLAY (host transport running) and NOW (next audio block).
2. Select the 10, 30 or 60 second limit. Enable APPEND to add a take to the current sample at the same rate.
3. Press the record circle. Start the source or transport as needed. The waveform fills from left to right. Press the square to stop, or let recording reach its limit. ON PLAY starts the take and does not stop it when the transport stops.
4. Allow the new file to finish analysis before saving the project. To move a recording to another instance use SAVE AS, then open the file there.

## Edit

Click the empty display or OPEN to load audio. Click a start point or drag across the waveform to select a range. Double-click to select all. The triangle previews, the infinity button repeats and the square stops playback. Scroll the wheel to zoom at the pointer, drag the bottom strip to navigate, or use FIT.

With no selection, processing and SAVE AS apply to the whole sample. PASTE inserts at the cursor or replaces the selection. It requires matching sample rates. CUT on the full sample copies it, since an empty sample cannot be processed. Crop, reverse, silence, remove DC with DC FIX, normalize to 99% peak with NORM, apply linear fades or adjust gain. MARK inserts a slice at the cursor or selection start. CHOP uses the sampler settings. FIND BPM analyzes the selected range or whole file.

With editor focus, use Space, Delete and Ctrl+A/C/X/V/Z/Y/O where the host passes shortcuts through. The toolbar also works when the DAW captures keys.

## Save and perform

SAVE AS writes a dry 32-bit float WAV. EXPORT opens the existing sampler export options for processed audio, slices and variations. Drag a saved file from Explorer into the Playlist. Direct native Playlist placement is unavailable.

Edits and recordings create separate files under Documents/DS BOY/Edits. Keep these files with your projects. Length-changing edits and new takes reset slices and Note Lab notes. UNDO and REDO restore audio edit snapshots including those data. The history is memory-limited and clears when loading another file or reopening the project. Save before replacing a sample. Use the sampler's separate undo controls for slice edits.

SAMPLER reveals the original keyboard, effects, presets, skins and chopping controls. WAVE EDITOR returns here. NOTE LAB opens the shared analysis workspace.

This is an independent editor. Advanced Edison tools such as spectral repair, scripting, convolution reverb, unlimited disk recording and native FL Studio commands are outside this build.
