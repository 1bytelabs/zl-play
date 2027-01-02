; ZL Play: copia do modelo Marca_ZL\Padrao_Instalador\modelo\instalador-zl.iss com os dados do programa.
#define Nome     "ZL Play"
#define Versao   "0.2.20"
#define Exe      "ZLPlay.exe"
#define Tamanho  "@TAMANHO@"
#define Ext      "zlplay"
#define ChaveAntiga "Software\Microsoft\Windows\CurrentVersion\Uninstall\ZLPlayNative"
[Setup]
AppName={#Nome}
AppVersion={#Versao}
; Programa que já foi distribuído: mantenha o AppId antigo, para atualizar por cima.
AppId=ZLPlayNative
AppPublisher=1Byte Labs
DefaultDirName={code:PastaPadrao}
DefaultGroupName={#Nome}
OutputDir={#Saida}
OutputBaseFilename={#StringChange(Nome, " ", "")}-Setup-{#Versao}
SetupIconFile={#Icone}
UninstallDisplayIcon={app}\ZLPlay-logo.ico
Compression=lzma2/max
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
WizardStyle=modern dark
DisableWelcomePage=yes
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
ShowLanguageDialog=yes
LanguageDetectionMethod=uilanguage
#ifdef Ext
ChangesAssociations=yes
#endif

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "pt"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[CustomMessages]
en.DesktopIcon=Create a desktop shortcut
pt.DesktopIcon=Criar atalho na Área de Trabalho
es.DesktopIcon=Crear un acceso directo en el escritorio
en.RunApp=Open {#Nome}
pt.RunApp=Abrir o {#Nome}
es.RunApp=Abrir {#Nome}

en.StartTitle=Let's install
pt.StartTitle=Vamos instalar
es.StartTitle=Vamos a instalar
en.StartSub=Takes less than a minute.
pt.StartSub=Leva menos de um minuto.
es.StartSub=Tarda menos de un minuto.
en.InstallIn=Install in
pt.InstallIn=Instalar em
es.InstallIn=Instalar en
#ifdef Ext
en.Assoc=Open ZL Play files with ZL Play
pt.Assoc=Abrir os arquivos do ZL Play com o ZL Play
es.Assoc=Abrir los archivos de ZL Play con ZL Play
#endif
en.Space=Takes about {#Tamanho}
pt.Space=Ocupa cerca de {#Tamanho}
es.Space=Ocupa unos {#Tamanho}
en.Installing=Installing…
pt.Installing=Instalando…
es.Installing=Instalando…
en.DoneTitle={#Nome} installed
pt.DoneTitle={#Nome} instalado
es.DoneTitle={#Nome} instalado
en.DoneBoth=It is in the Start Menu and on the Desktop.
pt.DoneBoth=Já está no Menu Iniciar e na Área de Trabalho.
es.DoneBoth=Ya está en el Menú Inicio y en el Escritorio.
en.DoneStart=It is in the Start Menu.
pt.DoneStart=Já está no Menu Iniciar.
es.DoneStart=Ya está en el Menú Inicio.
#ifdef Ext
en.ProjFile={#Nome} project
pt.ProjFile=Projeto do {#Nome}
es.ProjFile=Proyecto de {#Nome}
#endif

[Files]
Source: "{#Publish}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; BeforeInstall: MostraArquivo
Source: "side_pt.bmp"; Flags: dontcopy
Source: "side_en.bmp"; Flags: dontcopy
Source: "side_es.bmp"; Flags: dontcopy

[InstallDelete]
; restos do instalador anterior (NSIS): o desinstalador antigo NAO e executado.
Type: files; Name: "{app}\Desinstalar.exe"
Type: files; Name: "{userdesktop}\ZLPlay.lnk"
Type: filesandordirs; Name: "{userprograms}\ZLPlay"

[Icons]
Name: "{group}\{#Nome}"; Filename: "{app}\{#Exe}"; IconFilename: "{app}\ZLPlay-logo.ico"
Name: "{autodesktop}\{#Nome}"; Filename: "{app}\{#Exe}"; IconFilename: "{app}\ZLPlay-logo.ico"; Check: WantDesktop

[Registry]
Root: HKCU; Subkey: "Software\Classes\.zlplay"; ValueType: string; ValueData: "ZLPlay.Project"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\.zlset"; ValueType: string; ValueData: "ZLPlay.Repertoire"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\.zlplaylibrary"; ValueType: string; ValueData: "ZLPlay.Repertoire"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\.zlmap"; ValueType: string; ValueData: "ZLPlay.Mapping"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Project"; ValueType: string; ValueData: "Projeto ZL Play"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Project\DefaultIcon"; ValueType: string; ValueData: "{app}\ZLPlay-logo.ico,0"; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Project\shell\open\command"; ValueType: string; ValueData: """{app}\{#Exe}"" ""%1"""; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Repertoire"; ValueType: string; ValueData: "Repertório ZL Play"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Repertoire\DefaultIcon"; ValueType: string; ValueData: "{app}\ZLPlay-logo.ico,0"; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Repertoire\shell\open\command"; ValueType: string; ValueData: """{app}\{#Exe}"" ""%1"""; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Mapping"; ValueType: string; ValueData: "Mapeamento ZL Play"; Flags: uninsdeletekey; Check: WantAssoc
Root: HKCU; Subkey: "Software\Classes\ZLPlay.Mapping\DefaultIcon"; ValueType: string; ValueData: "{app}\ZLPlay-logo.ico,0"; Check: WantAssoc

[UninstallDelete]
; como no instalador anterior: desinstalar remove as preferencias.
Type: filesandordirs; Name: "{userappdata}\ZLPlay-Native"
Type: filesandordirs; Name: "{app}\pads"
Type: dirifempty; Name: "{app}"
[Code]
// ---------- instalador em três telas: início, instalando (barra de progresso) e pronto ----------
var
  StartPage: TWizardPage;
  DirBox: TNewEdit;
  CkDesktop, CkAssoc: TNewCheckBox;
  Side: TBitmapImage;
  FileList: TNewMemo;
  PctLabel, DoneText: TNewStaticText;
  OpenBtn: TNewButton;

function WantDesktop: Boolean;
begin
  Result := CkDesktop.Checked;
end;

#ifdef Ext
function WantAssoc: Boolean;
begin
  Result := CkAssoc.Checked;
end;
#endif

// lista dos arquivos que vão sendo copiados (só os 500 mais recentes ficam na tela)
procedure MostraArquivo;
var
  f, base: String;
begin
  f := ExpandConstant(CurrentFileName);
  base := AddBackslash(ExpandConstant('{app}'));
  if Pos(Lowercase(base), Lowercase(f)) = 1 then Delete(f, 1, Length(base));
  if FileList.Lines.Count > 500 then FileList.Lines.Delete(0);
  FileList.Lines.Add(f);
  FileList.SelStart := Length(FileList.Text);
  SendMessage(FileList.Handle, $00B7, 0, 0);
end;

function NewText(AParent: TWinControl; const Caption: String; X, Y, W, H, Size: Integer; Bold: Boolean): TNewStaticText;
begin
  Result := TNewStaticText.Create(WizardForm);
  Result.Parent := AParent;
  Result.AutoSize := False;
  Result.WordWrap := True;
  Result.Left := X;
  Result.Top := Y;
  Result.Width := W;
  Result.Height := H;
  if Size > 0 then Result.Font.Size := Size;
  if Bold then Result.Font.Style := [fsBold];
  Result.Caption := Caption;
end;

procedure BrowseClick(Sender: TObject);
var
  d: String;
begin
  d := DirBox.Text;
  if BrowseForFolder('', d, True) then
  begin
    if CompareText(ExtractFileName(d), '{#Nome}') <> 0 then d := AddBackslash(d) + '{#Nome}';
    DirBox.Text := d;
  end;
end;

procedure OpenClick(Sender: TObject);
var
  code: Integer;
begin
  ExecAsOriginalUser(ExpandConstant('{app}\{#Exe}'), '', '', SW_SHOWNORMAL, ewNoWait, code);
  WizardForm.NextButton.OnClick(WizardForm.NextButton);
end;

procedure InitializeWizard;
var
  art, w, h, x: Integer;
  P: TNewNotebookPage;
  Browse: TNewButton;
  lang: String;
begin
  art := ScaleX(220);
  WizardForm.ClientWidth := ScaleX(680);
  WizardForm.ClientHeight := ScaleY(430);
  WizardForm.MainPanel.Visible := False;
  WizardForm.Bevel1.Visible := False;
  WizardForm.Bevel.Visible := False;
  WizardForm.OuterNotebook.SetBounds(art, 0, WizardForm.ClientWidth - art, WizardForm.ClientHeight - ScaleY(48));
  x := ScaleX(26);
  w := WizardForm.OuterNotebook.Width - 2 * x;
  h := WizardForm.OuterNotebook.Height - ScaleY(30);
  WizardForm.InnerNotebook.SetBounds(x, ScaleY(24), w, h);

  lang := ActiveLanguage;
  ExtractTemporaryFile('side_' + lang + '.bmp');
  Side := TBitmapImage.Create(WizardForm);
  Side.Parent := WizardForm;
  Side.SetBounds(0, 0, art, WizardForm.ClientHeight);
  Side.Stretch := True;
  Side.Bitmap.LoadFromFile(ExpandConstant('{tmp}\side_' + lang + '.bmp'));
  Side.BringToFront;

  // 1 · início
  StartPage := CreateCustomPage(wpWelcome, CustomMessage('StartTitle'), '');
  NewText(StartPage.Surface, CustomMessage('StartTitle'), 0, 0, w, ScaleY(32), 16, True);
  NewText(StartPage.Surface, CustomMessage('StartSub'), 0, ScaleY(36), w, ScaleY(20), 0, False);
  NewText(StartPage.Surface, CustomMessage('InstallIn'), 0, ScaleY(78), w, ScaleY(18), 0, False);
  DirBox := TNewEdit.Create(WizardForm);
  DirBox.Parent := StartPage.Surface;
  DirBox.SetBounds(0, ScaleY(98), w - ScaleX(104), ScaleY(23));
  DirBox.Text := WizardForm.DirEdit.Text;
  Browse := TNewButton.Create(WizardForm);
  Browse.Parent := StartPage.Surface;
  Browse.SetBounds(w - ScaleX(96), ScaleY(96), ScaleX(96), ScaleY(27));
  Browse.Caption := SetupMessage(msgButtonWizardBrowse);
  Browse.OnClick := @BrowseClick;
  CkDesktop := TNewCheckBox.Create(WizardForm);
  CkDesktop.Parent := StartPage.Surface;
  CkDesktop.SetBounds(0, ScaleY(142), w, ScaleY(21));
  CkDesktop.Caption := CustomMessage('DesktopIcon');
  CkDesktop.Checked := True;
#ifdef Ext
  CkAssoc := TNewCheckBox.Create(WizardForm);
  CkAssoc.Parent := StartPage.Surface;
  CkAssoc.SetBounds(0, ScaleY(170), w, ScaleY(21));
  CkAssoc.Caption := CustomMessage('Assoc');
  CkAssoc.Checked := True;
#endif
  NewText(StartPage.Surface, CustomMessage('Space'), 0, StartPage.SurfaceHeight - ScaleY(22), w, ScaleY(18), 0, False);

  // 2 · instalando
  P := WizardForm.InstallingPage;
  WizardForm.StatusLabel.Visible := False;
  WizardForm.FilenameLabel.Visible := False;
  NewText(P, CustomMessage('Installing'), 0, 0, w, ScaleY(32), 16, True);
  PctLabel := NewText(P, '0%', 0, ScaleY(36), w, ScaleY(18), 0, False);
  WizardForm.ProgressGauge.SetBounds(0, ScaleY(62), w, ScaleY(10));
  FileList := TNewMemo.Create(WizardForm);
  FileList.Parent := P;
  FileList.SetBounds(0, ScaleY(88), w, WizardForm.InnerNotebook.Height - ScaleY(88));
  FileList.ReadOnly := True;
  FileList.TabStop := False;
  FileList.WordWrap := False;
  FileList.ScrollBars := ssNone;
  FileList.Font.Name := 'Consolas';
  FileList.Font.Size := 8;

  // 3 · pronto
  WizardForm.WizardBitmapImage2.Visible := False;
  WizardForm.FinishedHeadingLabel.SetBounds(x, ScaleY(110), w, ScaleY(36));
  WizardForm.FinishedHeadingLabel.Caption := CustomMessage('DoneTitle');
  WizardForm.FinishedLabel.Visible := False;
  WizardForm.RunList.Visible := False;
  DoneText := NewText(WizardForm.FinishedPage, '', x, ScaleY(152), w, ScaleY(40), 0, False);
  OpenBtn := TNewButton.Create(WizardForm);
  OpenBtn.Parent := WizardForm.FinishedPage;
  OpenBtn.SetBounds(x, ScaleY(212), w, ScaleY(40));
  OpenBtn.Caption := CustomMessage('RunApp');
  OpenBtn.Font.Style := [fsBold];
  OpenBtn.OnClick := @OpenClick;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  Side.BringToFront;
  if CurPageID = StartPage.ID then
  begin
    WizardForm.NextButton.Caption := SetupMessage(msgButtonInstall);
    WizardForm.BackButton.Visible := False;
  end;
  if CurPageID = wpFinished then
  begin
    if WantDesktop then DoneText.Caption := CustomMessage('DoneBoth') else DoneText.Caption := CustomMessage('DoneStart');
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if CurPageID = StartPage.ID then WizardForm.DirEdit.Text := DirBox.Text;
end;

procedure CurInstallProgressChanged(CurProgress, MaxProgress: Integer);
begin
  if MaxProgress > 0 then PctLabel.Caption := IntToStr((CurProgress div 100) * 100 div ((MaxProgress div 100) + 1)) + '%';
end;

// ---------- ZL Play: atualizar por cima da instalacao anterior ----------
function PastaPadrao(Param: String): String;
var
  d: String;
begin
  if RegQueryStringValue(HKCU, '{#ChaveAntiga}', 'InstallLocation', d) and (d <> '') then Result := d
  else Result := ExpandConstant('{localappdata}\Programs\ZLPlay');
end;

function MesmaPasta(const Chave, Valor: String): Boolean;
var
  d: String;
begin
  Result := RegQueryStringValue(HKCU, Chave, Valor, d) and (CompareText(RemoveBackslash(d), RemoveBackslash(ExpandConstant('{app}'))) = 0);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  // nao sobrescrever outro programa com o mesmo nome (ex.: o ZLPlay antigo em Electron)
  if FileExists(ExpandConstant('{app}\{#Exe}')) and not MesmaPasta('{#ChaveAntiga}', 'InstallLocation')
     and not MesmaPasta('{#ChaveAntiga}_is1', 'Inno Setup: App Path') then
    Result := ExpandConstant('{app}') + ' - ZLPlay.exe';
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then RegDeleteKeyIncludingSubkeys(HKCU, '{#ChaveAntiga}');
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep <> usPostUninstall then exit;
  RegDeleteKeyIncludingSubkeys(HKCU, 'Software\ZLPlayNative');
end;