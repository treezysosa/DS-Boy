# DS BOY sampler controls

## Load and inspect

Press LOAD or drag a supported file onto the sampler. The header shows analysis progress, then the estimate or a confidence warning. The sample information strip shows the filename, length, rate, channels, slice count and estimated bars. DAW BPM reports host tempo. FALLBACK indicates the manual value when the host does not supply a valid tempo. See [tempo and beat alignment](TEMPO.md).

Use PREVIEW to audition the complete source. See the [sample guide](SAMPLES.md) for cancellation and recovery.

The waveform has a seconds ruler on the beat grid. Numbered markers divide slices. Orange ticks indicate detected attacks. The tinted area shows the selection and the bright moving line follows playback. At close zoom the display reads the minimum and maximum of the underlying audio in each pixel. At wider views it uses the analyzed peak overview.

| Gesture | Result |
| --- | --- |
| Alt-drag | Mark an analysis range for FIND BPM |
| Click the waveform | Select and audition a slice |
| Mouse wheel | Zoom at the pointer |
| Shift and wheel | Pan through the sample |
| EDIT then Shift-click | Insert a marker |
| EDIT then drag a marker | Move a boundary |
| EDIT then right-click a marker | Remove a boundary |
| UNDO or REDO | Step through slice edits |

Use Settings to change snapping. To return to the full view, scroll down until the zoom indicator reads 1.0x.

## Shape the sound

See the [sound design guide](SOUND_DESIGN.md) for all seven panels and a dotted echo example.

Drag a knob, adjust an output fader vertically, or edit the number below a control. Double-click resets a control. The four output faders are Volume, Gain, Pan and Master. Fade retains a rotary control. The two segmented meters show left and right levels in 2 dB steps, from -46 dB to full scale. Red indicates a peak at or above full scale. Reduce gain if red appears. The meters do not limit the audio.

## Play slices and notes

White keys show slice number and MIDI number. A muted key with a dash has no assigned slice in the current bank. BANK - and BANK + navigate sets of 21. Black keys show abbreviated effects. The status strip reports the active effects, including latched ones.

FULL changes to chromatic playback. Both white and black keys display pitches, and MIDI 60 appears as C5. Turn FULL off to restore slices and effects. STOP releases voices and clears active effects.

The sampler window resizes from 756 × 510 to 2120 × 1400 logical units. Note Lab has separate resize handles. If Windows scaling leaves too little space, use a larger display area or the host's supported editor scaling options. The automated screenshot checks do not reproduce a physical monitor change or a DAW's window management.

See the [window guide](WINDOWS.md) for floating, docking, separate monitors and host restrictions.

In 0.1.2 the sampler opens at 945 × 638. Drag its lower-right corner to resize. The controls, performance keyboard and docked Note Lab scale together. The floating window keeps its own dimensions. Older projects open at the compact default until you save a new window size.
