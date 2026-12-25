#include "SessionStore.h"
#include <QDir>
#include <QFileInfo>
#include <qt_windows.h>

namespace {
QString protectOne(const QString &path,bool transient=false){
    const auto native=QDir::toNativeSeparators(path);
    const auto p=reinterpret_cast<LPCWSTR>(native.utf16());
    const DWORD attrs=GetFileAttributesW(p);
    if(attrs==INVALID_FILE_ATTRIBUTES){
        const auto code=GetLastError();
        // Chromium may delete a temporary file between enumeration and inspection.
        // Only tolerate missing children under an already protected directory.
        if(transient&&(code==ERROR_FILE_NOT_FOUND||code==ERROR_PATH_NOT_FOUND))return {};
        return QString("无法访问会话目录或文件 (%1)").arg(code);
    }
    if(attrs&FILE_ATTRIBUTE_REPARSE_POINT)return "会话路径包含重解析点";
    if(attrs&FILE_ATTRIBUTE_ENCRYPTED)return {};
    if(!(attrs&FILE_ATTRIBUTE_DIRECTORY)){
        HANDLE h=CreateFileW(p,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                              nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE)return "无法验证会话文件，请关闭其他播放器实例后重试";
        BY_HANDLE_FILE_INFORMATION info{};
        bool safe=GetFileInformationByHandle(h,&info)&&info.nNumberOfLinks==1;
        CloseHandle(h);
        if(!safe)return "会话文件有多个链接或无法验证";
    }
    if(!EncryptFileW(p))return QString("Windows EFS 加密失败 (%1)").arg(GetLastError());
    DWORD state=0;
    if(!FileEncryptionStatusW(p,&state)||state!=FILE_IS_ENCRYPTED)return "未能确认 EFS 加密状态";
    return {};
}

QString protectTree(const QString &path){
    auto error=protectOne(path,true);
    if(!error.isEmpty()||!QFileInfo(path).isDir())return error;
    QDir d(path);
    if(!d.isReadable())return "不能读取会话目录";
    const auto entries=d.entryInfoList(QDir::AllEntries|QDir::Hidden|QDir::System|QDir::NoDotAndDotDot);
    for(const auto &entry:entries){
        error=protectTree(entry.absoluteFilePath());
        if(!error.isEmpty())return error;
    }
    return {};
}
}

QString SessionStore::protect(const QString &root,bool &efs){
    efs=false;
    if(!QDir::isAbsolutePath(root))return "找不到本机应用数据目录";
    // Preserve the original profile. Do not export cookies, form data or passwords.
    for(auto sub:QStringList{"","/EBWebView","/EBWebView/Default"}){
        auto dir=root+sub;
        if(!QDir().mkpath(dir))return "无法创建会话目录";
        if(sub.isEmpty()){
            auto native=QDir::toNativeSeparators(dir);
            auto p=reinterpret_cast<LPCWSTR>(native.utf16());
            DWORD state=0;
            DWORD attrs=GetFileAttributesW(p);
            if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return "无法验证会话目录";
            if(!(attrs&FILE_ATTRIBUTE_ENCRYPTED)){
                if(FileEncryptionStatusW(p,&state)&&(state==FILE_SYSTEM_NOT_SUPPORT||
                   state==FILE_USER_DISALLOWED||state==FILE_DIR_DISALLOWED))return {};
                if(!EncryptFileW(p)){
                    const auto code=GetLastError();
                    if(code==ERROR_NOT_SUPPORTED||code==ERROR_EFS_DISABLED)return {};
                    return QString("无法启用 Windows EFS (%1)").arg(code);
                }
            }
        }
        auto error=protectOne(dir);
        if(!error.isEmpty())return error;
    }
    efs=true;
    const auto state=root+"/EBWebView/Local State";
    if(QFileInfo::exists(state)){
        auto error=protectOne(state,true);
        if(!error.isEmpty())return error;
    }
    // Marking a directory with EFS only covers new files. Migrate existing web storage too.
    const QDir profile(root+"/EBWebView/Default");
    const QStringList names={"Network","Cookies*","Login Data*","Web Data*","Local Storage",
        "Session Storage","IndexedDB","WebStorage","Storage","Service Worker","File System",
        "Sessions*","Preferences*","Secure Preferences*","SharedStorage*","Local Extension Settings"};
    const auto entries=profile.entryInfoList(names,QDir::AllEntries|QDir::Hidden|QDir::System|QDir::NoDotAndDotDot);
    for(const auto &entry:entries){
        auto error=protectTree(entry.absoluteFilePath());
        if(!error.isEmpty())return error;
    }
    return {};
}
