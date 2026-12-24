# DS BOY Wave Editor

Install the VST3 instrument for the FL Studio Channel Rack or use the standalone app. Open a file to begin.

## Edit

Click the empty display or OPEN to load audio. Click a start point or drag across the waveform to select a range. Double-click to select all. The triangle previews, the infinity button repeats and the square stops playback. Scroll the wheel to zoom at the pointer, drag the bottom strip to navigate, or use FIT.

With no selection, processing and SAVE AS apply to the whole sample. PASTE inserts at the cursor or replaces the selection. It requires matching sample rates. CUT on the full sample copies it, since an empty sample cannot be processed. Crop, reverse, silence, remove DC with DC FIX, normalize to 99% peak with NORM, apply linear fades or adjust gain. MARK inserts a slice at the cursor or selection start. CHOP uses the sampler settings. FIND BPM analyzes the selected range or whole file.

With editor focus, use Space, Delete and Ctrl+A/C/X/V/Z/Y/O where the host passes shortcuts through. The toolbar also works when the DAW captures keys.

## Save and perform

SAVE AS writes a dry 32-bit float WAV. EXPORT opens the existing sampler export options for processed audio, slices and variations. Drag a saved file from Explorer into the Playlist. Direct native Playlist placement is unavailable.

Edits create separate files under Documents/DS BOY/Edits. Keep these files with your projects. Length-changing edits reset slices. UNDO and REDO restore audio edit snapshots including those data. The history is memory-limited and clears when loading another file or reopening the project. Save before replacing a sample. Use the sampler's separate undo controls for slice edits.

SAMPLER reveals the original keyboard, effects, presets, skins and chopping controls. WAVE returns here.

This is an independent editor. Advanced Edison tools such as spectral repair, scripting, convolution reverb, unlimited disk recording and native FL Studio commands are outside this build.
