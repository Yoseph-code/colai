; Instalador do Colaí para Windows (Inno Setup).
; Instala em Program Files, cria atalhos e registra o desinstalador
; em Configurações > Aplicativos (excluir o app por lá).
#define MyAppName "Colaí"
#define MyAppExeName "colai-app.exe"
#ifndef MyAppVersion
  #define MyAppVersion "0.2.0"
#endif

[Setup]
AppId={{8F3A2C41-6B7D-4E1A-9C55-COLAI0000001}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=Yoseph Gustavo Leme de Almeida
DefaultDirName={autopf}\Colai
DefaultGroupName=Colaí
DisableProgramGroupPage=yes
OutputDir=..\dist-installer
OutputBaseFilename=colai-{#MyAppVersion}-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "desktopicon"; Description: "Criar atalho na área de trabalho"; GroupDescription: "Atalhos:"

[Files]
Source: "..\dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Colaí"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\Colaí"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Abrir o Colaí"; Flags: nowait postinstall skipifsilent
