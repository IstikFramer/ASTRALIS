[Setup]
AppId=ASTRALIS.Launcher
AppName=ASTRALIS Launcher
AppVersion=0.5.5
AppMutex=Local\ASTRALIS_Launcher_v1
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
[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
[InstallDelete]
Type: files; Name: "{app}\ui\scene0.jpg"
Type: files; Name: "{app}\ui\scene1.jpg"
Type: files; Name: "{app}\ui\scene0.mp4"
Type: files; Name: "{app}\ui\scene1.mp4"
[Files]
Source: "..\build\ASTRALIS_Launcher.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\WebView2Loader.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\launcher-version.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\ui\*"; DestDir: "{app}\ui"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "updater.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "apply-update.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\MicrosoftEdgeWebview2Setup.exe"; Flags: dontcopy
[Icons]
Name: "{group}\ASTRALIS Launcher"; Filename: "{app}\ASTRALIS_Launcher.exe"
Name: "{userdesktop}\ASTRALIS Launcher"; Filename: "{app}\ASTRALIS_Launcher.exe"; Tasks: desktopicon
[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: checkedonce
[Run]
Filename: "{app}\ASTRALIS_Launcher.exe"; Description: "Launch ASTRALIS"; Flags: nowait postinstall skipifsilent
[Code]
const
  RuntimeKey = 'SOFTWARE\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';
function RuntimeInstalled: Boolean;
var V: String;
begin
  Result := (RegQueryStringValue(HKLM32, RuntimeKey, 'pv', V) and (V <> '') and (V <> '0.0.0.0')) or
            (RegQueryStringValue(HKLM64, RuntimeKey, 'pv', V) and (V <> '') and (V <> '0.0.0.0')) or
            (RegQueryStringValue(HKCU, RuntimeKey, 'pv', V) and (V <> '') and (V <> '0.0.0.0'));
end;
function PrepareToInstall(var NeedsRestart: Boolean): String;
var Code: Integer;
begin
  Result := '';
  if not RuntimeInstalled then begin
    ExtractTemporaryFile('MicrosoftEdgeWebview2Setup.exe');
    if not Exec(ExpandConstant('{tmp}\MicrosoftEdgeWebview2Setup.exe'), '/silent /install', '', SW_HIDE, ewWaitUntilTerminated, Code) then
      Result := 'Cannot start Microsoft WebView2 Runtime installer.'
    else if (Code <> 0) and not RuntimeInstalled then
      Result := 'Microsoft WebView2 Runtime installation failed. Install the Evergreen Runtime from Microsoft and retry.';
  end;
end;
