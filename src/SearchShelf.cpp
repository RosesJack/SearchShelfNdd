#include <QtWidgets>
#include <functional>
#include <algorithm>
#include "pluginGl.h"
#include "Store.h"
class QsciScintilla;
static QString qs(const std::wstring& s) { return QString::fromStdWString(s); }
static QString shelfStatePath() {
    return QFileInfo(qs(config)).dir().filePath("SearchShelf-ui.ini");
}
static bool loadShelfExpanded(const QString& path) {
    QSettings settings(path,QSettings::IniFormat);
    return settings.value("Shelf/expanded",true).toBool();
}
static bool saveShelfExpanded(const QString& path,bool expanded) {
    QSettings settings(path,QSettings::IniFormat);
    settings.setValue("Shelf/expanded",expanded);settings.sync();
    return settings.status()==QSettings::NoError;
}
class Shelf : public QWidget {
    QMainWindow* host;
    QTableWidget* table;
    QLineEdit *kf,*df,*desc;
    QComboBox* cats;
    QLabel* count;
    std::vector<Entry> entries;
    bool healthy=true;
    QString path;
    QComboBox* search() {
        for(const auto& name:QStringList{"findComboBox","replaceTextBox","dirFindWhat","dirReplaceWhat","markTextBox"}) for(auto c:host->findChildren<QComboBox*>(name)) if(c->isVisibleTo(host)) return c;
        return host->findChild<QComboBox*>("findComboBox");
    }
    void error(QString s) { QMessageBox::warning(this, tr("搜索收藏"),s); }
    bool commit(const std::vector<Entry>& next) {
        if(!healthy) { error(tr("收藏文件损坏，已禁止覆盖。请先备份并修复配置文件：\n")+path); return false; }
        if(next.size()>1000) { error(tr("最多保存 1000 条收藏。")); return false; }
        if(!save(path.toStdWString(),next)) { error(tr("保存失败，原收藏未更改。\n")+path); return false; }
        entries=next; refresh(); return true;
    }
    int selected() { auto rows=table->selectionModel()->selectedRows(); return rows.size()==1?table->item(rows[0].row(),0)->data(Qt::UserRole).toInt():-1; }
    void refresh() {
        QString cat=cats->currentText(); int mode=cats->currentIndex();
        QSignalBlocker block(cats); cats->clear(); cats->addItems({tr("全部分类"),tr("未分类")});
        QSet<QString> names; for(auto&e:entries) if(!e.category.empty()) names.insert(qs(e.category));
        auto sorted=names.values(); sorted.sort(); cats->addItems(sorted); cats->setCurrentIndex(mode==1?1:(mode>=2?qMax(0,cats->findText(cat)):0));
        table->setRowCount(0);
        for(int i=0;i<int(entries.size());++i) {
            auto&e=entries[i];
            if(!qs(e.keyword).contains(kf->text(),Qt::CaseInsensitive)||!qs(e.description).contains(df->text(),Qt::CaseInsensitive)) continue;
            if(cats->currentIndex()==1&&!e.category.empty()) continue;
            if(cats->currentIndex()>1&&qs(e.category)!=cats->currentText()) continue;
            int r=table->rowCount(); table->insertRow(r);
            QStringList values{qs(e.keyword),qs(e.description),qs(e.category)};
            for(int j=0;j<3;++j) { auto item=new QTableWidgetItem(values[j]); item->setData(Qt::UserRole,i); table->setItem(r,j,item); }
        }
        count->setText(tr("%1 / %2 条").arg(table->rowCount()).arg(entries.size()));
    }
    void edit() {
        int i=selected(); if(i<0) { error(tr("请选择一条收藏。")); return; }
        QDialog dlg(this); dlg.setWindowTitle(tr("编辑收藏")); QFormLayout form(&dlg);
        QLineEdit key(qs(entries[i].keyword)), description(qs(entries[i].description)); QComboBox category; category.setEditable(true);
        key.setMaxLength(4096); description.setMaxLength(512); category.addItem(""); for(int n=2;n<cats->count();++n) category.addItem(cats->itemText(n)); category.setCurrentText(qs(entries[i].category)); category.lineEdit()->setMaxLength(128);
        form.addRow(tr("关键词"),&key); form.addRow(tr("描述"),&description); form.addRow(tr("分类"),&category);
        QDialogButtonBox buttons(QDialogButtonBox::Save|QDialogButtonBox::Cancel); form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,[&]{
            if(key.text().isEmpty()) { error(tr("关键词不能为空。")); return; }
            for(int n=0;n<int(entries.size());++n) if(n!=i&&qs(entries[n].keyword)==key.text()) { error(tr("关键词已存在。")); return; }
            auto next=entries; next[i].keyword=key.text().toStdWString(); next[i].description=description.text().toStdWString(); next[i].category=category.currentText().toStdWString();
            if(commit(next)) dlg.accept();
        }); dlg.resize(600,180); dlg.exec();
    }
    void transfer(bool importing) {
        auto file=importing?QFileDialog::getOpenFileName(this,tr("导入 SearchShelf 收藏"),{},"SearchShelf (*.ini)"):QFileDialog::getSaveFileName(this,tr("导出全部收藏"),"SearchShelf.ini","SearchShelf (*.ini)");
        if(file.isEmpty()) return;
        if(!importing) { if(!healthy||!save(file.toStdWString(),entries)) error(tr("导出失败。")); return; }
        std::vector<Entry> incoming; if(!load(file.toStdWString(),incoming)) { error(tr("收藏文件格式无效。")); return; }
        QMessageBox box(QMessageBox::Question,tr("导入收藏"),tr("追加会保留现有内容，并按完整关键词去重。覆盖会替换全部收藏。"),QMessageBox::NoButton,this);
        auto append=box.addButton(tr("追加导入"),QMessageBox::AcceptRole); auto replace=box.addButton(tr("覆盖导入"),QMessageBox::DestructiveRole); box.addButton(QMessageBox::Cancel); box.setDefaultButton(append); box.exec();
        if(box.clickedButton()!=append&&box.clickedButton()!=replace) return;
        auto next=box.clickedButton()==replace?std::vector<Entry>{}:entries;
        for(auto&e:incoming) if(std::none_of(next.begin(),next.end(),[&](const Entry& x){return x.keyword==e.keyword;})) next.push_back(e);
        commit(next);
    }
