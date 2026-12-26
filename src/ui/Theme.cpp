#include "Theme.h"
#include <QApplication>
#include <QFile>
#include <QLibrary>
#include <QRegularExpression>
#include <QSettings>
#include <QTimer>
#include <qt_windows.h>

namespace {
QColor accent;
QColor blend(QColor a,QColor b,double p){
    auto mix=[p](int x,int y){return qRound(x*(1-p)+y*p);};
    return QColor(mix(a.red(),b.red()),mix(a.green(),b.green()),mix(a.blue(),b.blue()),a.alpha());
}
}
QColor Theme::systemAccent(){
    using GetColor=HRESULT(WINAPI *)(DWORD*,BOOL*);
    static QLibrary dwm("dwmapi");
    static auto get=reinterpret_cast<GetColor>(dwm.resolve("DwmGetColorizationColor"));
    DWORD color=0;BOOL opaque=FALSE;
    if(get&&SUCCEEDED(get(&color,&opaque)))return QColor::fromRgb(color&0xffffff);
    auto rgb=GetSysColor(COLOR_HIGHLIGHT);
    return QColor(GetRValue(rgb),GetGValue(rgb),GetBValue(rgb));
}
QColor Theme::color(QColor base){
    if(!accent.isValid()||base.red()<170||base.red()-base.green()<4||
       base.blue()<=base.green()||base.blue()-base.green()>(base.red()-base.green())*.55)return base;
    // Use pale tints for hover surfaces and keep white button labels legible.
    double tone=base.green()/255.;
    QColor result=tone>.55?blend(accent,Qt::white,tone):blend(accent,Qt::black,qBound(0.,(239-base.red())/160.,.45));
    if(tone<=.55)while(qGray(result.rgb())>140)result=result.darker(110);
    result.setAlpha(base.alpha());
    return result;
}
QString Theme::style(QString css){
    if(!accent.isValid())return css;
    static const QRegularExpression hex("#[0-9A-Fa-f]{6}(?![0-9A-Fa-f])");
    auto it=hex.globalMatch(css);
    QString result;
    int offset=0;
    while(it.hasNext()){
        const auto m=it.next();
        result+=css.mid(offset,m.capturedStart()-offset)+color(QColor(m.captured())).name();
        offset=m.capturedEnd();
    }
    return result+css.mid(offset);
}
void Theme::apply(QSettings &s){
    auto mode=s.value("ui/theme").toString();
    accent=mode=="system"?systemAccent():mode=="custom"?QColor(s.value("ui/color").toString()):QColor();
    QFile file(":/theme.qss");
    if(file.open(QFile::ReadOnly))qApp->setStyleSheet(style(QString::fromUtf8(file.readAll())));
}
void Theme::watch(QSettings &s){
    auto timer=new QTimer(&s);
    QObject::connect(timer,&QTimer::timeout,&s,[&s]{
        if(s.value("ui/theme").toString()=="system"&&accent!=systemAccent())apply(s);
    });
    timer->start(3000);
}
