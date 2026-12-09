#define AppName "MaXXXPlayer"
#define AppId "{{A4B8F3C1-76D2-4F83-AE4B-CC9E6C932A10}}"
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef SourceDir
  #define SourceDir "."
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif
#ifndef AppIcon
  #define AppIcon "..\resources\maxxxplayer.ico"
#endif

[Setup]
AppId={#AppId}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=MaXXXPlayer
DefaultDirName={localappdata}\Programs\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\MaXXXPlayer.exe
SetupIconFile={#AppIcon}
OutputDir={#OutputDir}
OutputBaseFilename=MaXXXPlayer-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
CloseApplicationsFilter=MaXXXPlayer.exe

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Registry]
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe"; ValueName: "FriendlyAppName"; ValueType: string; ValueData: "MaXXXPlayer"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\shell\open"; ValueName: "MultiSelectModel"; ValueType: string; ValueData: "Single"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\shell\open\command"; ValueType: string; ValueData: """{app}\MaXXXPlayer.exe"" ""%1"""; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\MaXXXPlayer.AudioFile"; ValueType: string; ValueData: "MaXXXPlayer Audio File"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\MaXXXPlayer.AudioFile\DefaultIcon"; ValueType: string; ValueData: """{app}\MaXXXPlayer.exe"",0"
Root: HKCU; Subkey: "Software\Classes\MaXXXPlayer.AudioFile\shell\open"; ValueName: "MultiSelectModel"; ValueType: string; ValueData: "Single"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\MaXXXPlayer.AudioFile\shell\open\command"; ValueType: string; ValueData: """{app}\MaXXXPlayer.exe"" ""%1"""
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities"; ValueName: "ApplicationName"; ValueType: string; ValueData: "MaXXXPlayer"; Flags: uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities"; ValueName: "ApplicationDescription"; ValueType: string; ValueData: "Music player for local audio files"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities"; ValueName: "ApplicationIcon"; ValueType: string; ValueData: """{app}\MaXXXPlayer.exe"",0"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueName: "MaXXXPlayer"; ValueType: string; ValueData: "Software\MaXXXPlayer\Capabilities"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".aac"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".aiff"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".flac"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".m4a"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".mp3"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".ogg"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".opus"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".wav"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\MaXXXPlayer\Capabilities\FileAssociations"; ValueName: ".wma"; ValueType: string; ValueData: "MaXXXPlayer.AudioFile"
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".aac"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".aiff"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".flac"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".m4a"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".mp3"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".ogg"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".opus"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".wav"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\Applications\MaXXXPlayer.exe\SupportedTypes"; ValueName: ".wma"; ValueType: string; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.aac\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.aiff\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.flac\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.m4a\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.mp3\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.ogg\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.opus\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.wav\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.wma\OpenWithProgids"; ValueName: "MaXXXPlayer.AudioFile"; ValueType: none; Flags: uninsdeletevalue uninsdeletekeyifempty

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\MaXXXPlayer.exe"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\MaXXXPlayer.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\MaXXXPlayer.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
