#ifndef Payload
  #error Use build-setup.ps1 to verify and stage the publisher files.
#endif
#define Product "Riffmaster Bridge"
#define SemVer "0.1.0"
#define Stem "RiffmasterBridge-" + SemVer + "-win-x64"
#define DesktopExe Stem + ".exe"
#define RuntimeFile "GameInputRedist.msi"
#define BusFile "ViGEmBus_1.22.0_x64_x86_arm64.exe"

[Setup]
AppId={{69748C1D-DD2A-4E1A-8B21-F5D8013BC0A2}
AppName={#Product}
AppVersion={#SemVer}
AppVerName={#Product} {#SemVer}
AppPublisher=jonw_CH
VersionInfoCompany=jonw_CH
VersionInfoDescription=Riffmaster Bridge offline setup
VersionInfoVersion=0.1.0.0
VersionInfoTextVersion={#SemVer}
VersionInfoProductTextVersion={#SemVer}
VersionInfoProductName={#Product}
VersionInfoCopyright=Copyright (c) 2026 jonw_CH
DefaultDirName={localappdata}\Programs\Riffmaster Bridge
DefaultGroupName={#Product}
DisableProgramGroupPage=yes
DisableWelcomePage=no
DisableDirPage=no
DisableReadyPage=no
UsePreviousTasks=no
PrivilegesRequired=lowest
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0.19041
LicenseFile={#Payload}\Component-Terms.txt
WizardStyle=modern dark
WizardSizePercent=120,115
SetupIconFile={#Payload}\bridge.ico
WizardImageFile={#Payload}\panel.png
WizardSmallImageFile={#Payload}\pick.png
WizardImageBackColor=$1B120D
Compression=lzma2/fast
SolidCompression=no
CloseApplications=no
RestartApplications=no
RestartIfNeededByRun=no
AlwaysRestart=no
AllowCancelDuringInstall=no
UninstallDisplayIcon={app}\{#DesktopExe}
AppMutex=Local\RiffmasterBridge.SingleVirtualController
#ifdef SetupTest
OutputBaseFilename=BridgeSetupTest
Uninstallable=no
CreateUninstallRegKey=no
UsePreviousAppDir=no
#else
OutputBaseFilename={#Stem}-Setup
#endif

[Messages]
WelcomeLabel1=Riffmaster Bridge {#SemVer}
WelcomeLabel2=Play Clone Hero 1.0 with one Xbox PDP Riffmaster. If you use Clone Hero 1.1, you can connect the receiver and press Menu directly.%n%nThis offline package includes Microsoft GameInput and the retired ViGEmBus driver. You choose which missing components to install. Close any open games and controller mappers first.
FinishedHeadingLabel=Riffmaster Bridge is installed
FinishedLabel=The app is installed for your account.

[Files]
Source: "{#Payload}\{#RuntimeFile}"; Flags: dontcopy noencryption
Source: "{#Payload}\{#BusFile}"; Flags: dontcopy noencryption
Source: "{#Payload}\{#DesktopExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Payload}\START HERE.html"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Payload}\bridge.png"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#Payload}\BUILDING.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#Payload}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Payload}\CHANGELOG.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Payload}\THIRD-PARTY-NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Payload}\GameInput-License.txt"; DestDir: "{app}\Licenses"; Flags: ignoreversion
Source: "{#Payload}\GameInput-Notice.txt"; DestDir: "{app}\Licenses"; Flags: ignoreversion
Source: "{#Payload}\ViGEmBus-License.txt"; DestDir: "{app}\Licenses"; Flags: ignoreversion

#ifndef SetupTest
[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Icons]
Name: "{group}\{#Product}"; Filename: "{app}\{#DesktopExe}"
Name: "{group}\Setup guide"; Filename: "{app}\START HERE.html"
Name: "{userdesktop}\{#Product}"; Filename: "{app}\{#DesktopExe}"; Tasks: desktopicon

[Run]
Filename: "ms-settings:developers"; Description: "Open Windows Settings to review Developer Mode"; Flags: shellexec postinstall skipifsilent unchecked nowait; Check: OfferSettings
Filename: "{app}\START HERE.html"; Description: "Read the setup guide"; Flags: shellexec postinstall skipifsilent unchecked nowait
Filename: "{app}\{#DesktopExe}"; Description: "Open Riffmaster Bridge"; Flags: postinstall skipifsilent unchecked nowait; Check: CanOpenBridge
#endif

[Code]
#include "components.iss"