public:
    Shelf(QMainWindow* w):QWidget(w),host(w) {
        path=QCoreApplication::applicationDirPath()+"/plugin/config/SearchShelf.ini";
        if(!QDir().mkpath(QFileInfo(path).absolutePath())) path=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)+"/SearchShelf.ini";
        QDir().mkpath(QFileInfo(path).absolutePath()); config=path.toStdWString();
        if(QFile::exists(path)) healthy=load(config,entries);
        auto layout=new QVBoxLayout(this); auto filters=new QHBoxLayout; kf=new QLineEdit; df=new QLineEdit; cats=new QComboBox; count=new QLabel;
        kf->setPlaceholderText(tr("筛选关键词")); df->setPlaceholderText(tr("筛选描述")); filters->addWidget(kf); filters->addWidget(df); filters->addWidget(cats); auto clear=new QPushButton(tr("清除筛选")); filters->addWidget(clear); filters->addWidget(count); layout->addLayout(filters);
        table=new QTableWidget(0,3); table->setHorizontalHeaderLabels({tr("关键词"),tr("描述"),tr("分类")}); table->setSelectionBehavior(QAbstractItemView::SelectRows); table->setSelectionMode(QAbstractItemView::ExtendedSelection); table->setEditTriggers(QAbstractItemView::NoEditTriggers); table->horizontalHeader()->setStretchLastSection(true); table->setColumnWidth(0,330); table->setColumnWidth(1,210); layout->addWidget(table);
        auto actions=new QHBoxLayout; desc=new QLineEdit; desc->setMaxLength(512); desc->setPlaceholderText(tr("收藏描述（保存原搜索框中的关键词）")); actions->addWidget(desc); layout->addLayout(actions);
        auto button=[&](QString text,std::function<void()> fn){auto b=new QPushButton(text);actions->addWidget(b);connect(b,&QPushButton::clicked,this,fn);};
        button(tr("保存"),[this]{ auto c=search(); if(!c||c->currentText().isEmpty()) {error(tr("请先在原搜索框输入关键词。"));return;} if(c->currentText().size()>4096){error(tr("关键词不能超过 4096 字。"));return;} auto next=entries; auto key=c->currentText().toStdWString(); auto it=std::find_if(next.begin(),next.end(),[&](const Entry&e){return e.keyword==key;}); if(it!=next.end())it->description=desc->text().toStdWString();else next.push_back({key,desc->text().toStdWString(),{}, {}});commit(next); });
        button(tr("编辑"),[this]{edit();}); button(tr("删除"),[this]{auto rows=table->selectionModel()->selectedRows(); if(rows.empty())return; if(QMessageBox::question(this,tr("删除收藏"),tr("确定删除选中的 %1 条收藏？").arg(rows.size()),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return; QSet<int> ids;for(auto r:rows)ids.insert(table->item(r.row(),0)->data(Qt::UserRole).toInt()); std::vector<Entry> next;for(int i=0;i<int(entries.size());++i)if(!ids.contains(i))next.push_back(entries[i]);commit(next);});
        button(tr("导入"),[this]{transfer(true);});button(tr("导出"),[this]{transfer(false);});
        connect(kf,&QLineEdit::textChanged,this,[this]{refresh();});connect(df,&QLineEdit::textChanged,this,[this]{refresh();});connect(cats,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});connect(clear,&QPushButton::clicked,this,[this]{kf->clear();df->clear();cats->setCurrentIndex(0);});
        connect(table,&QTableWidget::cellDoubleClicked,this,[this](int r,int){int i=table->item(r,0)->data(Qt::UserRole).toInt(); if(auto c=search())c->setEditText(qs(entries[i].keyword));desc->setText(qs(entries[i].description));});
        table->setContextMenuPolicy(Qt::CustomContextMenu);connect(table,&QTableWidget::customContextMenuRequested,this,[this](const QPoint& pos){QMenu menu;auto action=menu.addAction(tr("编辑收藏"));if(menu.exec(table->viewport()->mapToGlobal(pos))==action)edit();});
        auto f2=new QShortcut(QKeySequence(Qt::Key_F2),table);connect(f2,&QShortcut::activated,this,[this]{edit();});refresh();
        if(!healthy) QTimer::singleShot(0,this,[this]{error(tr("收藏文件无法读取，已禁止覆盖：\n")+path);});
    }
};
// Copy the native control font instead of Qt's differing per-widget defaults.
static void syncShelfFont(QMainWindow* host, QDockWidget* dock) {
    auto reference=host->findChild<QLabel*>("label");
    QWidget* native=reference?static_cast<QWidget*>(reference):host->findChild<QComboBox*>("findComboBox");
    if(!native)return;
    native->ensurePolished();
    QFont font=native->font();font.setWeight(QFont::Normal);font.setBold(false);
    QString family=font.family();family.replace("\\","\\\\");family.replace("'","\\'");
    QString size=font.pointSizeF()>0?QString::number(font.pointSizeF(),'f',2)+"pt":QString::number(QFontInfo(font).pixelSize())+"px";
    QString css=QString("QWidget { font-family: '%1'; font-size: %2; font-weight: normal; } QHeaderView::section { font-weight: normal; }").arg(family,size);
    if(dock->property("searchShelfFontCss").toString()==css)return;
    dock->setProperty("searchShelfFontCss",css);
    dock->setFont(font);
    for(auto widget:dock->findChildren<QWidget*>())widget->setFont(font);
    // Override only font rules; retain the host theme's colors and borders.
    dock->setStyleSheet(css);
    const QString controlCss=QString("font-family: '%1'; font-size: %2; font-weight: normal; padding: 2px 4px;").arg(family,size);
    for(auto widget:dock->findChildren<QWidget*>()) {
        if(qobject_cast<QLineEdit*>(widget)||qobject_cast<QComboBox*>(widget)||qobject_cast<QPushButton*>(widget)) {
            widget->setStyleSheet(controlCss);
            widget->setMinimumHeight(QFontMetrics(font).height()+12);
        }
    }
    if(auto table=dock->findChild<QTableWidget*>()) {
        QFont listFont=font;
        if(font.pointSizeF()>0)listFont.setPointSizeF(qMax(7.0,font.pointSizeF()-1.0));
        else listFont.setPixelSize(qMax(10,QFontInfo(font).pixelSize()-2));
        table->setFont(listFont);
        table->setStyleSheet(QString("QTableWidget { font-size: %1; font-weight: normal; }").arg(listFont.pointSizeF()>0?QString::number(listFont.pointSizeF())+"pt":QString::number(listFont.pixelSize())+"px"));
        table->horizontalHeader()->setFont(font);
        table->horizontalHeader()->setHighlightSections(false);
        table->horizontalHeader()->setStyleSheet(QString("QHeaderView::section { font-family: '%1'; font-size: %2; font-weight: normal; }").arg(family,size));
        for(int column=0;column<table->columnCount();++column)
            if(auto item=table->horizontalHeaderItem(column))item->setFont(font);
        table->verticalHeader()->setDefaultSectionSize(QFontMetrics(font).height()+8);
    }
}
// The host's settings page contains groups that can shrink below the height
// needed by their children. Preserve their natural layout before resizing.
static void protectNativeLayout(QMainWindow* main) {
    auto native=main->centralWidget();if(!native)return;
    for(auto group:native->findChildren<QGroupBox*>()) {
        group->ensurePolished();
        int height=qMax(group->sizeHint().height(),group->minimumSizeHint().height());
        if(!group->layout())for(auto child:group->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))
            height=qMax(height,child->y()+qMax(child->height(),child->sizeHint().height())+8);
        if(height>0)group->setMinimumHeight(height);
    }
    if(native->layout())native->layout()->invalidate();
    int height=qMax(native->sizeHint().height(),native->minimumSizeHint().height());
    if(height>0)native->setMinimumHeight(height);
}
// Anchor the toggle to the native transparency row without adding a new row.
class SearchWindowLayout : public QObject {
    QMainWindow* main;
    QToolButton* toggle;
    QWidget* native;
    bool pending=false;
public:
    SearchWindowLayout(QMainWindow* w,QToolButton* button):QObject(w),main(w),toggle(button),native(w->centralWidget()) {
        for(auto widget:native->findChildren<QWidget*>())widget->installEventFilter(this);
        native->installEventFilter(this);main->installEventFilter(this);
        if(auto tabs=native->findChild<QTabWidget*>("findinfilesTab"))
            connect(tabs,&QTabWidget::currentChanged,this,[this]{update();});
        update();
    }
    void update() {
        // The host may restore its saved window geometry after plugin startup.
        // Apply the collapsed height only after that first visible layout.
        if(main->property("searchShelfStartupCollapsed").toBool()&&main->isVisible()) {
            main->setProperty("searchShelfStartupCollapsed",false);
            main->layout()->activate();
            main->resize(main->width(),main->minimumSizeHint().height());
        }
        auto tabs=native->findChild<QTabWidget*>("findinfilesTab");
        bool supported=!tabs||tabs->currentIndex()==0||tabs->currentIndex()==1;
        toggle->setVisible(supported);if(!supported)return;
        toggle->adjustSize();
        int y=native->height()-toggle->height()-8;
        // Always use the find page as the anchor, even while it is hidden.
        // This keeps exactly the same coordinates on find and replace.
        QWidget* anchor=tabs&&tabs->count()>0?tabs->widget(0):native;
        for(auto label:anchor->findChildren<QLabel*>()) {
            if(label->objectName()=="label_7"||label->text().contains(QString::fromUtf8("透明值"))) {
                y=label->mapTo(native,QPoint(0,0)).y()+(label->height()-toggle->height())/2;break;
            }
        }
        toggle->move(qMax(0,native->width()-toggle->width()-8),qBound(0,y,qMax(0,native->height()-toggle->height())));toggle->raise();
    }
protected:
    bool eventFilter(QObject* object,QEvent* event) override {
        if(event->type()==QEvent::Resize||event->type()==QEvent::LayoutRequest||event->type()==QEvent::Show||event->type()==QEvent::Hide) {
            if(!pending){pending=true;QTimer::singleShot(0,this,[this]{pending=false;update();});}
        }
        return QObject::eventFilter(object,event);
    }
};
static void attach() {
    for(auto w:QApplication::topLevelWidgets()) {
        auto main=qobject_cast<QMainWindow*>(w); if(!main||main->objectName()!="FindWin"||!main->findChild<QComboBox*>("findComboBox"))continue;
        if(main->property("searchShelfAttached").toBool()){if(auto dock=main->findChild<QDockWidget*>("SearchShelfDock"))syncShelfFont(main,dock);continue;}
        main->setProperty("searchShelfAttached",true);
        protectNativeLayout(main);
        // Reserve the native pane's natural height once. Extra window height
        // belongs to the shelf, not to the host's expanding vertical spacers.
        main->centralWidget()->setFixedHeight(main->centralWidget()->minimumHeight());
        auto dock=new QDockWidget(QString::fromUtf8("关键词收藏"),main);dock->setObjectName("SearchShelfDock");dock->setFeatures(QDockWidget::NoDockWidgetFeatures);dock->setWidget(new Shelf(main));main->addDockWidget(Qt::BottomDockWidgetArea,dock);
        auto title=new QWidget(dock);auto titleLayout=new QHBoxLayout(title);titleLayout->setContentsMargins(6,2,6,2);
        titleLayout->addWidget(new QLabel(QString::fromUtf8("关键词收藏"),title));dock->setTitleBarWidget(title);
        auto native=main->centralWidget();
        auto collapse=new QToolButton(native);collapse->setObjectName("SearchShelfCollapse");collapse->setCheckable(true);collapse->setChecked(true);collapse->setArrowType(Qt::UpArrow);collapse->setToolTip(QString::fromUtf8("收起或展开关键词收藏"));
        collapse->setFont(main->findChild<QLabel*>("label")?main->findChild<QLabel*>("label")->font():main->font());collapse->setMinimumHeight(QFontMetrics(collapse->font()).height()+10);collapse->show();
        new SearchWindowLayout(main,collapse);
        main->setMaximumHeight(QWIDGETSIZE_MAX);main->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        if(main->layout())main->layout()->setSizeConstraint(QLayout::SetMinimumSize);
        if(main->statusBar())main->statusBar()->setSizeGripEnabled(true);
        if(main->windowFlags().testFlag(Qt::MSWindowsFixedSizeDialogHint)) {
            bool visible=main->isVisible();main->setWindowFlag(Qt::MSWindowsFixedSizeDialogHint,false);if(visible)main->show();
        }
        // Changing Qt's size limits alone does not restore a resize frame that
        // the host removed when it originally created a fixed-size dialog.
        HWND window=reinterpret_cast<HWND>(main->winId());
        SetWindowLongPtrW(window,GWL_STYLE,GetWindowLongPtrW(window,GWL_STYLE)|WS_THICKFRAME|WS_MAXIMIZEBOX);
        SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
        main->setStyleSheet(main->styleSheet()+"\nQMainWindow#FindWin::separator { height: 0px; width: 0px; background: transparent; }");
        syncShelfFont(main,dock);
        const QString statePath=shelfStatePath();
        const bool initiallyExpanded=loadShelfExpanded(statePath);
        QObject::connect(collapse,&QToolButton::toggled,dock,[main,dock,collapse,statePath](bool expanded){
            const int windowHeight=main->height();
            collapse->setArrowType(expanded?Qt::UpArrow:Qt::DownArrow);
            if(!expanded){
                int contentHeight=dock->height();dock->setProperty("expandedContentHeight",contentHeight);
                dock->hide();main->layout()->activate();
                main->resize(main->width(),qMax(main->minimumSizeHint().height(),windowHeight-contentHeight));
            }else{
                dock->show();main->layout()->activate();
                main->resize(main->width(),windowHeight+qMax(160,dock->property("expandedContentHeight").toInt()));
            }
            if(!saveShelfExpanded(statePath,expanded))
                QMessageBox::warning(main,QString::fromUtf8("搜索收藏"),QString::fromUtf8("无法保存展开状态：\n")+statePath);
        });
        main->resize(qMax(main->width(),860),main->height()+300);
        if(!initiallyExpanded) {
            QSignalBlocker blocker(collapse);collapse->setChecked(false);collapse->setArrowType(Qt::DownArrow);
            dock->hide();main->layout()->activate();
            main->resize(main->width(),main->minimumSizeHint().height());
            main->setProperty("searchShelfStartupCollapsed",true);
            QTimer::singleShot(0,main,[main]{
                if(main->isVisible()&&main->property("searchShelfStartupCollapsed").toBool()) {
                    main->setProperty("searchShelfStartupCollapsed",false);main->layout()->activate();
                    main->resize(main->width(),main->minimumSizeHint().height());
                }
            });
        }
        if(main->screen()){auto available=main->screen()->availableGeometry();auto pos=main->pos();main->move(qBound(available.left(),pos.x(),qMax(available.left(),available.right()-main->width()-16)),qBound(available.top(),pos.y(),qMax(available.top(),available.bottom()-main->height()-48)));}
    }
}
extern "C" __declspec(dllexport) bool NDD_PROC_IDENTIFY(NDD_PROC_DATA* p) {
    if(!p)return false;p->m_strPlugName=QString::fromUtf8("搜索关键词收藏");p->m_strComment=QString::fromUtf8("搜索收藏、分类、筛选与导入导出");p->m_version="1.0.0";p->m_auther="SearchShelf";p->m_menuType=0;return true;
}
extern "C" __declspec(dllexport) int NDD_PROC_MAIN(QWidget* parent,const QString&,std::function<QsciScintilla*(QWidget*)>,std::function<bool(QWidget*,int,void*)>,NDD_PROC_DATA* p) {
    static QTimer* timer=nullptr;if(!timer){timer=new QTimer(qApp);QObject::connect(timer,&QTimer::timeout,qApp,attach);timer->start(300);}
    if(p&&p->m_pAction)QObject::connect(p->m_pAction,&QAction::triggered,parent,[]{attach();for(auto w:QApplication::topLevelWidgets())if(auto dock=w->findChild<QDockWidget*>("SearchShelfDock")){dock->show();w->show();w->raise();}});
    attach();return 0;
}
