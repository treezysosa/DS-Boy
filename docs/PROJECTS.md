# MIDI, automation and projects

## Map a controller

1. Route MIDI to the instrument. Check that MIDI note 60 plays the first slice with FULL off.
2. Choose **Settings → MIDI Learn / mappings**. The menu shows the controller number next to each assigned control.
3. Select **Pan → Learn Pan** and move a hardware knob that sends CC74. Pan should follow the knob and the header should show CC74.
4. Repeat for a different knob and control. Use **Unassign** to remove one mapping, **Cancel learn** to stop waiting or **Reset mappings** to return to CC1 for Cutoff only.

All 34 dials and faders accept absolute 7-bit CC values. CC numbers 0–119 are shared across MIDI channels. Assigning an existing number moves it to the new target. CC120–127 are reserved for channel messages. Avoid relative encoder modes. Turn off automation recording when auditioning controller assignments if you do not want to record the movements.

The engine applies controller targets at their MIDI event positions. Host parameter targets arrive once per audio block. Most DSP changes are smoothed. Start and End apply on the next trigger. The interface and host receive the latest controller value on a timer, so a recorded automation lane may contain fewer points than the original MIDI stream. Avoid addressing the same control with host automation and CC simultaneously.

See the [performance guide](PERFORMANCE.md) for note numbers, one-shot, gate and loop behavior.

## Save and manage a sound

**PRESETS → Factory** offers Default, Dust and Wide Dub. Factory patches reset the audio parameters while retaining the loaded source, slices, notes and controller assignments.

**Save project preset** writes a .dsboy file. The suggested folder is Documents/DS BOY/Presets. Files there appear directly in PRESETS each time you open it. Select a user entry for Load, Rename or move, or Move to Recycle Bin. Renaming requires an unused destination. Recycling requires a second confirmation and leaves collected samples alone. Use **Browse or manage preset** for files in other folders.

A project preset contains sound and performance parameters, controller assignments, a sample path, slice markers and bank, detected and working tempo, first beat, chopping settings, edited notes, Note Lab settings and sampler size. The DAW project uses the same state format. The audition position, undo stacks, temporary variation alternatives and held keys are session-only. Floating Note Lab placement and docking mode are also stored. The host controls sampler placement. [Skin preferences](SKINS.md) are stored separately for the Windows user.

## Protect the audio

The preset references the source file. To keep a managed copy, use **Settings → Collect sample into Documents**, wait for confirmation, then save the preset and DAW project. Back up Documents/DS BOY/Samples alongside your projects.

New saves include a content tag based on decoded samples, sample rate, frame count and channel count. Moving or renaming the original file is fine. Re-encoding, editing or replacing it can change the tag. On a missing or mismatched file, click **LOCATE** and choose the original or its collected copy. Wait for decoding, check the cuts and save again. Use CLEAR before deliberately starting over with unrelated audio.

Earlier saves lack the tag. Verify their source manually before saving an upgraded copy. The content tag is an accidental substitution check. It does not recover lost audio.

## FL Studio verification checklist

1. Load a loop, move one slice boundary, set SAMPLE BPM manually and add a note in Note Lab.
2. Learn CC74 for Pan. Record notes, then create a host automation clip for a different parameter such as Cutoff.
3. Save a preset, collect the audio, and save again. Save the FL Studio project and close the host.
4. Reopen the project, wait for sample analysis and check the markers, note, pan mapping and automation playback. Check a second instance with a different CC mapping.
5. On a disposable copy, move the collected file and verify that LOCATE accepts the original copy. Confirm a different loop is rejected.

This checklist is for manual host validation. Automated tests exercise the processor directly.
