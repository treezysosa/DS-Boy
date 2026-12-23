# WAV export and FL Studio

## Make a loop for the Playlist

1. Load audio, confirm SAMPLE BPM and set the first beat. Use AUTO CHOP or EDIT to define a region. Play it on the keyboard and check both output meters.
2. Enable SYNC to render at the host tempo. CLEAN preserves pitch when changing speed. With both controls off, changing the DAW tempo does not change the file length.
3. Open SETTINGS and choose the destination sample rate, bit depth and channels. Start with your project rate, stereo and 24-bit PCM. Turn off the tail for a loop that must end on the grid. The Windows save dialog title summarizes the settings.
4. Choose EXPORT WAV and select the material below. Enter a new filename and choose a writable destination. Watch the progress above the keyboard. Wait for the saved name.
5. Choose **EXPORT WAV → Show last export in Explorer**, then drag the WAV from Explorer into the FL Studio Playlist. After a successful single-file render you can also drag from the EXPORT WAV button if the host accepts external file drops. Use Explorer if the host ignores the drag.

FL Studio controls file import and placement. Direct Playlist insertion is unavailable. These host steps still require hands-on verification.

## Choose what to render

| Menu option | Result |
| --- | --- |
| Full processed | One pass of the whole sample with Start and End trims and current processing |
| Selected slice processed | One pass of the selected waveform slice, with trims relative to that slice |
| All slices to new folder | One processed WAV per slice, in marker order across every bank |
| Original audio | Entire decoded source without trims, tempo changes or sound effects. Rate conversion, channel choice and optional normalization still apply |
| Current variation / Take N | Appears after choosing a RANDOM take. Uses the current settings and selected slice, or the full source in FULL mode. Export before choosing Keep if you want the take label |

For a batch, the name in the save dialog sets a prefix. Entering Drums.wav creates a new Drums slices folder with Drums-0001.wav, Drums-0002.wav and so on. An existing folder gets a numbered sibling. Each file starts with fresh voices and empty effects buffers.

## Settings and timing

* Rates are 44.1, 48 and 96 kHz. Choose 16-bit PCM, 24-bit PCM or 32-bit float. Mono averages the two channels, so opposite polarities can cancel. Stereo preserves the left and right outputs.
* Normalize performs a peak scan and a second render. Each non-silent file targets 0.99 peak. Leave normalization off to preserve level relationships between slices. Reduce output gain if integer exports clip.
* The optional six-second tail stops voice retriggers and noise generation at the end of one pass while letting the filter and delay decay. A long delay or high feedback can outlast the tail. Original audio has no tail.
* Export captures the current source, cuts, parameter values, active performance effects and tempo when you select the mode. Use LATCH before exporting to hold an effect. The file starts on a fresh effect clock. Live MIDI gestures, Note Lab audition and future host automation are excluded. LOOP and GATE are disabled for rendering.
* The project saves rate, depth, channels, normalization and tail preferences. The default is 48 kHz, 24-bit stereo without normalization or tail.

## Cancellation and recovery

CANCEL WAV requests cancellation between blocks. A single file replaces its destination only after the writer finishes. A batch renders in a temporary sibling folder before publication. Cancellation or failure triggers cleanup. An interrupted process or locked files may leave a folder prefixed .dsboy- on disk. Check available space and permissions before retrying. Use a different name from the source or collected copy. Back up projects before replacing a previous export.
