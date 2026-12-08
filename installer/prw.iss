; PRW Inno Setup script.
; Build the portable staging folder first:
;   powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Version 0.3.1
; Then compile with Inno Setup 6 (build-installer.ps1 passes AppVersion/StagedDir defines).

#define AppName "PRW"
#ifndef AppVersion
  #define AppVersion "0.5.1"
#endif
#define AppPublisher "PRW"
#ifndef StagedDir
  #define StagedDir "..\dist\PRW-0.5.1-win64"
#endif

[Setup]
AppId={{6E6A2E5B-6D1B-4B5E-9D8D-9E2B0F0C8F31}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\PRW
DefaultGroupName=PRW
OutputDir=..\dist
OutputBaseFilename=PRW-{#AppVersion}-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayIcon={app}\PRW.exe
LicenseFile=..\LICENSE

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"
Name: "installvst3"; Description: "Install bundled VST3 plugins into the system VST3 folder"; GroupDescription: "VST3:"
Name: "configvst3"; Description: "Configure PRW VST3 search folders"; GroupDescription: "VST3:"

[Files]
Source: "{#StagedDir}\*"; DestDir: "{app}"; Excludes: "vst3\*"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StagedDir}\vst3\*"; DestDir: "{commoncf}\VST3"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist; Tasks: installvst3
Source: "redist\vc_redist.x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall skipifsourcedoesntexist

[Icons]
Name: "{group}\PRW"; Filename: "{app}\PRW.exe"
Name: "{group}\Uninstall PRW"; Filename: "{uninstallexe}"
Name: "{autodesktop}\PRW"; Filename: "{app}\PRW.exe"; Tasks: desktopicon

[Run]
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing Microsoft Visual C++ runtime..."; Flags: waituntilterminated skipifsilent; Check: ShouldInstallVCRedist
Filename: "{app}\PRW.exe"; Description: "Launch PRW"; Flags: nowait postinstall skipifsilent

[Code]
function JsonEscape(const Value: string): string;
var
  S: string;
begin
  S := Value;
  StringChangeEx(S, '\', '\\', True);
  Result := S;
end;

function VCRedistInstalled(): Boolean;
var
  Installed: Cardinal;
begin
  Result := RegQueryDWordValue(HKLM64, 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64', 'Installed', Installed)
            and (Installed = 1);
end;

function ShouldInstallVCRedist(): Boolean;
begin
  Result := (not VCRedistInstalled()) and FileExists(ExpandConstant('{tmp}\vc_redist.x64.exe'));
end;

procedure WriteVst3Config();
var
  Directory, Json, SharedPath, LocalPath, RoamingPath, PortablePath: string;
begin
  Directory := ExpandConstant('{commonappdata}\PRW');
  ForceDirectories(Directory);

  SharedPath := JsonEscape(ExpandConstant('{commonpf}\Common Files\VST3'));
  LocalPath := JsonEscape(ExpandConstant('{localappdata}\Programs\Common\VST3'));
  RoamingPath := JsonEscape(ExpandConstant('{userappdata}\Programs\Common\VST3'));
  PortablePath := JsonEscape(ExpandConstant('{app}\vst3'));

  Json := '{"autoScanOnStartup":true,"directories":["'
          + SharedPath + '","' + LocalPath + '","' + RoamingPath + '","'
          + PortablePath + '"]}';

  SaveStringToFile(Directory + '\vst3.json', Json, False);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    if WizardIsTaskSelected('configvst3') then
      WriteVst3Config();

    if (not VCRedistInstalled())
       and (not FileExists(ExpandConstant('{tmp}\vc_redist.x64.exe'))) then
      MsgBox('PRW may need the Microsoft Visual C++ 2015-2022 x64 Redistributable.'
             + #13#10 + 'Install it from https://aka.ms/vs/17/release/vc_redist.x64.exe',
             mbInformation, MB_OK);
  end;
end;
