[Setup]
AppId={{8A0283A6-2B87-421C-9F58-6D67E4D310A7}
AppName=TritLang Studio
AppVersion=0.2.0
AppPublisher=Long Ngo
AppPublisherURL=https://github.com/xulytiengviet/tritlang
DefaultDirName={localappdata}\Programs\TritLang Studio
DefaultGroupName=TritLang Studio
DisableProgramGroupPage=yes
DisableDirPage=yes
DisableWelcomePage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x86compatible or x64os or arm64
MinVersion=10.0.17763
OutputDir=..\dist
OutputBaseFilename=TritLang-Studio-Setup
SetupIconFile=trit.ico
UninstallDisplayIcon={app}\TritLang.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
[Files]
Source: "..\dist\win-x86\TritLang.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: UseX86
Source: "..\dist\win-x64\TritLang.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: UseX64
Source: "..\dist\win-arm64\TritLang.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: IsArm64
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "README.vi.md"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{autoprograms}\TritLang Studio"; Filename: "{app}\TritLang.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\TritLang Studio"; Filename: "{app}\TritLang.exe"; WorkingDir: "{app}"; Tasks: desktopicon
[Tasks]
Name: "desktopicon"; Description: "Create desktop shortcut"; Flags: unchecked
[Run]
Filename: "{app}\TritLang.exe"; Description: "Launch TritLang Studio"; Flags: nowait postinstall skipifsilent
[Code]
function UseX64: Boolean;
begin
  Result := IsWin64 and not IsArm64;
end;
function UseX86: Boolean;
begin
  Result := not IsWin64 and not IsArm64;
end;
