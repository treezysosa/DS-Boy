[Setup]
AppName=DS BOY
AppVersion=0.1.0
DefaultDirName={autopf}\DS BOY
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
MinVersion=10.0
OutputBaseFilename=DS-Boy-Setup
[Files]
Source: "build\DSBoy_artefacts\Release\Standalone\DS BOY.exe"; DestDir: "{app}"
Source: "build\DSBoy_artefacts\Release\VST3\DS BOY.vst3\*"; DestDir: "{commoncf}\VST3\DS BOY.vst3"; Flags: recursesubdirs
[Icons]
Name: "{autoprograms}\DS BOY"; Filename: "{app}\DS BOY.exe"
