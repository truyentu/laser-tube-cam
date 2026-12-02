#include <ui/MainWindow.h>
#include <ui/DocumentController.h>
#include <ui/RibbonToolbar.h>
#include <ui/dialogs/BasicCraftDialogs.h>
#include <ui/dialogs/GraphicProcessDialogs.h>
#include <compensation/CamCraftGeometry.h>
#include <io/ProjectFile.h>
#include <QApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QMenu>
#include <QToolButton>
#include <gtest/gtest.h>
using namespace ltc;
namespace {
ContourRef processHole(DocumentController &c) {
    PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=s.profile.height=80;s.profile.wallThickness=2;s.profile.length=200;
    s.holes={{HoleSpec::Rect,100,0,0,20,30,true}};QString error;
    EXPECT_TRUE(c.createStandardPart(s,&error))<<error.toStdString();EXPECT_TRUE(c.compileCamPaths(c.layerWorkspace().partId,&error))<<error.toStdString();
    const auto project=c.captureProject();
    const auto it=std::find_if(project.project.parts[0].contours.begin(),project.project.parts[0].contours.end(),[](const auto &v){return v.kind==ContourKind::Hole;});
    if(it==project.project.parts[0].contours.end())return {};
    c.selectFeature(std::stoi(it->ref.localId));return it->ref;
}
}
TEST(CraftProcessWave2AUi, CompensationControlsStageCancelCommitAndHistory) {
    DocumentController c;ASSERT_TRUE(c.createCircle(80,200,2));c.selectAllFeatures();const auto initial=c.doc().library[0].craft;
    {
        BasicCraftDialog d(c,CraftOperation::Compensation,nullptr);d.show();QApplication::processEvents();ASSERT_EQ(d.size(),QSize(620,444));
        auto *corner=d.findChild<QComboBox*>("craftCorner");auto *extended=d.findChild<QCheckBox*>("craftExtended");auto *mode=d.findChild<QComboBox*>("craftExtendedMode");
        ASSERT_NE(corner,nullptr);ASSERT_NE(extended,nullptr);ASSERT_NE(mode,nullptr);EXPECT_FALSE(mode->isEnabled());
        corner->setCurrentIndex(1);extended->setChecked(true);EXPECT_TRUE(mode->isEnabled());mode->setCurrentIndex(1);
        d.findChild<QPushButton*>("craftCancel")->click();EXPECT_EQ(c.doc().library[0].craft,initial);
    }
    BasicCraftDialog d(c,CraftOperation::Compensation,nullptr);
    d.findChild<QComboBox*>("craftCorner")->setCurrentIndex(1);d.findChild<QCheckBox*>("craftExtended")->setChecked(true);d.findChild<QComboBox*>("craftExtendedMode")->setCurrentIndex(1);
    d.findChild<QPushButton*>("craftApply")->click();ASSERT_EQ(d.result(),QDialog::Accepted);
    const auto committed=c.doc().library[0].craft;EXPECT_NE(committed,initial);QString error;
    ASSERT_TRUE(c.undo(&error))<<error.toStdString();EXPECT_EQ(c.doc().library[0].craft,initial);
    ASSERT_TRUE(c.redo(&error))<<error.toStdString();EXPECT_EQ(c.doc().library[0].craft,committed);
}
TEST(CraftProcessWave2AUi, SelectiveClearMoveAndExplicitWindingHaveAtomicNoOps) {
    DocumentController c;const auto ref=processHole(c);ASSERT_FALSE(ref.localId.empty());
    auto comp=c.beginCraft(CraftOperation::Compensation);comp.request.all=false;comp.request.cutoff=false;
    CompensationIntent offset;offset.distance=2;offset.corner=CompensationCorner::Round;comp.request.settings=offset;c.commitCraft(comp);
    c.placeContourStart(ref,.125);
    auto lead=c.beginCraft(CraftOperation::Lead);lead.request.all=false;lead.request.cutoff=false;
    auto &l=std::get<LeadIntent>(lead.request.settings);l.in.length=l.out.length=4;c.commitCraft(lead);
    c.placeContourMicrojoint(ref,{.65,2,false});c.moveCraft({3,5});
    const auto committed=c.doc().library[0].craft;ASSERT_TRUE(committed.contours.at(ref.localId).compensation);
    EXPECT_EQ(c.clearCraft(CraftClearKind::Compensation).changed,1u);
    const auto cleared=c.doc().library[0].craft.contours.at(ref.localId);EXPECT_FALSE(cleared.compensation);EXPECT_TRUE(cleared.lead&&cleared.microjoint&&cleared.move);
    const auto revision=c.layerProject().contentRevision;EXPECT_EQ(c.clearCraft(CraftClearKind::Compensation).changed,0u);EXPECT_EQ(c.layerProject().contentRevision,revision);
    QString error;ASSERT_TRUE(c.undo(&error))<<error.toStdString();EXPECT_EQ(c.doc().library[0].craft,committed);
    ASSERT_TRUE(c.redo(&error))<<error.toStdString();EXPECT_FALSE(c.doc().library[0].craft.contours.at(ref.localId).compensation);
    c.selectFeature(std::stoi(ref.localId));c.clearCraft(CraftClearKind::LeadIn);
    ASSERT_TRUE(c.doc().library[0].craft.contours.at(ref.localId).lead);EXPECT_EQ(c.doc().library[0].craft.contours.at(ref.localId).lead->in.type,LeadType::None);
    EXPECT_EQ(c.doc().library[0].craft.contours.at(ref.localId).lead->out.length,4);
    c.reverseCraft(WindingTarget::Clockwise);const auto windingRevision=c.layerProject().contentRevision;
    EXPECT_EQ(c.reverseCraft(WindingTarget::Clockwise).changed,0u);EXPECT_EQ(c.layerProject().contentRevision,windingRevision);
    const auto before=c.captureProject();EXPECT_THROW(c.moveCraft({1000,0}),LayerError);EXPECT_EQ(c.captureProject().project,before.project);
    c.clearCraft(CraftClearKind::All);EXPECT_FALSE(c.doc().library[0].craft.contours.contains(ref.localId));
    c.clearSelection();const auto cleanRevision=c.layerProject().contentRevision;EXPECT_EQ(c.clearCraft(CraftClearKind::All).changed,0u);EXPECT_EQ(c.layerProject().contentRevision,cleanRevision);
}
TEST(CraftProcessWave2AUi, CompactDialogsCancelPreservesDocumentAndHistory) {
    DocumentController c; QString error;
    ASSERT_TRUE(c.createCircle(100, 200, 2, &error)); c.selectAllFeatures();
    const auto before = c.captureSnapshot();
    const auto bytes = io::encodeProject(c.captureProject());
    MoveGraphicDialog move(c, nullptr);
    OvercutGapDialog closure(c, nullptr);
    LeadOutsidePlateDialog outside(c, nullptr);
    CheckLeadDialog check(c, nullptr);
    move.findChild<QLineEdit*>("moveYEdit")->setText("7");
    closure.findChild<QLineEdit*>("closureLength")->setText("9");
    outside.findChild<QLineEdit*>("outsidePlateIn")->setText("8");
    for (auto *dialog : {static_cast<QDialog*>(&move), static_cast<QDialog*>(&closure),
                         static_cast<QDialog*>(&outside), static_cast<QDialog*>(&check)}) {
        dialog->show(); QApplication::processEvents();
        auto *cancel = dialog->findChild<QPushButton*>("processCancel");
        ASSERT_NE(cancel, nullptr) << dialog->objectName().toStdString();
        EXPECT_TRUE(cancel->isVisible()); cancel->click();
        EXPECT_FALSE(dialog->isVisible()); EXPECT_EQ(dialog->result(), QDialog::Rejected);
        EXPECT_EQ(io::encodeProject(c.captureProject()), bytes);
        EXPECT_EQ(c.layerProject(), before.document.layerProject);
    }
    ASSERT_TRUE(c.undo());
    EXPECT_TRUE(c.doc().library.empty()); // Cancel did not insert a dummy history entry.
}

