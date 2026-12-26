#include "ui/Language.h"
#include "Catalog.h"
#include <QtConcurrent>
#include <QDialog>
#include <QListWidget>
#include <QLineEdit>
#include "platforms/Platform.h"

QByteArray download(QUrl,QString);
QList<Category> categories(int site){
    return sites[site].defaults();
}
static QList<Category> directoryRows(int site){
    const auto &p=sites[site];
    return p.parseDirectory(download(p.categoriesUrl,p.resolve().toString()));
}
void Catalog::allCategories(){
    QDialog dlg(this);
    dlg.setWindowTitle(uiText(sites[site].name)+uiText(" · 全部分类"));
    dlg.resize(qMin(840,width()),qMin(540,height()));
    auto col=new QVBoxLayout(&dlg);
    col->setContentsMargins(18,16,18,16);
    auto filter=new QLineEdit;
    filter->setClearButtonEnabled(true);
    filter->setPlaceholderText(uiText("输入分类名称或分区名筛选"));
    auto grid=new QListWidget;
    grid->setViewMode(QListView::IconMode);
    grid->setMovement(QListView::Static);
    grid->setResizeMode(QListView::Adjust);
    grid->setUniformItemSizes(true);
    grid->setGridSize(QSize(153,64));
    grid->setWordWrap(false);
    grid->setObjectName("categoryGrid");
    grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    grid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto status=new QLabel;
    col->addWidget(filter);col->addWidget(grid,1);col->addWidget(status);
    auto populate=[&]{
        grid->clear();
        int i=0;
        const auto search=filter->text().trimmed();
        for(const auto &c:qAsConst(directory[site])){
            if((c.name+" "+c.group+" "+uiText(c.name)+" "+uiText(c.group)).contains(search,Qt::CaseInsensitive)){
                auto item=new QListWidgetItem(uiText(c.name)+"\n"+(c.group.isEmpty()?QString(uiText("常用")):uiText(c.group)),grid);
                item->setTextAlignment(Qt::AlignCenter);
                item->setData(Qt::UserRole,i);
                item->setToolTip(c.name.toHtmlEscaped());
                if(selected[site]==i)grid->setCurrentItem(item);
            }
            ++i;
        }
        status->setText(QString(uiText("%1 个分类   ·   ")).arg(grid->count())+(synced[site]?uiText("已同步平台目录"):uiText("正在同步平台目录…")));
    };
    connect(filter,&QLineEdit::textChanged,&dlg,populate);
    connect(grid,&QListWidget::itemClicked,&dlg,&QDialog::accept);
    connect(grid,&QListWidget::itemActivated,&dlg,&QDialog::accept);
    connect(filter,&QLineEdit::returnPressed,&dlg,[&]{if(grid->count()){grid->setCurrentRow(0);dlg.accept();}});
    populate();
    if(!synced[site]){
        auto task=new QFutureWatcher<QList<Category>>(&dlg);
        connect(task,&QFutureWatcherBase::finished,&dlg,[&,task]{
            QSet<QString> seen;
            auto &rows=directory[site];
            for(auto c:rows)seen.insert(c.key);
            for(auto c:task->result()){
                if(seen.contains(c.key)||c.name.isEmpty()||!QRegularExpression("^[0-9_]+(&areaId=[0-9]+)?$").match(c.key).hasMatch())continue;
                seen.insert(c.key);rows.append(c);
            }
            synced[site]=!task->result().isEmpty();
            populate();
            if(!synced[site])status->setText(uiText("目录同步失败，已保留常用分类。重新打开可重试"));
        });
        task->setFuture(QtConcurrent::run(directoryRows,site));
    }
    if(dlg.exec()==QDialog::Accepted&&grid->currentItem())category(grid->currentItem()->data(Qt::UserRole).toInt());
}
