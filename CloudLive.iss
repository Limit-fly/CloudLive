#define Name "云上直播 CloudLive"
[Setup]
AppId=Limit-fly.CloudLive
AppName={#Name}
AppVersion=1.1.11
AppPublisher=Limit-fly
AppPublisherURL=https://github.com/Limit-fly/CloudLive
DefaultDirName={localappdata}\Programs\CloudLive
DefaultGroupName={#Name}
DisableProgramGroupPage=yes
DisableDirPage=no
DisableReadyPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=6.1sp1
OutputDir=dist
OutputBaseFilename=CloudLive-Setup-x64
SetupIconFile=resources\CloudLive.ico
UninstallDisplayIcon={app}\CloudLive.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
Uninstallable=not IsPortableUpdate
CreateUninstallRegKey=not IsPortableUpdate
CloseApplications=no
RestartApplications=no
[Languages]
Name: "zh"; MessagesFile: "compiler:Default.isl"
[LangOptions]
LanguageName=简体中文
LanguageID=$0804
DialogFontName=Microsoft YaHei UI
DialogFontSize=10
[Messages]
SetupAppTitle=云上直播安装程序
SetupWindowTitle=安装 %1
ButtonNext=下一步(&N)
ButtonInstall=立即安装(&I)
ButtonCancel=取消
ButtonFinish=完成
ButtonBack=上一步
ButtonBrowse=浏览…
ButtonWizardBrowse=浏览…
ButtonNewFolder=新建文件夹
ButtonOK=确定
ButtonYes=是
ButtonNo=否
SetupAppRunningError=请先退出正在运行的 %1，再继续安装。
UninstallAppRunningError=请先退出正在运行的 %1，再继续卸载。
ExitSetupTitle=退出安装
ExitSetupMessage=安装尚未完成，确定退出吗？
DirExistsTitle=目录已存在
DirExists=目录 %1 已存在，要安装到这里吗？
WizardSelectDir=安装云上直播
SelectDirDesc=选择安装目录与快捷方式
SelectDirLabel3=程序将安装到以下位置
SelectDirBrowseLabel=请选择当前用户有写入权限的目录，用于保存观看历史和表情缓存。
DiskSpaceMBLabel=至少需要 [mb] MB 可用空间。
BrowseDialogTitle=选择安装目录
BrowseDialogLabel=选择一个文件夹，点击确定继续。
WizardPreparing=准备安装
WizardInstalling=正在安装
InstallingLabel=正在安装云上直播，请稍候。
FinishedHeadingLabel=云上直播已安装
FinishedLabel=启动时会检查播放环境。若缺少 WebView2，请按照提示联网安装。
FinishedLabelNoIcons=安装完成。
ClickFinish=点击“完成”退出安装程序。
StatusCreateDirs=正在创建目录…
StatusExtractFiles=正在安装程序文件…
StatusCreateIcons=正在创建快捷方式…
StatusSavingUninstall=正在保存卸载信息…
UninstallAppTitle=卸载云上直播
UninstallAppFullTitle=卸载 %1
ConfirmUninstall=确定卸载 %1 吗？%n%n将删除此安装目录的观看历史和表情缓存，以及当前 Windows 用户的云上直播设置、日志、更新缓存和登录数据。%n%n绿色版也需要重新登录。其他副本的本地历史和平台云端记录不受影响。
UninstalledAll=已卸载 %1。
WizardUninstalling=正在卸载
StatusUninstalling=正在删除程序文件…
[Files]
Source: "build\bundle\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs uninsrestartdelete
[Icons]
Name: "{userprograms}\{#Name}"; Filename: "{app}\CloudLive.exe"; WorkingDir: "{app}"; Check: not IsUpdate
Name: "{userdesktop}\云上直播"; Filename: "{app}\CloudLive.exe"; WorkingDir: "{app}"; Check: WantDesktop
[Run]
Filename: "{app}\CloudLive.exe"; WorkingDir: "{app}"; Flags: nowait; Check: RestartUpdated
Filename: "{app}\CloudLive.exe"; Description: "启动云上直播"; Flags: nowait postinstall skipifsilent
[Code]
var Shortcut: TNewCheckBox;
function IsPortableUpdate: Boolean;
begin
  Result := ExpandConstant('{param:CLOUDUPDATE|}') = 'portable';
end;

function IsUpdate: Boolean;
begin
  Result := IsPortableUpdate or (ExpandConstant('{param:CLOUDUPDATE|}') = 'installed');
end;

function RestartUpdated: Boolean;
begin
  Result := IsUpdate and (ExpandConstant('{param:NORELAUNCH|0}') <> '1');
end;

function PlayerOpen: Boolean;
begin
  Result := CheckForMutexes('Local\CloudLive.Instance.802FF3C4');
end;

function InitializeSetup: Boolean;
var
  Tick: Integer;
begin
  if IsUpdate then begin
    for Tick := 1 to 300 do begin
      if not PlayerOpen then Break;
      Sleep(100);
    end;
  end;
  Result := not PlayerOpen;
  if not Result then MsgBox('请先退出云上直播，再重新更新。', mbError, MB_OK);
end;

function InitializeUninstall: Boolean;
begin
  Result := not PlayerOpen;
  if not Result then MsgBox('请先退出云上直播。', mbError, MB_OK);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if PlayerOpen then Result := '云上直播仍在运行，请退出后重试。'
  else if IsUpdate and not FileExists(ExpandConstant('{app}\CloudLive.exe')) then
    Result := '找不到原播放器，更新已取消。';
end;

procedure InitializeWizard;
begin
  Shortcut := TNewCheckBox.Create(WizardForm);
  Shortcut.Parent := WizardForm.SelectDirPage;
  Shortcut.Left := WizardForm.DirEdit.Left;
  Shortcut.Top := WizardForm.DirEdit.Top + WizardForm.DirEdit.Height + ScaleY(18);
  Shortcut.Width := WizardForm.DirEdit.Width;
  Shortcut.Caption := '创建桌面快捷方式';
  Shortcut.Checked := ExpandConstant('{param:DESKTOP|1}') <> '0';
end;
function WantDesktop: Boolean;
begin
  Result := (not IsUpdate) and Shortcut.Checked;
end;

// Run only on confirmed uninstall. Never follow directory junctions into other data.
function CloudAttributes(Path: String): LongWord;
  external 'GetFileAttributesW@kernel32.dll stdcall uninstallonly';

var CleanupFailed: Boolean;

function SafeFolder(Path: String): Boolean;
begin
  Result := DirExists(Path);
  if Result and ((CloudAttributes(Path) and $400) <> 0) then begin
    Log('Skipped reparse point: ' + Path);
    CleanupFailed := True;
    Result := False;
  end;
end;

procedure CleanTree(Path: String);
var
  Entry: TFindRec;
  Child: String;
begin
  if not SafeFolder(Path) then Exit;
  if FindFirst(Path + '\*', Entry) then begin
    try
      repeat
        if (Entry.Name <> '.') and (Entry.Name <> '..') then begin
          Child := Path + '\' + Entry.Name;
          if (Entry.Attributes and $400) <> 0 then
            CleanupFailed := True
          else if (Entry.Attributes and $10) <> 0 then
            CleanTree(Child)
          else if not DeleteFile(Child) then
            CleanupFailed := True;
        end;
      until not FindNext(Entry);
    finally
      FindClose(Entry);
    end;
  end;
  if not RemoveDir(Path) then begin
    Log('Could not clear directory: ' + Path);
    CleanupFailed := True;
  end;
end;

procedure ClearPlatformData(AppDir, Host: String);
var
  History, Cache: String;
begin
  History := AppDir + '\History';
  Cache := AppDir + '\EmojiCache';
  if SafeFolder(History) then begin
    History := History + '\' + Host + '.json';
    if FileExists(History) and not DeleteFile(History) then CleanupFailed := True;
  end;
  if SafeFolder(Cache) then CleanTree(Cache + '\' + Host);
end;

procedure ClearSharedData(Root: String);
begin
  if not SafeFolder(Root) then Exit;
  CleanTree(Root + '\Browser');
  CleanTree(Root + '\Logs');
  CleanTree(Root + '\Updates');
  if SafeFolder(Root + '\Legacy') then begin
    CleanTree(Root + '\Legacy\Browser');
    RemoveDir(Root + '\Legacy');
  end;
  RemoveDir(Root);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  AppDir, Root, Settings, Startup, RunKey: String;
begin
  if CurUninstallStep <> usPostUninstall then Exit;
  AppDir := ExpandConstant('{app}');
  Root := ExpandConstant('{localappdata}\CloudLive');
  Settings := 'Software\CloudLive\CloudLive';
  RunKey := 'Software\Microsoft\Windows\CurrentVersion\Run';
  if RegQueryStringValue(HKCU, RunKey, 'CloudLive', Startup) and
     (CompareText(Startup, '"' + AppDir + '\CloudLive.exe"') = 0) then
    if not RegDeleteValue(HKCU, RunKey, 'CloudLive') then CleanupFailed := True;
  if SafeFolder(AppDir) then begin
    ClearPlatformData(AppDir, 'live.bilibili.com');
    ClearPlatformData(AppDir, 'www.douyu.com');
    ClearPlatformData(AppDir, 'live.douyin.com');
    if SafeFolder(AppDir + '\History') then RemoveDir(AppDir + '\History');
    if SafeFolder(AppDir + '\EmojiCache') then RemoveDir(AppDir + '\EmojiCache');
  end;
  if SafeFolder(Root) then begin
    ClearSharedData(Root + '\CloudLive');
    ClearSharedData(Root);
  end;
  if RegKeyExists(HKCU, Settings) and not RegDeleteKeyIncludingSubkeys(HKCU, Settings) then
    CleanupFailed := True;
  if CleanupFailed then begin
    Log('CloudLive data cleanup incomplete');
    SuppressibleMsgBox('部分本机数据未能清除。请检查安装目录和 ' + Root +
      ' 中的云上直播数据是否仍被占用。', mbError, MB_OK, IDOK);
  end;
end;
