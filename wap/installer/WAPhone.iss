; Instalador do WAPhone (Inno Setup 6).
; Gerado por scripts\Build-Release.ps1, que informa a versao e as pastas:
;   ISCC /DAppVersion=1.0.0 /DSourceDir=...\Release /DOutputDir=...\dist WAPhone.iss
;
; - Instalacao por usuario (nao pede administrador), em %LOCALAPPDATA%\Programs\WAPhone
; - Nome do arquivo de saida FIXO (WAPhone-Setup.exe): o link
;   https://github.com/wasc1/WAPhone/releases/latest/download/WAPhone-Setup.exe
;   sempre aponta para a versao mais recente.
; - Configuracoes do usuario ficam em %APPDATA%\WAPhone e sao preservadas
;   em atualizacoes e desinstalacoes.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\Release"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

[Setup]
; AppId fixo: nunca altere, ou atualizacoes passam a ser tratadas como outro programa.
AppId={{A2C28EF4-2BC1-4625-9C2F-809041A4848D}
AppName=WAPhone
AppVersion={#AppVersion}
AppVerName=WAPhone {#AppVersion}
AppPublisher=WAP
AppPublisherURL=https://github.com/wasc1/WAPhone
AppSupportURL=https://github.com/wasc1/WAPhone/issues
AppUpdatesURL=https://github.com/wasc1/WAPhone/releases
VersionInfoVersion={#AppVersion}
DefaultDirName={localappdata}\Programs\WAPhone
DefaultGroupName=WAPhone
DisableProgramGroupPage=yes
DisableDirPage=auto
PrivilegesRequired=lowest
OutputDir={#OutputDir}
OutputBaseFilename=WAPhone-Setup
UninstallDisplayIcon={app}\WAPhone.exe
SetupIconFile=..\res\WAPhone.ico
UninstallDisplayName=WAPhone
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=force
RestartApplications=no
LicenseFile=..\..\LICENSE

[Languages]
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\WAPhone.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\langpack_pt-BR.txt"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
; O WAPhone identifica que foi instalado (e nao portatil) por esta chave:
; o valor padrao deve ser a pasta do executavel.
Root: HKCU; Subkey: "Software\WAPhone"; ValueType: string; ValueName: ""; ValueData: "{app}"; Flags: uninsdeletekeyifempty uninsdeletevalue

[Icons]
Name: "{group}\WAPhone"; Filename: "{app}\WAPhone.exe"
Name: "{group}\{cm:UninstallProgram,WAPhone}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\WAPhone"; Filename: "{app}\WAPhone.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\WAPhone.exe"; Description: "{cm:LaunchProgram,WAPhone}"; Flags: nowait postinstall skipifsilent
