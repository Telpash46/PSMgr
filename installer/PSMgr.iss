; Inno Setup script for PSMgr.
; Build from the repository root with:
;   ISCC.exe installer\PSMgr.iss
; The installer is written to public\downloads\PSMgr-setup.exe by default.

#ifndef SiteDownloads
  #define SiteDownloads "D:\coding\pmgrs\public\downloads"
#endif

#define AppVersion "1.1.0"
#define AppVersionFull "1.1.0.0"

[Setup]
AppName=PSMgr
AppVersion={#AppVersion}
AppId={{A9C1F3B2-7D44-4E6A-9C21-0B5F8E7D1A34}
AppPublisher=PSMgr
AppPublisherURL=https://get.psmgr.pp.ua
AppSupportURL=https://get.psmgr.pp.ua
AppUpdatesURL=https://get.psmgr.pp.ua

; Per-user install keeps auto-update working without elevation and never
; touches the vault in %APPDATA%\PassVault.
DefaultDirName={localappdata}\Programs\PSMgr
DefaultGroupName=PSMgr
DisableProgramGroupPage=yes
AllowNoIcons=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=yes
RestartApplications=no

OutputDir={#SiteDownloads}
OutputBaseFilename=PSMgr-setup
SetupIconFile=psmgr.ico
UninstallDisplayIcon={app}\psmgr.ico
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

VersionInfoCompany=PSMgr
VersionInfoDescription=PSMgr password manager
VersionInfoProductName=PSMgr
VersionInfoProductVersion={#AppVersion}
VersionInfoVersion={#AppVersionFull}

[Languages]
Name: english; MessagesFile: compiler:Default.isl

[Tasks]
Name: desktopicon; Description: Create a desktop icon; GroupDescription: Additional icons:

[Files]
Source: psmgr.ico; DestDir: {app}; Flags: ignoreversion
Source: ..\build-mingw\*; DestDir: {app}; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: ".ninja_deps,.ninja_log,build.ninja,CMakeCache.txt,cmake_install.cmake,CMakeFiles\,CMakeFiles\**,PassVault_autogen\,PassVault_autogen\**,.qt\,.qt\**,*.obj,*.a,*.dll.a,libPassVault.dll.a"

[Icons]
Name: {autoprograms}\PSMgr; Filename: {app}\PassVault.exe; IconFilename: {app}\psmgr.ico
Name: {autodesktop}\PSMgr; Filename: {app}\PassVault.exe; IconFilename: {app}\psmgr.ico; Tasks: desktopicon

[Run]
Filename: {app}\PassVault.exe; Description: Launch PSMgr; Flags: nowait postinstall skipifsilent
