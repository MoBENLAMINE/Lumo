; Nilo's Windows installer (Inno Setup 6). For one user, without administrator
; rights. Build it from a folder made by `cmake --install`:
;   iscc /DVersion=0.2.0 /DSource=C:\path\to\Nilo packaging\windows\nilo.iss
#ifndef Version
  #define Version "0.0.0"
#endif
#ifndef Source
  #define Source "..\..\Nilo"
#endif

[Setup]
AppId={{058D62E2-9DF2-472F-9911-0EED14404213}}
AppName=Nilo
AppVersion={#Version}
AppPublisher=Mohammed BENLAMINE
AppPublisherURL=https://github.com/MoBENLAMINE/Nilo
DefaultDirName={localappdata}\Programs\Nilo
DisableProgramGroupPage=yes
DisableDirPage=auto
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
OutputDir=.
OutputBaseFilename=Nilo-{#Version}-setup
SetupIconFile=..\nilo.ico
UninstallDisplayIcon={app}\bin\nilo.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=no

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
Name: "ar"; MessagesFile: "compiler:Languages\Arabic.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[InstallDelete]
; What an older version left there and this one no longer has.
Type: filesandordirs; Name: "{app}\bin"

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Nilo"; Filename: "{app}\bin\nilo.exe"
Name: "{autodesktop}\Nilo"; Filename: "{app}\bin\nilo.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\bin\nilo.exe"; Description: "{cm:LaunchProgram,Nilo}"; Flags: nowait postinstall

[Code]
const
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';

// Nilo has no window to close: ask Windows to end it, and wait until its files are free.
procedure StopNilo();
var
  Code: Integer;
begin
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/IM nilo.exe /F', '', SW_HIDE, ewWaitUntilTerminated, Code);
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/IM lumo.exe /F', '', SW_HIDE, ewWaitUntilTerminated, Code);
  Sleep(700);
end;

// The app was called Lumo before: its own uninstaller removes that copy (its files,
// shortcuts and launch-at-login entry) before this one is installed. Settings stay:
// the new app copies them from ~/.config/lumo on its first start.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Code: Integer;
  Old: String;
  Command: String;
begin
  StopNilo();
  Old := ExpandConstant('{localappdata}\Programs\Lumo\unins000.exe');
  if FileExists(Old) then
    Exec(Old, '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE, ewWaitUntilTerminated, Code);
  // Launch at login followed Lumo: the same entry moves to Nilo (the old uninstaller
  // would remove it first, so it is moved here, before that).
  if RegQueryStringValue(HKCU, RunKey, 'Lumo', Command) then
    RegWriteStringValue(HKCU, RunKey, 'Nilo', '"' + ExpandConstant('{localappdata}\Programs\Nilo\bin\nilo.exe') + '"');
  RegDeleteValue(HKCU, RunKey, 'Lumo');
  Result := '';
end;

procedure CurUninstallStepChanged(Step: TUninstallStep);
var
  Command: String;
begin
  if Step <> usUninstall then Exit;
  StopNilo();
  // Launch at login goes too, when it starts this copy.
  if RegQueryStringValue(HKCU, RunKey, 'Nilo', Command) and (Pos(Lowercase(ExpandConstant('{app}')), Lowercase(Command)) > 0) then
    RegDeleteValue(HKCU, RunKey, 'Nilo');
end;
