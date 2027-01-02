#include "Language.h"
#include <QApplication>
#include <QAbstractButton>
#include <QMenu>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSystemTrayIcon>

namespace {
bool useEnglish=false;
const QJsonObject &dictionary(){
    static const QJsonObject data=[]{
        QFile f(":/en.json");
        f.open(QFile::ReadOnly);
        return QJsonDocument::fromJson(f.readAll()).object();
    }();
    return data;
}
QString translated(const QString &value,bool english){
    if(value.isEmpty())return value;
    const auto &data=dictionary();
    if(english)return data.value(value).toString(value);
    for(auto it=data.begin();it!=data.end();++it)
        if(it.value().toString()==value)return it.key();
    return value;
}
}
QString uiText(const QString &source){return useEnglish?translated(source,true):source;}
bool Language::english(){return useEnglish;}
void Language::setEnglish(bool enabled){
    if(useEnglish==enabled)return;
    useEnglish=enabled;
    // Only localize static controls. Never rewrite editor contents or chat history.
    auto change=[enabled](QObject *obj,const char *key,const QString &value){
        const auto original=obj->property(key).toString();
        if(!enabled&&!original.isEmpty()&&translated(original,true)==value)return original;
        if(enabled)obj->setProperty(key,value);
        return translated(value,enabled);
    };
    for(auto w:QApplication::allWidgets()){
        if(auto b=qobject_cast<QAbstractButton*>(w)){
            const auto shortcut=b->shortcut();
            b->setText(change(b,"originalLabel",b->text()));
            if(!shortcut.isEmpty())b->setShortcut(shortcut);
        }else if(auto combo=qobject_cast<QComboBox*>(w);combo&&combo->objectName()=="searchScope"){
            for(int i=0;i<combo->count();++i)combo->setItemText(i,translated(combo->itemText(i),enabled));
        }else if(auto field=qobject_cast<QLineEdit*>(w)){
            field->setPlaceholderText(change(field,"originalHint",field->placeholderText()));
        }else if(auto menu=qobject_cast<QMenu*>(w)){
            menu->setTitle(change(menu,"originalTitle",menu->title()));
            for(auto a:menu->actions())if(!a->isSeparator()&&!a->menu())
                a->setText(change(a,"originalLabel",a->text()));
        }else if(auto label=qobject_cast<QLabel*>(w)){
            if(!label->text().isEmpty()&&label->text().size()<100&&label->textFormat()!=Qt::PlainText)
                label->setText(change(label,"originalLabel",label->text()));
        }
        if(!w->toolTip().isEmpty())w->setToolTip(change(w,"originalTip",w->toolTip()));
        w->update();
    }
}
