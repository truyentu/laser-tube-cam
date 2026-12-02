#include "ManualMergeDiagnostics.h"
#include "MainWindow.h"
#include "ViewTools.h"
#include <QApplication>
#include <QCheckBox>
#include <QCryptographicHash>
#include <QContextMenuEvent>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QLineEdit>
#include <QMenu>
#include <QRadioButton>
#include <QSaveFile>
#include <QTimer>
#include <io/ProjectFile.h>
#include <io/QtAtomicFileStore.h>
#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <exception>
#pragma comment(lib,"dbghelp.lib")
#endif

namespace ltc {
#ifdef _WIN32
namespace {
char traceFile[4096]{};
void crashStack(const char* reason) {
    FILE* file=nullptr;fopen_s(&file,traceFile,"a");if(!file)return;
    std::fprintf(file,"%s\n",reason);
    void* frames[64]{};const auto count=CaptureStackBackTrace(0,64,frames,nullptr);
    const auto process=GetCurrentProcess();SymSetOptions(SYMOPT_LOAD_LINES|SYMOPT_UNDNAME);
    SymInitialize(process,nullptr,TRUE);
    for(USHORT n=0;n<count;++n) {
        alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO)+1024]{};
        auto* symbol=reinterpret_cast<SYMBOL_INFO*>(buffer);symbol->SizeOfStruct=sizeof(SYMBOL_INFO);symbol->MaxNameLen=1023;
        DWORD64 displacement=0;const auto address=reinterpret_cast<DWORD64>(frames[n]);
        std::fprintf(file,"%p %s",frames[n],SymFromAddr(process,address,&displacement,symbol)?symbol->Name:"unknown");
        IMAGEHLP_LINE64 line{};line.SizeOfStruct=sizeof(line);DWORD lineDisplacement=0;
        if(SymGetLineFromAddr64(process,address,&lineDisplacement,&line))std::fprintf(file," %s:%lu",line.FileName,line.LineNumber);
        std::fprintf(file,"\n");
    }
    std::fflush(file);std::fclose(file);
}
}
#endif
void installManualMergeCrashTrace() {
#ifdef _WIN32
    if(qEnvironmentVariableIntValue("LTC_UI_MM_CRASH_TRACE")!=1)return;
    const auto root=QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath()+"/";
    const auto out=QFileInfo(qEnvironmentVariable("LTC_UI_CAPTURE_DIR")).canonicalFilePath()+"/";
    if(root=="/"||!out.startsWith(root,Qt::CaseInsensitive))return;
    const auto path=QFile::encodeName(out+"crash-stack.log");strncpy_s(traceFile,path.constData(),_TRUNCATE);
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    std::signal(SIGABRT,[](int){crashStack("SIGABRT");});
    std::set_terminate([]{
        if(auto exception=std::current_exception())try{std::rethrow_exception(exception);}
            catch(const std::exception& error){crashStack(error.what());}catch(...){crashStack("non-std exception");}
        else crashStack("terminate without current exception");
        std::abort();
    });
#endif
}
namespace {
void record(QMainWindow& window,const QString& out) {
    auto* c=window.findChild<DocumentController*>();auto* v=window.findChild<TubeViewerWidget*>();
    const auto bytes=QByteArray::fromStdString(io::encodeProject(c->captureProject()));
    QJsonObject data{{"executable",QApplication::applicationFilePath()}, {"pid",static_cast<int>(QApplication::applicationPid())},
      {"state",qEnvironmentVariable("LTC_UI_REVIEW_STATE")},{"seed",window.property("manualMergeDiagnosticSeed").toJsonObject()},
      {"generation",static_cast<qint64>(c->layerProject().generation)},{"revision",static_cast<qint64>(c->layerProject().contentRevision)},
      {"projectSha256",QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())},
      {"dirty",c->isDirty()},{"mode",window.property("manualMergeActive").toBool()},
      {"range",QJsonArray::fromStringList(v->property("mergePlacementSelection").toStringList())},
      {"contourSelection",QJsonArray::fromStringList(v->property("resultReviewSelection").toStringList())},
      {"view",v->viewToolDiagnostics()}};
    if(auto* label=window.findChild<QLabel*>("manualMergeStatus"))data["banner"]=label->text();
    auto* ribbon=window.findChild<RibbonToolbar*>();
    data["entryEnabled"]=ribbon->action("merge-manual")->isEnabled();
    for(const auto& pair:{std::make_pair("commitEnabled","manualMergeCommit"),std::make_pair("undoEnabled","manualMergeUndo"),std::make_pair("redoEnabled","manualMergeRedo")})
        if(auto* action=window.findChild<QAction*>(pair.second))data[pair.first]=action->isEnabled();
    int groups=0;for(const auto& result:c->layerProject().results)groups+=static_cast<int>(result.mergeGroups.size());
    const auto inventory=inspectView(*c);data["mergeGroups"]=groups;
    data["pseudoRefs"]=inventory.available()?static_cast<int>(queryViewSelection(inventory,ViewFilter{{},true}).size()):0;
    if(auto* error=window.findChild<QLabel*>("exportError"))data["exportError"]=error->text();
    if(auto* error=window.findChild<QLabel*>("manualMergeExportWarning");error&&!error->isHidden())data["exportError"]=error->text();
    QSaveFile file(QDir(out).filePath("manual-merge.json"));if(file.open(QIODevice::WriteOnly)){file.write(QJsonDocument(data).toJson());file.commit();}
}
}
bool prepareManualMergeDiagnostic(QMainWindow& window) {
    const auto requested=qEnvironmentVariable("LTC_UI_REVIEW_STATE");if(!requested.startsWith("mm-"))return false;
    const auto state=requested.mid(3);const auto desktop=qEnvironmentVariable("LTC_UI_MM_DESKTOP_DIR");
    const auto out=desktop.isEmpty()?qEnvironmentVariable("LTC_UI_CAPTURE_DIR"):desktop;
    auto* c=window.findChild<DocumentController*>();auto* r=window.findChild<RibbonToolbar*>();auto* v=window.findChild<TubeViewerWidget*>();
    QJsonObject seed{{"fixture","Actual Circle D100/t2/L100, three repeated occurrences, stock6000/gap2"},
      {"route","Normal Manual Merge entry, occurrence chips, context Merge action; real producer"},{"nativeParity","NOT_CLAIMED"}};
    try {
        const auto root=QFileInfo(QDir::current().filePath("debug_output")).canonicalFilePath()+"/";
        const auto destination=QFileInfo(out).canonicalFilePath()+"/";
        if(root=="/"||!destination.startsWith(root,Qt::CaseInsensitive)||!QDir(out).exists())throw LayerError("Invalid diagnostic directory");
        QString error;if(!c->createCircle(100,100,2,&error))throw LayerError(error.toStdString());
        const auto part=c->layerWorkspace().partId;c->setPartDemand(part,3);
        if(!c->createManualStock(part,6000,2,0,&error))throw LayerError(error.toStdString());
        const auto result=c->layerProject().results.back().id;
        if(state!="empty-result")for(int n=0;n<3;++n)if(!c->placeManualResult(result,part,&error))throw LayerError(error.toStdString());
        c->setLayerResultContext(result);
        if(state=="part-context")c->setLayerPartContext();
        if(state=="locked")c->setResultLocked(result,true);
        if(state=="stale")c->setPartDemand(part,4);
        if(state=="invalid-range") {
            // Accepted real source with unsupported oblique end, not a fake candidate.
            c->docMutable().features.features.front().boundary3D.points.front().x+=1;
            seed["invalidFixture"]="One actual end point is off its axial cutoff plane";
        }
        if(!desktop.isEmpty()) {
            io::QtAtomicFileStore store;const auto path=QDir(out).filePath("editable-fixture.ltcp");
            if(QFileInfo::exists(path)||!c->saveProject(path,store,&error))throw LayerError("Cannot save owned fixture");
            seed["editableFixture"]=path;
        }
        seed["success"]=true;window.setProperty("manualMergeDiagnosticSeed",seed);
        QTimer::singleShot(120,&window,[&window,c,r,v,state,out,result] {
            v->setViewPreset("full");
            if(state!="part-context"&&state!="empty-result") {
                const auto& items=c->layerProject().results.back().placementItems;
                if(items.size()>=3)v->resultContourClicked(QString::fromStdString(result),QString::fromStdString(items[2].id+"/1"));
            }
            const auto pick=[&](int n){if(auto* b=window.findChild<QPushButton*>(QString("placement-%1").arg(n)))b->click();};
            const auto context=[&]{QContextMenuEvent e(QContextMenuEvent::Mouse,{490,196},v->mapToGlobal(QPoint(490,196)));QApplication::sendEvent(v,&e);};
            if(QStringList{"merge-menu","locked","stale","empty-result","part-context"}.contains(state)) {
                if(auto* b=r->findChild<QToolButton*>("tool-merge"))b->menu()->popup(b->mapToGlobal(QPoint(0,b->height())));
            } else if(state!="workspace") {
                r->action("merge-manual")->trigger();
                if(state!="mode-empty"&&state!="cancel")pick(1);
                if(state!="mode-empty"&&state!="first-selected"&&state!="cancel")pick(2);
                if(state=="context-menu")context();
                if(state=="cancel")window.findChild<QPushButton*>("manualMergeExit")->click();
                if(state=="late-token") {c->setPartDemand(c->layerWorkspace().partId,4);window.findChild<QAction*>("manualMergeCommit")->trigger();}
                if(QStringList{"merged","pseudo-selected","advanced-pseudo","already-merged","undo","redo","export-blocked"}.contains(state)) {
                    context();auto* menu=window.findChild<QMenu*>("manualMergeContextMenu");
                    if(auto* action=menu->findChild<QAction*>("manualMergeCommitMenu"))action->trigger();menu->close();
                    if(state=="pseudo-selected")r->action("select-pseudo")->trigger();
                    if(state=="advanced-pseudo") {
                        r->action("select-advanced")->trigger();
                        if(auto* dialog=window.findChild<QDialog*>("viewAdvancedDialog")) {
                            dialog->findChild<QCheckBox*>("type-1")->setChecked(true);
                            dialog->findChild<QRadioButton*>("range-3")->setChecked(true);
                        }
                    }
                    if(state=="already-merged"){r->action("merge-manual")->trigger();pick(1);pick(2);}
                    if(state=="undo"||state=="redo")window.findChild<QAction*>("manualMergeUndo")->trigger();
                    if(state=="redo")window.findChild<QAction*>("manualMergeRedo")->trigger();
                    if(state=="export-blocked") {
                        window.findChild<QPushButton*>("contextExportCurrent")->click();
                    }
                }
            }
            record(window,out);
        });
        if(!desktop.isEmpty()) {auto* timer=new QTimer(&window);timer->setInterval(500);QObject::connect(timer,&QTimer::timeout,&window,[&window,out]{record(window,out);});timer->start();}
    }catch(const std::exception& e){seed["success"]=false;seed["error"]=QString::fromUtf8(e.what());window.setProperty("manualMergeDiagnosticSeed",seed);record(window,out);}
    return true;
}
}
