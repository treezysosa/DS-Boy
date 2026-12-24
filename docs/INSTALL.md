# Windows setup and troubleshooting

Use Intel or AMD x64 Windows 10 or 11. Close all plugin hosts, extract the entire ZIP and review the package source before running the unsigned DS-Boy-Setup.exe. Installation needs elevation. Play and save projects under your normal user account.

Select Complete studio or Custom. The VST3 bundle goes into `C:\Program Files\Common Files\VST3\DS BOY.vst3`. The standalone program and optional manual default to `C:\Program Files\DS BOY`. The manual starts at README.md and opens in any text editor or Markdown reader. Factory presets are built into both formats. The standalone component offers Start Menu and desktop shortcuts.

## FL Studio first session

1. Open Options → Manage plugins → Find installed plugins. Enable verification and rescan previously failed plugins if needed. Check that DS BOY appears as a VST3 instrument.
2. Add one instance to the Channel Rack. Lower monitoring volume, load a short WAV and use Preview. Choose Auto Chop, turn FULL off and send note 60. Hold 61 during playback for reverse. Release it and check the effect resets.
3. Enable SYNC with a confirmed sample BPM and change the project tempo. Test Note Lab floating and docked. Export a WAV and a MIDI file and drag the saved files into the Playlist and Piano roll respectively.
4. Add a second instance with another sample. Save, close and reopen the project. Check both samples, slices, automation and Note Lab edits before using the build in a session.

## Standalone

Open the JUCE standalone Options → Audio/MIDI Settings. Select a Windows audio output, enable your MIDI input and start with 48 kHz and 512 frames where offered. Use Settings → Set fallback BPM for manual tempo. The DAW controls devices when running the VST3.

* For silence, check the active output pair, MIDI routing, slice bank, sample path and master level. If the driver is busy, close exclusive audio clients.
* For clicks, increase the device buffer, reduce voice count and retest one instance with CLEAN off.
* If upgrading from 0.1.0, close FL Studio, run the new installer and rescan plugins with errors. For scan failures, check that the complete VST3 bundle is present and remove stale manual copies after backing them up.
* For lost samples, restore the original file or use the relink workflow in PROJECTS.md. Keep a separate backup of Documents\DS BOY.

## Removal

Close the DAW and app. Choose DS BOY under Windows Settings → Apps → Installed apps and uninstall. The installer leaves Documents\DS BOY and user preferences in place. For a change of components, uninstall first. Manual copies need separate removal.

## Optional developer ASIO build

The default standalone build uses Windows audio without a bundled ASIO SDK. With a licensed compatible Steinberg SDK and vendor driver, configure from a VS 2022 developer shell using the directory containing iasiodrv.h.

```powershell
cmake --preset windows-x64 -DDS_ASIO_COMMON="C:/SDKs/ASIOSDK/common"
cmake --build --preset release
ctest --preset release --verbose
```

Clear the option with `cmake --preset windows-x64 -DDS_ASIO_COMMON=""` before rebuilding the default configuration. This optional path requires separate device and licensing checks.
