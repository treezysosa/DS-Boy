[Setup]
AppName=DS BOY
AppVersion=0.2.1
AppPublisher=Treezy
DefaultDirName={autopf}\DS BOY
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
WizardStyle=modern
OutputBaseFilename=DS-Boy-Setup
Compression=lzma2
SolidCompression=yes
PrivilegesRequired=admin
[Types]
Name: "full"; Description: "Complete studio"
Name: "custom"; Description: "Custom"; Flags: iscustom
[Components]
Name: "vst3"; Description: "VST3 instrument"; Types: full
Name: "standalone"; Description: "Standalone application"; Types: full
Name: "manual"; Description: "Offline manual and screenshots"; Types: full
[Tasks]
Name: "startmenu"; Description: "Create a Start Menu shortcut"; Components: standalone
Name: "desktopicon"; Description: "Create a desktop shortcut"; Components: standalone; Flags: unchecked
[Files]
Source: "build\DSBoy_artefacts\Release\Standalone\DS BOY.exe"; DestDir: "{app}"; Components: standalone
Source: "build\DSBoy_artefacts\Release\VST3\DS BOY.vst3\*"; DestDir: "{commoncf}\VST3\DS BOY.vst3"; Flags: recursesubdirs; Components: vst3
Source: "README.md"; DestDir: "{app}"; Components: manual
Source: "docs\*"; DestDir: "{app}\docs"; Flags: recursesubdirs; Components: manual
Source: "build\_deps\juce-src\LICENSE.md"; DestDir: "{app}\Notices"; DestName: "JUCE.md"
Source: "build\_deps\juce-src\modules\juce_audio_processors\format_types\VST3_SDK\LICENSE.txt"; DestDir: "{app}\Notices"; DestName: "VST3.txt"
[Icons]
Name: "{autoprograms}\DS BOY"; Filename: "{app}\DS BOY.exe"; Tasks: startmenu; Components: standalone
Name: "{autodesktop}\DS BOY"; Filename: "{app}\DS BOY.exe"; Tasks: desktopicon; Components: standalone
[InstallDelete]
Type: files; Name: "{commoncf}\VST3\DS BOY FX.vst3\Contents\x86_64-win\DS BOY FX.vst3"
Type: files; Name: "{commoncf}\VST3\DS BOY FX.vst3\Contents\Resources\moduleinfo.json"
Type: dirifempty; Name: "{commoncf}\VST3\DS BOY FX.vst3\Contents\x86_64-win"
Type: dirifempty; Name: "{commoncf}\VST3\DS BOY FX.vst3\Contents\Resources"
Type: dirifempty; Name: "{commoncf}\VST3\DS BOY FX.vst3\Contents"
Type: dirifempty; Name: "{commoncf}\VST3\DS BOY FX.vst3"
Type: files; Name: "{app}\docs\NOTE_LAB.md"
Type: files; Name: "{app}\docs\WINDOWS.md"
Type: files; Name: "{app}\docs\NoteLab.png"
Type: files; Name: "{app}\docs\Docked.png"
Type: files; Name: "{app}\docs\Recorder.png"
