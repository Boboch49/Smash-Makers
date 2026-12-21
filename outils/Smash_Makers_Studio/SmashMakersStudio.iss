; Smash Makers Studio - installateur multilingue (Inno Setup 6)
; Créateur : Cédric Boboch
; Compiler avec Inno Setup 6.x : ouvrir ce fichier puis Build > Compile.

#define AppName    "Smash Makers Studio"
#define AppVersion "2026.12.21"
#define AppPublisher "Cédric Boboch"

[Setup]
AppId={{7D3C1B52-5A8E-4C1F-9E61-5B2D8A41C0E7}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\Smash Makers Studio
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ShowLanguageDialog=yes
LanguageDetectionMethod=uilanguage
OutputDir=Sorties\Installateur
OutputBaseFilename=SmashMakersStudio_Setup_{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=logo_arcade_makers.ico
UninstallDisplayName={#AppName}

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "pt"; MessagesFile: "compiler:Languages\Portuguese.isl"
Name: "nl"; MessagesFile: "compiler:Languages\Dutch.isl"
Name: "pl"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "tr"; MessagesFile: "compiler:Languages\Turkish.isl"
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
fr.DesktopIcon=Créer une icône sur le Bureau
fr.LaunchStudio=Lancer Smash Makers Studio
fr.AddIcons=Icônes supplémentaires :
en.DesktopIcon=Create a desktop icon
en.LaunchStudio=Launch Smash Makers Studio
en.AddIcons=Additional icons:
es.DesktopIcon=Crear un icono en el escritorio
es.LaunchStudio=Iniciar Smash Makers Studio
es.AddIcons=Iconos adicionales:
de.DesktopIcon=Desktop-Symbol erstellen
de.LaunchStudio=Smash Makers Studio starten
de.AddIcons=Zusätzliche Symbole:
it.DesktopIcon=Crea un'icona sul desktop
it.LaunchStudio=Avvia Smash Makers Studio
it.AddIcons=Icone aggiuntive:
pt.DesktopIcon=Criar um ícone no ambiente de trabalho
pt.LaunchStudio=Iniciar o Smash Makers Studio
pt.AddIcons=Ícones adicionais:
nl.DesktopIcon=Een pictogram op het bureaublad maken
nl.LaunchStudio=Smash Makers Studio starten
nl.AddIcons=Extra pictogrammen:
pl.DesktopIcon=Utwórz ikonę na pulpicie
pl.LaunchStudio=Uruchom Smash Makers Studio
pl.AddIcons=Dodatkowe ikony:
tr.DesktopIcon=Masaüstü simgesi oluştur
tr.LaunchStudio=Smash Makers Studio'yu başlat
tr.AddIcons=Ek simgeler:
ru.DesktopIcon=Создать значок на рабочем столе
ru.LaunchStudio=Запустить Smash Makers Studio
ru.AddIcons=Дополнительные значки:

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopIcon}"; GroupDescription: "{cm:AddIcons}"

[Dirs]
; Droits de modification pour les utilisateurs : studio_reglages.json, Sorties\,
; outils\ (PlatformIO) et les dossiers de compilation .pio doivent rester inscriptibles.
Name: "{app}"; Permissions: users-modify
Name: "{app}\Sorties"; Permissions: users-modify
Name: "{app}\outils"; Permissions: users-modify
Name: "{app}\SKR"; Permissions: users-modify
Name: "{app}\ESP32"; Permissions: users-modify

[Files]
Source: "SmashMakersStudio.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "Lancer_SmashMakersStudio.vbs"; DestDir: "{app}"; Flags: ignoreversion
Source: "Lancer_Studio.bat"; DestDir: "{app}"; Flags: ignoreversion
Source: "logo_arcade_makers.png"; DestDir: "{app}"; Flags: ignoreversion
Source: "logo_arcade_makers.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "LISEZMOI.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "langues\*.json"; DestDir: "{app}\langues"; Flags: ignoreversion
; Sources des firmwares, sans dossiers de compilation ni sauvegardes
Source: "SKR\*"; DestDir: "{app}\SKR"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: ".pio\*,*sauvegarde*"
Source: "ESP32\*"; DestDir: "{app}\ESP32"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: ".pio\*,*sauvegarde*"
; Jamais inclus : studio_reglages.json (personnel), Sorties\, docs\, dossiers _sauvegarde*

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{sys}\wscript.exe"; Parameters: """{app}\Lancer_SmashMakersStudio.vbs"""; WorkingDir: "{app}"; IconFilename: "{app}\logo_arcade_makers.ico"
Name: "{autodesktop}\{#AppName}"; Filename: "{sys}\wscript.exe"; Parameters: """{app}\Lancer_SmashMakersStudio.vbs"""; WorkingDir: "{app}"; IconFilename: "{app}\logo_arcade_makers.ico"; Tasks: desktopicon

[Run]
; runasoriginaluser : le Studio démarre avec les droits normaux, pas en administrateur
Filename: "{sys}\wscript.exe"; Parameters: """{app}\Lancer_SmashMakersStudio.vbs"""; WorkingDir: "{app}"; Description: "{cm:LaunchStudio}"; Flags: postinstall nowait skipifsilent runasoriginaluser

[UninstallDelete]
; Fichiers générés (PlatformIO, compilations). studio_reglages.json et Sorties\ sont conservés.
Type: filesandordirs; Name: "{app}\outils"
Type: filesandordirs; Name: "{app}\SKR\.pio"
Type: filesandordirs; Name: "{app}\ESP32\.pio"

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
var
  CfgFile: String;
begin
  if CurStep = ssPostInstall then
  begin
    CfgFile := ExpandConstant('{app}\studio_reglages.json');
    { Ne jamais écraser les réglages existants }
    if not FileExists(CfgFile) then
      SaveStringToFile(CfgFile, '{' + #13#10 + '  "lang": "' + ActiveLanguage + '"' + #13#10 + '}' + #13#10, False);
  end;
end;
