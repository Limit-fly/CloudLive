#pragma once
#include <QApplication>
#include <QWinEventNotifier>
#include <qt_windows.h>

// Gate initialization before touching the WebView profile. Kernel handles disappear
// automatically on termination, even if the application did not shut down cleanly.
class SingleInstance final {
    HANDLE wake=nullptr,gate=nullptr;
    static constexpr auto marker=L"CloudLive.MainWindow.802FF3C4";
    static BOOL CALLBACK allowActivation(HWND hwnd,LPARAM){
        if(!GetPropW(hwnd,marker))return TRUE;
        DWORD pid=0;
        GetWindowThreadProcessId(hwnd,&pid);
        if(pid)AllowSetForegroundWindow(pid);
        return FALSE;
    }
public:
    SingleInstance()=default;
    SingleInstance(const SingleInstance&)=delete;
    SingleInstance& operator=(const SingleInstance&)=delete;
    ~SingleInstance(){
        if(gate)CloseHandle(gate);
        if(wake)CloseHandle(wake);
    }
    bool acquire(){
        wake=CreateEventW(nullptr,FALSE,FALSE,L"Local\\CloudLive.Wake.802FF3C4");
        gate=CreateMutexW(nullptr,FALSE,L"Local\\CloudLive.Instance.802FF3C4");
        const auto error=GetLastError();
        if(!gate||!wake){
            MessageBoxW(nullptr,L"无法检查运行中的云上直播，请稍后重试。",L"云上直播",MB_OK|MB_ICONWARNING);
            return false;
        }
        if(error!=ERROR_ALREADY_EXISTS)return true;
        EnumWindows(allowActivation,0);
        SetEvent(wake);
        return false;
    }
    void attach(QWidget *window){
        SetPropW(reinterpret_cast<HWND>(window->winId()),marker,reinterpret_cast<HANDLE>(1));
        auto watcher=new QWinEventNotifier(wake,window);
        QObject::connect(watcher,&QWinEventNotifier::activated,window,[window]{
            if(window->isMinimized())window->setWindowState(window->windowState()&~Qt::WindowMinimized);
            window->show();
            QWidget *target=QApplication::activeModalWidget();
            if(!target)target=window;
            target->raise();
            target->activateWindow();
            SetForegroundWindow(reinterpret_cast<HWND>(target->winId()));
        });
    }
};
