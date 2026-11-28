
[Setup]
AppId={{A4B83E12-CE21-4E8C-AF19-10C8F92B1234}
AppName=DeadZone
AppVersion=1.0.0
AppVerName=DeadZone 1.0.0
AppPublisher=Sarowar

DefaultDirName={autopf}\DeadZone
DefaultGroupName=DeadZone

OutputDir=installer-output
OutputBaseFilename=DeadZone_Setup_1.0.0

Compression=lzma2/ultra
SolidCompression=yes

WizardImageFile=logo1.bmp
SetupIconFile=logo1.ico
LicenseFile=../../LICENSE/LICENSE.txt

ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin

UninstallDisplayIcon={app}\DeadZone.exe

; Installer version information
VersionInfoVersion=1.0.0.0
VersionInfoCompany=Sarowar
VersionInfoDescription=DeadZone Game Installer
VersionInfoProductName=DeadZone
VersionInfoProductVersion=1.0.0
VersionInfoCopyright=Copyright (C) 2026 Sarowar

[Files]
; Main game
Source: "build-app\DeadZone.exe"; DestDir: "{app}"; Flags: ignoreversion

; Runtime DLLs
Source: "build-app\SDL3.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build-app\SDL3_image.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build-app\SDL3_ttf.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build-app\libXenUI.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build-app\libgcc_s_seh-1.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build-app\libstdc++-6.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build-app\libwinpthread-1.dll"; DestDir: "{app}"; Flags: ignoreversion

; Game assets
Source: "build-app\assets\*"; DestDir: "{app}\assets"; \
    Flags: ignoreversion recursesubdirs createallsubdirs

; DejaVu fonts
Source: "..\..\third_party\dejavu-fonts-ttf-2.37\ttf\*.ttf"; \
    DestDir: "{app}\fonts"; Flags: ignoreversion

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; \
    GroupDescription: "{cm:AdditionalIcons}"

[Icons]
Name: "{group}\DeadZone"; Filename: "{app}\DeadZone.exe"
Name: "{group}\Uninstall DeadZone"; Filename: "{uninstallexe}"
Name: "{autodesktop}\DeadZone"; \
    Filename: "{app}\DeadZone.exe"; Tasks: desktopicon
