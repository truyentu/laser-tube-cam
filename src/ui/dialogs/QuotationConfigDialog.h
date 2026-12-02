#pragma once

#include <QDialog>
#include <QFrame>
#include <core/system_config.h>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTabWidget;

namespace ltc {

class DocumentController;

class InlineCalculatorPopup final : public QFrame {
    Q_OBJECT
public:
    explicit InlineCalculatorPopup(QWidget *parent = nullptr);

    void attachToEditor(QLineEdit *editor);
    void pressKey(const QString &token);
    QString displayText() const;
    double memoryValue() const { return memory_; }

signals:
    void valueUpdated(const QString &formatted);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void applyUnary(const QString &op);
    void commitPendingBinary(double rhs);
    void syncToEditor(double val);
    void enterErrorState();
    static QString formatCalcNumber(double v);

    QLineEdit *targetEditor_ = nullptr;
    QLabel *display_ = nullptr;
    QString originalText_;
    QString lastValidText_;
    double accumulator_ = 0.0;
    double memory_ = 0.0;
    QString pendingOp_;
    bool enteringNewNumber_ = true;
    bool errorState_ = false;
    bool escaped_ = false;
};

class QuotationConfigDialog final : public QDialog {
    Q_OBJECT
public:
    explicit QuotationConfigDialog(DocumentController &controller, QWidget *parent = nullptr);

    // Deterministic helpers for UI / E2E tests
    int partRowCount() const;
    bool setRowPriceText(int row, const QString &text);
    QString rowPriceText(int row) const;
    InlineCalculatorPopup *openCalculatorForRow(int row);
    bool selectPriceUnit(const QString &unitCode);
    bool addCustomCurrency(const QString &unitCode);
    QString currentPriceUnit() const;
    QString errorText() const;

private:
    void rebuildCurrencyCombo(const QString &selectUnit);
    void populatePartTable();
    bool tryCommitConfirm();

    DocumentController &controller_;
    ReportQuotationConfig draft_;
    struct RowBinding {
        std::string partId;
        std::string partName;
        QLineEdit *priceEdit = nullptr;
        QPushButton *calcBtn = nullptr;
    };
    std::vector<RowBinding> rows_;
    int lastValidCurrencyIdx_ = 0;
    bool syncingCombo_ = false;

    QTabWidget *tabs_ = nullptr;
    QComboBox *priceUnitCombo_ = nullptr;
    QLabel *currencyNoteLabel_ = nullptr;
    QTableWidget *table_ = nullptr;
    InlineCalculatorPopup *calcPopup_ = nullptr;
    QLabel *errorLabel_ = nullptr;
    QPushButton *confirmBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
};

} // namespace ltc
