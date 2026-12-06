[Setup]
AppId=ASTRALIS.Launcher
AppName=ASTRALIS Launcher
AppVersion=0.2.1
DefaultDirName={localappdata}\Programs\ASTRALIS Launcher
DefaultGroupName=ASTRALIS
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=ASTRALIS_Launcher_Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\ASTRALIS_Launcher.exe
CloseApplications=yes
RestartApplications=no
[Files]
Source: "..\build\ASTRALIS_Launcher.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\landscape.png"; DestDir: "{app}"; Flags: ignoreversion
Source: "updater.ps1"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{group}\ASTRALIS Launcher"; Filename: "{app}\ASTRALIS_Launcher.exe"
Name: "{userdesktop}\ASTRALIS Launcher"; Filename: "{app}\ASTRALIS_Launcher.exe"; Tasks: desktopicon
[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: checkedonce
[Run]
Filename: "{app}\ASTRALIS_Launcher.exe"; Description: "Launch ASTRALIS"; Flags: nowait postinstall skipifsilent
