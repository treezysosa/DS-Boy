# Main Sampler and Note Lab

![Docked Note Lab](Docked.png)

## Use two monitors

1. Open DS BOY in your host or launch the standalone app. Load a sample and click **NOTE LAB**. The first opening uses a floating Windows window.
2. Drag the Note Lab title bar to another screen. Resize it from the window border. Resize the sampler separately in the host. The sampler's own screen position belongs to the host or standalone wrapper.
3. In Note Lab, use the header to check the sample name, waveform, working BPM and host BPM. ALT indicates the manual fallback when host tempo is unavailable. Play a selection and watch its position in the sampler waveform.
4. Close the floating window with **X** and press **NOTE LAB** again. The same roll, selection, zoom and undo history remain available within the running instance. Close hides the panel. Use STOP to stop audition playback.
5. Save your project to keep the sampler size, floating Note Lab bounds and preferred docked or floating mode. Press NOTE LAB to open it after reloading the project. The window does not pop up automatically when a DAW restores a session.

## Switch layouts

| Control | Result |
| --- | --- |
| DOCK | Move Note Lab into the sampler editor |
| SAMPLER | Return to the sampler while keeping docked mode for the next opening |
| FLOAT | Move the current panel back to a separate Windows window |
| Settings → Note Lab / dock inside sampler | Use the embedded view even if the host hides the floating window |
| Settings → Note Lab / centre floating window | Bring the floating window onto the display containing the sampler |

There is one Note Lab for each instrument instance. Switching views uses the same panel. If the host removes the sampler editor while the instrument stays loaded, floating Note Lab can stay open. DOCK is unavailable until the host recreates the sampler editor. Reopen the instrument interface from your DAW to restore it. Closing the standalone application, removing a plugin instance or closing a project can unload the processor and both windows. Save the project first.

Replacing a sample updates both views and clears the previous source's note selection and undo stack. To keep that work, save a project preset before loading another file.

## Scaling and recovery

The sampler supports 1080 × 720 through 2120 × 1400 logical units. Floating Note Lab supports 850 × 500 through 2200 × 1500. JUCE uses logical coordinates for each display's work area. The plugin tries to keep the native title bar accessible and brings back a window whose saved display is gone. Use the centre command if a desktop change leaves a window difficult to reach. If floating windows are restricted, use the dock command.

## Manual Windows and FL Studio checks

* Test two monitors at different scaling settings such as 100% and 150%. Move both windows between them and check text, pointer alignment and resize handles.
* While playing notes in FL Studio, close and reopen each editor. Check host focus, keyboard routing, audio continuity and any wrapper restrictions on detached windows.
* Save with Note Lab on the second screen, disconnect that screen and reopen the project. Check recovery and the docked fallback.
* Load two instances with different samples. Verify their note edits stay separate, then remove one instance while its floating window is open.

These checks require real host and display testing. The automated suite covers component lifetimes, native windows, geometry calculations and scaled snapshots.
