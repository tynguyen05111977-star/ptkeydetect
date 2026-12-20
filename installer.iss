#define AppName "pt.KeyDetect Lite"
#define Src "build\PtKeyDetect_artefacts\Release\VST3\ptKeyDetect Lite.vst3"

[Setup]
AppId={{6F1B2C0E-5A3D-4C71-9E21-7D4B8A90C1E3}
AppName={#AppName}
AppVersion=1.0.0
AppPublisher=pt
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=yes
DisableFinishedPage=no
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
OutputDir=dist
OutputBaseFilename=ptKeyDetect-Lite-Setup
UninstallDisplayName={#AppName}

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"

[Messages]
SetupWindowTitle=Cài đặt - %1
ButtonInstall=Cài đặt
ButtonNext=Tiếp
ButtonBack=Quay lại
ButtonCancel=Hủy
ButtonFinish=Hoàn tất
WizardReady=Sẵn sàng cài đặt
ReadyLabel1=Cài đặt đã sẵn sàng cài [name] trên máy tính của bạn.
ReadyLabel2b=Nhấn Cài đặt để tiếp tục.
WizardInstalling=Đang cài đặt
InstallingLabel=Vui lòng chờ trong khi [name] được cài đặt.
FinishedHeadingLabel=Hoàn tất cài đặt
FinishedLabelNoIcons=[name] đã được cài vào thư mục VST3. Hãy quét lại plugin trong Cubase.
ExitSetupTitle=Thoát cài đặt
ExitSetupMessage=Cài đặt chưa hoàn tất. Bạn có chắc muốn thoát?

[Files]
Source: "{#Src}\*"; DestDir: "{commoncf64}\VST3\ptKeyDetect Lite.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
