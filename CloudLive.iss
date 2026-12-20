#define Name "云上直播 CloudLive"
[Setup]
AppId=Limit-fly.CloudLive
AppName={#Name}
AppVersion=1.0.0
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
SetupIconFile=CloudLive.ico
UninstallDisplayIcon={app}\CloudLive.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
AppMutex=Local\CloudLive.Instance.802FF3C4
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
FinishedLabel=现在可以从开始菜单打开云上直播。
FinishedLabelNoIcons=安装完成。
ClickFinish=点击“完成”退出安装程序。
StatusCreateDirs=正在创建目录…
StatusExtractFiles=正在安装程序文件…
StatusCreateIcons=正在创建快捷方式…
StatusSavingUninstall=正在保存卸载信息…
UninstallAppTitle=卸载云上直播
UninstallAppFullTitle=卸载 %1
ConfirmUninstall=确定卸载 %1 吗？本机观看历史、缓存和登录数据将保留。
UninstalledAll=已卸载 %1。
WizardUninstalling=正在卸载
StatusUninstalling=正在删除程序文件…
[Files]
Source: "build\bundle\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs uninsrestartdelete
[Icons]
Name: "{userprograms}\{#Name}"; Filename: "{app}\CloudLive.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\云上直播"; Filename: "{app}\CloudLive.exe"; WorkingDir: "{app}"; Check: WantDesktop
[Run]
Filename: "{app}\CloudLive.exe"; Description: "启动云上直播"; Flags: nowait postinstall skipifsilent
[Code]
var Shortcut: TNewCheckBox;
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
  Result := Shortcut.Checked;
end;
