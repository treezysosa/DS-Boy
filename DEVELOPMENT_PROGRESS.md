# DS BOY development progress

## Phase 1 / Windows x64 foundation

Baseline 13883d9 already contains a playable preview. Its last Windows package came from beb6d6b. Existing preview features remain available while each phase is reviewed against the finished specification.

### Plan

1. Require Visual Studio 2022 or newer, MSVC, a Windows 10 or newer SDK and x64. Pin the JUCE source revision and share a Release preset between CI and developers.
2. Separate background sample loading, tempo detection and secondary window ownership. Preserve parameter identifiers, project schema, MIDI mapping and plugin identity.
3. Register automated checks with CTest. Exercise multiple processors, block sizes, sample rates, invalid files and the actual VST3 factory in addition to the existing smoke suite.
4. Run Windows CI including installation, inspect the package, record the results and identify Phase 2 work.

### Status

Implementation in progress. Build and tests pending for this revision. No DAW verification yet.
