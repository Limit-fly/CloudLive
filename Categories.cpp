#include "Catalog.h"
QList<Category> categories(int site){
    if(site==0)return {{"推荐","all"},{"网游","2"},{"手游","3"},{"单机","6"},{"娱乐","1"},{"电台","5"},{"虚拟主播","9"},{"聊天室","14"},{"生活","10"},{"知识","11"},{"赛事","13"},{"互动玩法","15"},{"购物","16"}};
    if(site==1)return {{"推荐","0_0"},{"英雄联盟","2_1"},{"王者荣耀","2_181"},{"CS2","2_6"},{"三角洲行动","2_4133"},{"DOTA2","2_3"},{"和平精英","2_350"},{"星秀","2_1008"},{"户外","2_124"},{"颜值","2_201"}};
    return {{"游戏","103"},{"聊天","101"},{"音乐","102"},{"二次元","104"},{"舞蹈","105"},{"文化","106"},{"生活","107"},{"运动","108"},
        {"三角洲行动","103_1_1011032","游戏"},{"王者荣耀","103_1_1010045","游戏"},
        {"和平精英","103_1_1010032","游戏"},{"无畏契约","103_1_1010017","游戏"},
        {"英雄联盟","103_1_1010014","游戏"},{"火影忍者手游","103_1_1010042","游戏"},
        {"QQ飞车端游","103_1_1010146","游戏"},{"金铲铲之战","103_1_1010055","游戏"},
        {"CSGO","103_1_1010003","游戏"},{"穿越火线","103_1_1010037","游戏"}};
}

#include <QtConcurrent>
#include <QDialog>
#include <QListWidget>
#include <QLineEdit>
#include "Platform.h"

QByteArray download(QUrl,QString);
static QList<Category> directoryRows(int site){
    const QStringList urls={"https://api.live.bilibili.com/room/v1/Area/getList",
        "https://www.douyu.com/api/v1/game","https://live.douyin.com/categorynew/4_103"};
    auto bytes=download(QUrl(urls[site]),sites[site].resolve().toString());
    QList<Category> out;
    if(site==2){
        bytes.replace("\\\"","\"");
        const QByteArray marker="\"categoryData\":";
        int p=bytes.indexOf(marker+"[");
        if(p<0)return {};
        p+=marker.size();
        int depth=0;
        for(int j=p;j<bytes.size();++j){
            if(bytes[j]=='[')++depth;
            if(bytes[j]==']'&&!--depth){bytes=bytes.mid(p,j-p+1);break;}
        }
        for(auto v:QJsonDocument::fromJson(bytes).array()){
            auto root=v.toObject()["partition"].toObject();
            auto id=root["id_str"].toString();
            auto name=root["title"].toString();
            out.append(Category{name,id,"频道"});
            for(auto sub:v.toObject()["sub_partition"].toArray()){
                auto item=sub.toObject()["partition"].toObject();
                out.append(Category{item["title"].toString(),id+"_"+QString::number(item["type"].toInt())+"_"+item["id_str"].toString(),name});
            }
        }
    }else{
        for(auto v:QJsonDocument::fromJson(bytes).object()["data"].toArray()){
            auto x=v.toObject();
            if(site==1){
                int n=x["online_room"].toVariant().toInt();
                out.append(Category{x["game_name"].toString(),"2_"+x["cate_id"].toVariant().toString(),n?QString("%1 个直播间").arg(n):"暂无直播"});
            }else{
                auto id=x["id"].toVariant().toString(),name=x["name"].toString();
                out.append(Category{name,id,"主分区"});
                for(auto child:x["list"].toArray()){
                    auto c=child.toObject();
                    out.append(Category{c["name"].toString(),id+"&areaId="+c["id"].toVariant().toString(),name});
                }
            }
        }
        if(site==1)std::stable_partition(out.begin(),out.end(),[](const Category &c){return c.group!="暂无直播";});
    }
    return out;
}
void Catalog::allCategories(){
    QDialog dlg(this);
    dlg.setWindowTitle(sites[site].name+" · 全部分类");
    dlg.resize(qMin(840,width()),qMin(540,height()));
    auto col=new QVBoxLayout(&dlg);
    col->setContentsMargins(18,16,18,16);
    auto filter=new QLineEdit;
    filter->setClearButtonEnabled(true);
    filter->setPlaceholderText("输入分类名称或分区名筛选");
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
            if((c.name+" "+c.group).contains(search,Qt::CaseInsensitive)){
                auto item=new QListWidgetItem(c.name+"\n"+(c.group.isEmpty()?QString("常用"):c.group),grid);
                item->setTextAlignment(Qt::AlignCenter);
                item->setData(Qt::UserRole,i);
                item->setToolTip(c.name.toHtmlEscaped());
                if(selected[site]==i)grid->setCurrentItem(item);
            }
            ++i;
        }
        status->setText(QString("%1 个分类   ·   ").arg(grid->count())+(synced[site]?"已同步平台目录":"正在同步平台目录…"));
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
            if(!synced[site])status->setText("目录同步失败，已保留常用分类。重新打开可重试");
        });
        task->setFuture(QtConcurrent::run(directoryRows,site));
    }
    if(dlg.exec()==QDialog::Accepted&&grid->currentItem())category(grid->currentItem()->data(Qt::UserRole).toInt());
}


