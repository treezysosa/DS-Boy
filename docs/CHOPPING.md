# Chopping and editing samples

Load a sample and wait for analysis. Check SAMPLE BPM and use BPM OPTIONS to accept or correct the tempo. Choose a method beside SLICES/BAR, open **CHOP SETUP** for timing and spacing, then press **AUTO CHOP**. The result replaces the marker arrangement without rewriting audio or notes. Press UNDO to recover the previous arrangement.

## Choose a method

| Method | Placement |
| --- | --- |
| Transient | Select attacks from the cached spectral and amplitude changes. Increase sensitivity to include softer hits. |
| Beat | Start at quarter-note beats and follow the nearest attack within 20% of the interval, capped at 80 ms. Keep the grid position if no attack is close. |
| Bar | Use the working tempo and the 3/4 or 4/4 meter in Settings. |
| Grid | Use the selected number of slices per bar across the file. |
| Equal | Divide the whole file into BARS × SLICES/BAR equal sections, regardless of tempo. |
| BPM | Use the working sample tempo and the selected note division without Beat's attack adjustment. |
| Custom | Choose **Custom chop** in CHOP SETUP. Enter a section count in SLICES or a duration in SLICE MS. A partial last slice is possible. |
| Smart | Favor attacks near the pulse or after silence. Also include phrase starts after quiet passages and sustained energy increases. These are signal cues, not instrument identifications. |

At 120 BPM in 4/4, a bar lasts two seconds. Grid with eight slices per bar gives 250 ms intervals. BPM with 1/8 gives the same spacing. TRIPLET reduces either interval to about 167 ms. If the tempo is unknown, Equal and Custom work without it.

## Timing and spacing

* **Division** selects 1/2, 1/4, 1/8, 1/16 or 1/32. TRIPLET shortens Beat, Grid and BPM intervals to two thirds. The same division and triplet state guide manual grid snap and automatic quantization. The waveform ruler marks quarter notes.
* **BPM OPTIONS → First beat = selected start** aligns the musical grid. Beat, Bar, Grid and BPM begin there. Any lead-in remains part of the file.
* **Quantization** moves automatic candidates 25%, 50%, 75% or 100% toward the nearest division. Preserve original timing disables grid correction. For example, 50% moves a hit 20 ms late to 10 ms late. These choices change marker positions, leaving the samples untouched.
* **Snap** selects free placement, full division snap or the nearest transient for automatic and manual edits. Selecting a snap target clears partial quantization. Choosing a quantization amount returns manual snap to Free. The optional zero crossing pass searches the analysis channel within 5 ms, up to 512 frames. Turn this off for exact timing.
* **Minimum length** skips automatic markers that would make adjacent slices too short. **Maximum length** splits longer gaps into balanced sections. These constraints take priority over the requested count and may introduce boundaries between grid points. Manual edits can override spacing. At most 8,192 slices are supported. If the arrangement cannot fit, the previous markers remain.
* For short clicks at boundaries, adjust **Fade** in OUTPUT. The parameter is in seconds, so 0.003 is 3 ms.

## Edit and play

Click a slice to select and preview it. The wheel zooms at the cursor. Shift-wheel scrolls. In EDIT, Shift-click to insert, drag a marker to move it, or right-click it to remove it. Endpoints are fixed. A drag cannot pass an adjacent marker. Each completed move creates one undo entry. Reset chops returns to one slice. The editor keeps up to 64 edits for the current source. Final markers are saved with the project. The undo stack is local to the open editor.

The first white key is MIDI 60 (FL Studio C5). BANK + and BANK - move through groups of 21 white keys. Clicking a waveform slice follows its bank automatically. Undo and redo restore bank and selection with the markers. FULL switches to chromatic playback. Turn it off for slice mapping and black-key effects.
