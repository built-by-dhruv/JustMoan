#ifndef AppVersion
  #error Supply /DAppVersion=MAJOR.MINOR.PATCH
#endif
[Setup]
AppId=JustMoan.Desktop
AppName=JustMoan
AppVersion={#AppVersion}
AppPublisher=built-by-dhruv
AppPublisherURL=https://built-by-dhruv.github.io/JustMoan/
AppSupportURL=https://github.com/built-by-dhruv/JustMoan/issues
VersionInfoVersion={#AppVersion}.0
DefaultDirName={localappdata}\Programs\JustMoan
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=yes
DisableFinishedPage=yes
DisableReadyPage=no
WizardStyle=modern
OutputDir=..\dist
OutputBaseFilename=JustMoan-Setup
SetupIconFile=..\assets\JustMoan.ico
UninstallDisplayIcon={app}\JustMoan.exe
Compression=zip/1
SolidCompression=no
CloseApplications=yes
RestartApplications=no
AppMutex=Local\JustMoanDesktop

[Files]
Source: "..\bin\JustMoan.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\bin\model.bin"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\bin\hindi.bin"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\bin\vad.bin"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\bin\languages\*.bin"; DestDir: "{app}\languages"; Flags: ignoreversion
Source: "..\bin\*-LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userdesktop}\JustMoan"; Filename: "{app}\JustMoan.exe"; WorkingDir: "{app}"
Name: "{userprograms}\JustMoan"; Filename: "{app}\JustMoan.exe"; WorkingDir: "{app}"

[Run]
Filename: "{app}\JustMoan.exe"; WorkingDir: "{app}"; Flags: nowait skipifsilent

[UninstallDelete]
Type: files; Name: "{app}\JustMoan.exe.previous"
Type: files; Name: "{app}\JustMoan.exe.new"

[Code]
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Command: String;
  RunKey: String;
begin
  if CurUninstallStep = usUninstall then begin
    RunKey := 'Software\Microsoft\Windows\CurrentVersion\Run';
    if RegQueryStringValue(HKCU, RunKey, 'JustMoan', Command) and
       (CompareText(Command, ExpandConstant('"{app}\JustMoan.exe" --startup')) = 0) then
      RegDeleteValue(HKCU, RunKey, 'JustMoan');
  end;
end;