TEST(CraftProcessWave2AUi, RibbonMenusUseDefaultActionAndMoveDialogResets) {
    MainWindow window;window.resize(1366,768);window.show();QApplication::processEvents();
    auto *c=window.findChild<DocumentController*>();auto *r=window.findChild<RibbonToolbar*>();const auto ref=processHole(*c);ASSERT_FALSE(ref.localId.empty());
    for(const auto &id:{"tool-overcut","tool-lead","tool-reverse","tool-clear","tool-edit"})EXPECT_TRUE(r->action(id)->isEnabled());
    for(const auto &id:{"tool-overcut","tool-lead","tool-reverse","tool-clear"}) {
        auto *button=window.findChild<QToolButton*>(id);ASSERT_NE(button,nullptr);ASSERT_NE(button->defaultAction(),nullptr);ASSERT_NE(button->defaultAction()->menu(),nullptr);
    }
    ASSERT_TRUE(r->action("tool-lead")->property("directProcess").toBool());ASSERT_TRUE(r->action("tool-reverse")->property("directProcess").toBool());
    MoveGraphicDialog first(*c,&window);ASSERT_EQ(first.size(),QSize(380,230));first.findChild<QLineEdit*>("moveXEdit")->setText("3");first.findChild<QLineEdit*>("moveYEdit")->setText("5");first.findChild<QPushButton*>("processApply")->click();ASSERT_EQ(first.result(),QDialog::Accepted);
    MoveGraphicDialog again(*c,&window);EXPECT_EQ(again.findChild<QLineEdit*>("moveXEdit")->text(),"0");EXPECT_EQ(again.findChild<QLineEdit*>("moveYEdit")->text(),"0");again.reject();
    c->selectAllFeatures();MoveGraphicDialog mixed(*c,&window);EXPECT_FALSE(mixed.findChild<QLineEdit*>("moveXEdit")->isEnabled());mixed.reject();
    c->setLayerResultContext("other");QApplication::processEvents();for(const auto &id:{"tool-overcut","tool-lead","tool-reverse","tool-clear","tool-edit"})EXPECT_FALSE(r->action(id)->isEnabled());
}

TEST(CraftProcessWave2AUi, MoveAllowsAxialShiftForMultipleHolesButLocksMixedCutoffs) {
    DocumentController c; ASSERT_FALSE(processHole(c).localId.empty());
    c.clearSelection();
    for (const auto &feature : c.doc().features.features)
        if (!feature.isEndCut()) c.toggleFeature(feature.id);
    ASSERT_GT(c.layerWorkspace().selected.size(), 1u);
    MoveGraphicDialog holes(c, nullptr);
    EXPECT_TRUE(holes.findChild<QLineEdit*>("moveXEdit")->isEnabled());
    holes.reject();
    c.selectAllFeatures(); MoveGraphicDialog mixed(c, nullptr);
    EXPECT_FALSE(mixed.findChild<QLineEdit*>("moveXEdit")->isEnabled());
    mixed.reject();
}
