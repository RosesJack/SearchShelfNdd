#include "../src/SearchShelf.cpp"
#include <iostream>
static void check(bool condition,const char* message) { std::cerr<<"CHECK "<<message<<std::endl; if(!condition) {std::cerr<<message<<std::endl;exit(1);} }
int main(int argc,char**argv) {
 QApplication app(argc,argv); QLibrary plugin(QCoreApplication::applicationDirPath()+"/SearchShelfNdd.dll");check(plugin.load(),"DLL load");auto identify=reinterpret_cast<bool(*)(NDD_PROC_DATA*)>(plugin.resolve("NDD_PROC_IDENTIFY"));check(identify&&plugin.resolve("NDD_PROC_MAIN"),"plugin exports");NDD_PROC_DATA info;check(identify(&info)&&!info.m_strPlugName.isEmpty(),"identify"); QTemporaryDir temp; check(temp.isValid(),"temp");
 config=(temp.path()+"/收藏.ini").toStdWString();
 auto uiState=temp.path()+"/ui.ini";
 check(loadShelfExpanded(uiState),"default expanded state");
 check(saveShelfExpanded(uiState,false)&&!loadShelfExpanded(uiState),"persist collapsed state");
 check(saveShelfExpanded(uiState,true)&&loadShelfExpanded(uiState),"persist expanded state");
 std::vector<Entry> original{{L"中文 \\d+\n",L"description\t",L"分类",L"legacy"}};
 check(save(config,original),"save");std::vector<Entry> result;check(load(config,result)&&result.size()==1&&result[0].keyword==original[0].keyword&&result[0].category==L"分类", "roundtrip");
 check(!decode(L"v:bad\\x",result[0].keyword),"invalid escape");
 check(!save((temp.path()+"/missing/file.ini").toStdWString(),original),"failed write");check(load(config,result)&&result[0].keyword==original[0].keyword,"preserve");
 auto v1=(temp.path()+"/v1.ini").toStdWString();check(save(v1,original),"v1 setup");WritePrivateProfileStringW(L"SearchShelf",L"version",L"1",v1.c_str());check(load(v1,result),"v1 load");config=v1;check(save(v1,result)&&QFile::exists(qs(v1)+".v1.bak"),"v1 backup");
 QMainWindow host; host.setObjectName("FindWin");auto center=new QWidget;auto native=new QVBoxLayout(center);auto search=new QComboBox;search->setObjectName("findComboBox");search->setEditable(true);native->addWidget(search);host.setCentralWidget(center);host.show();app.processEvents();
 attach(); auto dock=host.findChild<QDockWidget*>("SearchShelfDock");check(dock,"attached");auto shelf=static_cast<Shelf*>(dock->widget());attach();check(host.findChildren<QDockWidget*>("SearchShelfDock").size()==1,"no duplicate");
 auto table=shelf->findChild<QTableWidget*>();auto fields=shelf->findChildren<QLineEdit*>();check(fields.size()==3,"fields");
 // Repeated toggles must preserve the native pane and window size, including
 // after the user changes the overall window height.
 app.processEvents();auto toggle=host.findChild<QToolButton*>("SearchShelfCollapse");check(toggle,"toggle");toggle->setChecked(true);app.processEvents();
 auto verifyCycles=[&]{const QRect pane=center->geometry();const QPoint input=search->mapTo(&host,QPoint());const QSize size=host.size();
     for(int i=0;i<20;++i){toggle->setChecked(false);app.processEvents();check(search->mapTo(&host,QPoint())==input&&center->geometry()==pane,"collapse preserves native geometry");toggle->setChecked(true);app.processEvents();check(search->mapTo(&host,QPoint())==input&&center->geometry()==pane,"expand preserves native geometry");check(host.size()==size,"no cumulative window growth");}};
 verifyCycles();host.resize(host.width(),host.height()+100);app.processEvents();verifyCycles();
 auto click=[&](QString name){for(auto b:shelf->findChildren<QPushButton*>())if(b->text()==name){b->click();return;}check(false,"button missing");};
 search->setEditText(QString::fromUtf8("测试\\d+"));fields[2]->setText(QString::fromUtf8("中文描述"));click(QString::fromUtf8("保存"));check(table->rowCount()==1,"save UI");
 search->setEditText("second");click(QString::fromUtf8("保存"));check(table->rowCount()==2,"save second");
 fields[0]->setText(QString::fromUtf8("测试"));check(table->rowCount()==1,"filter");
 search->setEditText("unchanged");table->selectRow(0);check(search->currentText()=="unchanged","single click preserves search");
 QMetaObject::invokeMethod(table,"cellDoubleClicked",Q_ARG(int,0),Q_ARG(int,0));check(search->currentText()==QString::fromUtf8("测试\\d+"),"double click fills");
 fields[1]->setText("missing");check(table->rowCount()==0,"filter intersection");click(QString::fromUtf8("清除筛选"));check(table->rowCount()==2,"clear");
  table->selectRow(0);
 QTimer::singleShot(0,[&]{auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());check(dlg,"edit modal");auto inputs=dlg->findChildren<QLineEdit*>();check(inputs.size()>=2,"edit fields");inputs[0]->setText("renamed");auto combo=dlg->findChild<QComboBox*>();combo->setCurrentText(QString::fromUtf8("测试分类"));dlg->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Save)->click();});click(QString::fromUtf8("编辑"));check(table->item(0,0)->text()=="renamed"&&table->item(0,2)->text()==QString::fromUtf8("测试分类"),"edit persists");
 check(table!=nullptr,"before select all");table->selectAll();check(true,"after select all");QTimer::singleShot(0,[&]{auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());check(box,"delete modal");box->button(QMessageBox::Yes)->click();});check(true,"before delete click");click(QString::fromUtf8("删除"));check(table->rowCount()==0,"batch delete");
 auto saved=QCoreApplication::applicationDirPath()+"/plugin/config/SearchShelf.ini";check(load(saved.toStdWString(),result)&&result.empty(),"UI persistence");
 toggle->setChecked(false);app.processEvents();check(!loadShelfExpanded(shelfStatePath()),"toggle saves state immediately");
 QMainWindow reopened;reopened.setObjectName("FindWin");auto page=new QWidget;auto layout=new QVBoxLayout(page);auto input=new QComboBox;input->setObjectName("findComboBox");input->setEditable(true);layout->addWidget(input);reopened.setCentralWidget(page);attach();
 auto restored=reopened.findChild<QToolButton*>("SearchShelfCollapse");check(restored&&!restored->isChecked()&&reopened.findChild<QDockWidget*>("SearchShelfDock")->isHidden(),"new window restores collapsed state");
 // Simulate the host restoring an expanded-size window after plugin init.
 reopened.resize(reopened.width(),reopened.height()+400);reopened.show();app.processEvents();app.processEvents();
 check(reopened.height()==reopened.minimumSizeHint().height(),"startup collapsed state removes saved empty height");
 QFile::remove(saved);QFile::remove(shelfStatePath());
 std::cout<<"PASS: config roundtrip, validation, failed write preservation, attach, save, literal filters, selection, fill, persistence"<<std::endl;
}
