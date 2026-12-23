# Dependencies and rights

This is the engineering inventory for the Windows preview. Resolve the licensing path and required notices before wider distribution. The repository owner has not specified a licence for the original DS BOY source or supplied evidence of commercial licences.

| Component | Use and review |
| --- | --- |
| JUCE 8.0.6 | C++ application, plug-in wrapper, UI, audio I/O, DSP and file formats. Review the [exact framework terms and dependency notices](https://github.com/juce-framework/JUCE/blob/51a8a6d7aeae7326956d747737ccf1575e61e209/LICENSE.md). JUCE offers AGPLv3 and commercial terms. |
| Steinberg VST3 SDK bundled with JUCE | The wrapper and Windows registration test use this revision. Review the [bundled SDK terms](https://github.com/juce-framework/JUCE/blob/51a8a6d7aeae7326956d747737ccf1575e61e209/modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt) and usage guidelines before distribution. |
| Audio and graphics dependencies | JUCE includes FLAC, Ogg Vorbis, image compression and font rendering code. Preserve applicable third-party notices from the pinned source. |
| Visual Studio, Windows SDK and MSVC runtime | Native x64 compilation and runtime dependencies. Use Microsoft's supported x64 Visual C++ Redistributable. No compiler or Windows SDK is included in the preview. |
| Git, CMake and Inno Setup 6 | Build tools. Review [Inno Setup terms](https://jrsoftware.org/files/is/license.txt) for the installer toolchain. |

The test fixtures are generated 440 Hz tones. Analysis tests synthesize repeated pulses in memory. The piano-like audition voice is synthesized. UI components are drawn with JUCE using system fonts. No commercial sample packs, console graphics, external audio services or model weights are required.

The installer includes the pinned JUCE and VST3 licence files under Notices. ASIO is disabled by default. The optional build consumes headers from a separately licensed local Steinberg SDK. The CI runner downloads Tracktion pluginval v1.0.4 for validation, verifies the Windows ZIP by SHA-256 and excludes the tool from the installer.
