#pragma once
#include "ui/Language.h"
#include "ui/PlayerCombo.h"
#include <QLineEdit>

inline PlayerCombo *searchScope(QLineEdit *field){
    auto combo=new PlayerCombo;
    combo->setObjectName("searchScope");
    combo->setFixedWidth(112);
    combo->setAccessibleName(uiText("搜索范围"));
    combo->addItems({uiText("综合"),uiText("直播间名"),uiText("主播名")});
    QObject::connect(combo,qOverload<int>(&QComboBox::currentIndexChanged),field,[field](int index){
        field->setPlaceholderText(uiText(index==1?"直播间名":index==2?"主播名":"搜索直播间或主播"));
    });
    return combo;
}
