; Lumo's Windows installer (Inno Setup 6). For one user, without administrator
; rights. Build it from a folder made by `cmake --install`:
;   iscc /DVersion=0.2.0 /DSource=C:\path\to\Lumo packaging\windows\lumo.iss
#ifndef Version
  #define Version "0.0.0"
#endif
#ifndef Source
  #define Source "..\..\Lumo"
#endif

[Setup]
AppId={{6B0E0B0B-7F0C-4B4E-9D53-5D1C0B0E7A21}
AppName=Lumo
AppVersion={#Version}
AppPublisher=Mohammed BENLAMINE
AppPublisherURL=https://github.com/MoBENLAMINE/Lumo
DefaultDirName={localappdata}\Programs\Lumo
DisableProgramGroupPage=yes
DisableDirPage=auto
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
OutputDir=.
OutputBaseFilename=Lumo-{#Version}-setup
SetupIconFile=..\lumo.ico
UninstallDisplayIcon={app}\bin\lumo.exe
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
Name: "{autoprograms}\Lumo"; Filename: "{app}\bin\lumo.exe"
Name: "{autodesktop}\Lumo"; Filename: "{app}\bin\lumo.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\bin\lumo.exe"; Description: "{cm:LaunchProgram,Lumo}"; Flags: nowait postinstall

[Code]
const
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';

// Lumo has no window to close: ask Windows to end it, and wait until its files are free.
procedure StopLumo();
var
  Code: Integer;
begin
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/IM lumo.exe /F', '', SW_HIDE, ewWaitUntilTerminated, Code);
  Sleep(700);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  StopLumo();
  Result := '';
end;

procedure CurUninstallStepChanged(Step: TUninstallStep);
var
  Command: String;
begin
  if Step <> usUninstall then Exit;
  StopLumo();
  // Launch at login goes too, when it starts this copy.
  if RegQueryStringValue(HKCU, RunKey, 'Lumo', Command) and (Pos(Lowercase(ExpandConstant('{app}')), Lowercase(Command)) > 0) then
    RegDeleteValue(HKCU, RunKey, 'Lumo');
end;
