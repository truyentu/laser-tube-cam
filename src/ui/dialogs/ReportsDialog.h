#pragma once

#include <core/report_snapshot.h>
#include <core/system_config.h>
#include <QDialog>
#include <QPointer>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPrinter;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QShowEvent;

namespace ltc {

class DocumentController;

// Supports both detached read-only RP-R01-P1 snapshots AND live CF-03 Quotation/Template/Export workflows.
class ReportsDialog final : public QDialog {
    Q_OBJECT
public:
    explicit ReportsDialog(ReportSnapshot snapshot, QWidget *owner = nullptr);
    explicit ReportsDialog(DocumentController &controller, QWidget *owner = nullptr);

    void showScopeNotice(const QString &action);
    void scrollToSection(const QString &section, bool right = false);

    // Live CF-03 programmatic entry points for deterministic E2E & UI verification
    void refreshFromController();
    ReportUserTemplate activeTemplate() const;
    bool isBuiltInTemplateSelected() const { return activeUserTemplateIdx_ < 0; }
    bool selectBuiltInTemplate(bool detailed);
    bool selectUserTemplateByName(const QString &name);
    bool saveAsNewTemplate(const QString &name, QString *error = nullptr);
    bool saveCurrentUserTemplate(QString *error = nullptr);
    bool deleteSelectedUserTemplate(QString *error = nullptr);
    void setReportEditViewMode(bool editView);
    bool isReportEditViewMode() const { return editViewMode_; }

    bool exportTemplateToPath(const QString &filePath, QString *error = nullptr) const;
    bool importTemplateFromPath(const QString &filePath, QString *error = nullptr);
    bool exportExcelToPath(const QString &filePath, QString *error = nullptr);
    bool exportPdfToPath(const QString &filePath, QString *error = nullptr);
    bool renderToPrinter(QPrinter &printer, QString *error = nullptr);

protected:
    void resizeEvent(QResizeEvent *) override;
    void showEvent(QShowEvent *) override;

private:
    void initShell(QWidget *owner);
    void buildInspectorPanel();
    void syncUserTemplateList();
    void loadTemplateIntoInspector(const ReportUserTemplate &t);
    void pullInspectorIntoWorkingTemplate();
    void arrange();
    void render();

    DocumentController *controller_ = nullptr;
    ReportSnapshot snapshot_;
    bool detailed_ = false;
    int activeUserTemplateIdx_ = -1;
    bool editViewMode_ = false;
    bool syncingInspector_ = false;
    ReportUserTemplate workingTemplate_;

    QWidget *sidebar_ = nullptr;
    QWidget *toolbar_ = nullptr;
    QWidget *inspectorPanel_ = nullptr;
    QLabel *title_ = nullptr;
    QLabel *scope_ = nullptr;
    QLabel *templateLabel_ = nullptr;
    QLabel *previewTab_ = nullptr;
    QPushButton *reportViewTabBtn_ = nullptr;
    QPushButton *printPreviewTabBtn_ = nullptr;
    QLabel *status_ = nullptr;

    QPushButton *close_ = nullptr;
    QPushButton *importBtn_ = nullptr;
    QPushButton *exportTemplateBtn_ = nullptr;
    QPushButton *simple_ = nullptr;
    QPushButton *detailedButton_ = nullptr;
    QListWidget *userTemplateList_ = nullptr;
    QPushButton *deleteUserTemplateBtn_ = nullptr;
    QPushButton *quoteBtn_ = nullptr;
    QPushButton *saveBtn_ = nullptr;
    QPushButton *saveAsBtn_ = nullptr;
    QPushButton *excelBtn_ = nullptr;
    QPushButton *pdfBtn_ = nullptr;
    QPushButton *printBtn_ = nullptr;

    // Inspector controls (Report view on User templates)
    QLineEdit *inspTitleEdit_ = nullptr;
    QLineEdit *inspRemarkEdit_ = nullptr;
    QCheckBox *modPartInfo_ = nullptr;
    QCheckBox *modTubeInfo_ = nullptr;
    QCheckBox *modNestSummary_ = nullptr;
    QCheckBox *modNestList_ = nullptr;
    QCheckBox *secNumber_ = nullptr;
    QCheckBox *secThumb_ = nullptr;
    QCheckBox *secName_ = nullptr;
    QCheckBox *secPartType_ = nullptr;
    QCheckBox *secTotalCount_ = nullptr;
    QCheckBox *colNumber_ = nullptr;
    QCheckBox *colPartName_ = nullptr;
    QCheckBox *colCount_ = nullptr;
    QCheckBox *colPartLength_ = nullptr;
    QCheckBox *colContourCount_ = nullptr;
    QCheckBox *colCuttingLength_ = nullptr;
    QCheckBox *colPrice_ = nullptr;
    QCheckBox *colThumb_ = nullptr;

    QScrollArea *preview_ = nullptr;
    QPointer<QDialog> notice_;
};

} // namespace ltc
