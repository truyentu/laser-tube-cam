#include "QuotationConfigDialog.h"
#include "../DocumentController.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHideEvent>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {

constexpr const char *kNewCurrencySentinel = "+ New currency";

void centerQuoteDialog(QDialog *dlg, QWidget *parent) {
    if (!dlg) return;
    QRect avail(0, 0, 1366, 728);
    if (parent && parent->screen()) avail = parent->screen()->availableGeometry();
    else if (dlg->screen()) avail = dlg->screen()->availableGeometry();
    constexpr int kNativeFrameTop = 36;
    QRect refRect = avail;
    if (parent && parent->window()) {
        const QRect inter = parent->window()->frameGeometry().intersected(avail);
        if (inter.width() >= 320 && inter.height() >= 240) refRect = inter;
    }
    QPoint pos(refRect.center().x() - dlg->width() / 2,
               refRect.center().y() - (dlg->height() + kNativeFrameTop) / 2);
    pos.setX(std::clamp(pos.x(), avail.left() + 8, std::max(avail.left() + 8, avail.right() - dlg->width() - 8)));
    pos.setY(std::clamp(pos.y(), avail.top() + 8, std::max(avail.top() + 8, avail.bottom() - dlg->height() - kNativeFrameTop - 6)));
    dlg->move(pos);
}

QPixmap renderSectionThumbnail(const TubeProfile &prof) {
    const int bucket = prof.isRound() ? 0 :
        prof.type == ProfileType::Square ? 1 :
        prof.type == ProfileType::Ellipse ? 2 :
        prof.type == ProfileType::Stadium ? 3 :
        prof.type == ProfileType::HBeam ? 4 :
        (prof.type == ProfileType::Channel || prof.type == ProfileType::HotRolledChannel ||
         prof.type == ProfileType::CSteel) ? 5 :
        (prof.type == ProfileType::Angle || prof.type == ProfileType::HotRolledAngle) ? 6 :
        prof.type == ProfileType::TSteel ? 7 :
        (prof.cornerRadius > 0.2 ? 8 : 9);
    static QPixmap cache[10];
    if (!cache[bucket].isNull()) {
        return cache[bucket];
    }
    QPixmap pm(48, 30);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor("#1d4ed8"), 1.8));
    p.setBrush(QColor("#eff6ff"));

    if (prof.isRound()) {
        p.drawEllipse(QRectF(12, 3, 24, 24));
    } else if (prof.type == ProfileType::Square) {
        p.drawRoundedRect(QRectF(12, 3, 24, 24), 2.5, 2.5);
    } else if (prof.type == ProfileType::Ellipse) {
        p.drawEllipse(QRectF(7, 6, 34, 18));
    } else if (prof.type == ProfileType::Stadium) {
        p.drawRoundedRect(QRectF(7, 6, 34, 18), 9.0, 9.0);
    } else if (prof.type == ProfileType::HBeam) {
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(10, 5), QPointF(38, 5));
        p.drawLine(QPointF(24, 5), QPointF(24, 25));
        p.drawLine(QPointF(10, 25), QPointF(38, 25));
    } else if (prof.type == ProfileType::Channel || prof.type == ProfileType::HotRolledChannel ||
               prof.type == ProfileType::CSteel) {
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(QPolygonF{{13, 25}, {13, 5}, {35, 5}, {35, 25}});
    } else if (prof.type == ProfileType::Angle || prof.type == ProfileType::HotRolledAngle) {
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(QPolygonF{{14, 4}, {14, 25}, {36, 25}});
    } else if (prof.type == ProfileType::TSteel) {
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(10, 5), QPointF(38, 5));
        p.drawLine(QPointF(24, 5), QPointF(24, 25));
    } else {
        const double r = prof.cornerRadius > 0.2 ? 3.0 : 0.0;
        p.drawRoundedRect(QRectF(8, 6, 32, 18), r, r);
    }
    cache[bucket] = pm;
    return cache[bucket];
}

QString formatPriceNumber(double v) {
    if (!std::isfinite(v) || std::abs(v) < 1e-12) return QStringLiteral("0");
    if (std::abs(v) < 1e15 && std::abs(v - std::round(v)) <= 1e-9) {
        return QString::number(static_cast<long long>(std::llround(v)));
    }
    if (std::abs(v) >= 1e15 && std::abs(v) < 1e21 && std::abs(v - std::round(v)) <= 1e-9) {
        return QString::number(v, 'f', 0);
    }
    if (std::abs(v) >= 1e21) {
        return QString::number(v, 'g', 15);
    }
    QString s = QString::number(v, 'f', 4);
    while (s.contains('.') && (s.endsWith('0') || s.endsWith('.'))) {
        const bool wasDot = s.endsWith('.');
        s.chop(1);
        if (wasDot) break;
    }
    return s;
}

} // namespace

// ============================================================================
// InlineCalculatorPopup
// ============================================================================
InlineCalculatorPopup::InlineCalculatorPopup(QWidget *parent)
    : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint) {
    setObjectName(QStringLiteral("quoteInlineCalculator"));
    setFixedSize(238, 246);
    setStyleSheet(QStringLiteral(
        "QFrame#quoteInlineCalculator { background:#f8fafc; border:1px solid #64748b; } "
        "QLabel#quoteCalcDisplay { background:#ffffff; border:1px solid #94a3b8; padding:3px 6px; font:bold 13px 'Consolas'; color:#0f172a; } "
        "QPushButton { background:#ffffff; border:1px solid #cbd5e1; border-radius:2px; font:11px 'Segoe UI'; color:#1e293b; padding:1px; } "
        "QPushButton:hover { background:#e0f2fe; border-color:#0284c7; } "
        "QPushButton:pressed { background:#bae6fd; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(4);

    display_ = new QLabel(QStringLiteral("0"), this);
    display_->setObjectName(QStringLiteral("quoteCalcDisplay"));
    display_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    display_->setFixedHeight(28);
    root->addWidget(display_);

    auto *grid = new QGridLayout;
    grid->setSpacing(3);

    auto makeBtn = [&](const QString &label, const QString &token, const QString &objSuffix,
                       int r, int c, int rSpan = 1, int cSpan = 1) {
        auto *b = new QPushButton(label, this);
        b->setObjectName(QStringLiteral("calcBtn_") + objSuffix);
        b->setMinimumHeight(rSpan > 1 ? 61 : 29);
        b->setFocusPolicy(Qt::NoFocus);
        connect(b, &QPushButton::clicked, this, [this, token] { pressKey(token); });
        grid->addWidget(b, r, c, rSpan, cSpan);
        return b;
    };

    // Row 0: Memory buttons
    makeBtn(QStringLiteral("MC"), QStringLiteral("MC"), QStringLiteral("MC"), 0, 0);
    makeBtn(QStringLiteral("MR"), QStringLiteral("MR"), QStringLiteral("MR"), 0, 1);
    makeBtn(QStringLiteral("MS"), QStringLiteral("MS"), QStringLiteral("MS"), 0, 2);
    makeBtn(QStringLiteral("M+"), QStringLiteral("M+"), QStringLiteral("MPlus"), 0, 3, 1, 2);

    // Row 1: Back, CE, C, ±, sqrt
    makeBtn(QStringLiteral("Back"), QStringLiteral("Back"), QStringLiteral("Back"), 1, 0);
    makeBtn(QStringLiteral("CE"), QStringLiteral("CE"), QStringLiteral("CE"), 1, 1);
    makeBtn(QStringLiteral("C"), QStringLiteral("C"), QStringLiteral("C"), 1, 2);
    makeBtn(QStringLiteral("±"), QStringLiteral("neg"), QStringLiteral("neg"), 1, 3);
    makeBtn(QStringLiteral("sqrt"), QStringLiteral("sqrt"), QStringLiteral("sqrt"), 1, 4);

    // Row 2: 7, 8, 9, /, %
    makeBtn(QStringLiteral("7"), QStringLiteral("7"), QStringLiteral("7"), 2, 0);
    makeBtn(QStringLiteral("8"), QStringLiteral("8"), QStringLiteral("8"), 2, 1);
    makeBtn(QStringLiteral("9"), QStringLiteral("9"), QStringLiteral("9"), 2, 2);
    makeBtn(QStringLiteral("/"), QStringLiteral("/"), QStringLiteral("div"), 2, 3);
    makeBtn(QStringLiteral("%"), QStringLiteral("%"), QStringLiteral("pct"), 2, 4);

    // Row 3: 4, 5, 6, *, 1/x
    makeBtn(QStringLiteral("4"), QStringLiteral("4"), QStringLiteral("4"), 3, 0);
    makeBtn(QStringLiteral("5"), QStringLiteral("5"), QStringLiteral("5"), 3, 1);
    makeBtn(QStringLiteral("6"), QStringLiteral("6"), QStringLiteral("6"), 3, 2);
    makeBtn(QStringLiteral("*"), QStringLiteral("*"), QStringLiteral("mul"), 3, 3);
    makeBtn(QStringLiteral("1/x"), QStringLiteral("1/x"), QStringLiteral("inv"), 3, 4);

    // Row 4: 1, 2, 3, -, = (tall)
    makeBtn(QStringLiteral("1"), QStringLiteral("1"), QStringLiteral("1"), 4, 0);
    makeBtn(QStringLiteral("2"), QStringLiteral("2"), QStringLiteral("2"), 4, 1);
    makeBtn(QStringLiteral("3"), QStringLiteral("3"), QStringLiteral("3"), 4, 2);
    makeBtn(QStringLiteral("-"), QStringLiteral("-"), QStringLiteral("sub"), 4, 3);
    makeBtn(QStringLiteral("="), QStringLiteral("="), QStringLiteral("eq"), 4, 4, 2, 1);

    // Row 5: 0 (wide), ., +
    makeBtn(QStringLiteral("0"), QStringLiteral("0"), QStringLiteral("0"), 5, 0, 1, 2);
    makeBtn(QStringLiteral("."), QStringLiteral("."), QStringLiteral("dot"), 5, 2);
    makeBtn(QStringLiteral("+"), QStringLiteral("+"), QStringLiteral("add"), 5, 3);

    root->addLayout(grid, 1);
}

QString InlineCalculatorPopup::formatCalcNumber(double v) {
    return formatPriceNumber(v);
}

void InlineCalculatorPopup::attachToEditor(QLineEdit *editor) {
    targetEditor_ = editor;
    originalText_ = editor ? editor->text() : QStringLiteral("0");
    lastValidText_ = originalText_;
    escaped_ = false;
    errorState_ = false;
    pendingOp_.clear();
    enteringNewNumber_ = true;
    bool ok = false;
    const double initVal = originalText_.trimmed().toDouble(&ok);
    accumulator_ = (ok && std::isfinite(initVal)) ? initVal : 0.0;
    display_->setText(formatCalcNumber(accumulator_));
}

QString InlineCalculatorPopup::displayText() const {
    return display_ ? display_->text() : QString();
}

void InlineCalculatorPopup::enterErrorState() {
    errorState_ = true;
    display_->setText(QStringLiteral("Error"));
    pendingOp_.clear();
    enteringNewNumber_ = true;
    if (targetEditor_) {
        targetEditor_->setText(lastValidText_);
    }
}

void InlineCalculatorPopup::syncToEditor(double val) {
    if (!std::isfinite(val)) {
        enterErrorState();
        return;
    }
    const QString txt = formatCalcNumber(val);
    display_->setText(txt);
    lastValidText_ = txt;
    if (targetEditor_) {
        targetEditor_->setText(txt);
    }
    emit valueUpdated(txt);
}

void InlineCalculatorPopup::commitPendingBinary(double rhs) {
    if (!std::isfinite(rhs)) {
        enterErrorState();
        return;
    }
    if (pendingOp_.isEmpty()) {
        accumulator_ = rhs;
        return;
    }
    if (pendingOp_ == QStringLiteral("+")) accumulator_ += rhs;
    else if (pendingOp_ == QStringLiteral("-")) accumulator_ -= rhs;
    else if (pendingOp_ == QStringLiteral("*")) accumulator_ *= rhs;
    else if (pendingOp_ == QStringLiteral("/")) {
        if (std::abs(rhs) <= 1e-15) {
            enterErrorState();
            return;
        }
        accumulator_ /= rhs;
    }
    if (!std::isfinite(accumulator_)) {
        enterErrorState();
    }
}

void InlineCalculatorPopup::applyUnary(const QString &op) {
    bool ok = false;
    double cur = display_->text().toDouble(&ok);
    if (!ok || !std::isfinite(cur)) cur = 0.0;
    if (op == QStringLiteral("neg")) {
        cur = -cur;
    } else if (op == QStringLiteral("sqrt")) {
        if (cur < 0.0) {
            enterErrorState();
            return;
        }
        cur = std::sqrt(cur);
    } else if (op == QStringLiteral("1/x")) {
        if (std::abs(cur) <= 1e-15) {
            enterErrorState();
            return;
        }
        cur = 1.0 / cur;
    } else if (op == QStringLiteral("%")) {
        cur = pendingOp_.isEmpty() ? (cur * 0.01) : (accumulator_ * cur * 0.01);
    }
    syncToEditor(cur);
    enteringNewNumber_ = true;
}

void InlineCalculatorPopup::pressKey(const QString &token) {
    if (token == QStringLiteral("C")) {
        errorState_ = false;
        accumulator_ = 0.0;
        pendingOp_.clear();
        enteringNewNumber_ = true;
        syncToEditor(0.0);
        return;
    }
    if (token == QStringLiteral("CE")) {
        errorState_ = false;
        enteringNewNumber_ = true;
        display_->setText(QStringLiteral("0"));
        if (targetEditor_ && pendingOp_.isEmpty()) targetEditor_->setText(QStringLiteral("0"));
        return;
    }
    if (errorState_) {
        errorState_ = false;
        display_->setText(QStringLiteral("0"));
        accumulator_ = 0.0;
        pendingOp_.clear();
        enteringNewNumber_ = true;
    }

    if (token.size() == 1 && token[0].isDigit()) {
        QString cur = enteringNewNumber_ ? QStringLiteral("0") : display_->text();
        if (cur == QStringLiteral("0")) cur = token;
        else if (cur == QStringLiteral("-0")) cur = QStringLiteral("-") + token;
        else cur += token;
        enteringNewNumber_ = false;
        display_->setText(cur);
        if (targetEditor_ && pendingOp_.isEmpty()) targetEditor_->setText(cur);
        return;
    }
    if (token == QStringLiteral(".")) {
        QString cur = enteringNewNumber_ ? QStringLiteral("0") : display_->text();
        if (!cur.contains('.')) cur += QStringLiteral(".");
        enteringNewNumber_ = false;
        display_->setText(cur);
        if (targetEditor_ && pendingOp_.isEmpty()) targetEditor_->setText(cur);
        return;
    }
    if (token == QStringLiteral("Back")) {
        if (enteringNewNumber_) return;
        QString cur = display_->text();
        if (cur.size() <= 1 || (cur.size() == 2 && cur.startsWith('-'))) cur = QStringLiteral("0");
        else cur.chop(1);
        display_->setText(cur);
        if (targetEditor_ && pendingOp_.isEmpty()) targetEditor_->setText(cur);
        return;
    }

    bool ok = false;
    const double currentVal = display_->text().toDouble(&ok);
    const double safeVal = (ok && std::isfinite(currentVal)) ? currentVal : 0.0;

    if (token == QStringLiteral("MC")) {
        memory_ = 0.0;
        return;
    }
    if (token == QStringLiteral("MR")) {
        enteringNewNumber_ = true;
        const QString mrTxt = formatCalcNumber(memory_);
        display_->setText(mrTxt);
        if (pendingOp_.isEmpty()) {
            lastValidText_ = mrTxt;
            if (targetEditor_) targetEditor_->setText(mrTxt);
        }
        return;
    }
    if (token == QStringLiteral("MS")) {
        memory_ = safeVal;
        enteringNewNumber_ = true;
        return;
    }
    if (token == QStringLiteral("M+")) {
        memory_ += safeVal;
        enteringNewNumber_ = true;
        return;
    }

    if (token == QStringLiteral("neg") || token == QStringLiteral("sqrt") ||
        token == QStringLiteral("1/x") || token == QStringLiteral("%")) {
        applyUnary(token);
        return;
    }

    if (token == QStringLiteral("+") || token == QStringLiteral("-") ||
        token == QStringLiteral("*") || token == QStringLiteral("/")) {
        const bool hadPendingOp = !pendingOp_.isEmpty();
        if (!enteringNewNumber_ || hadPendingOp) {
            commitPendingBinary(safeVal);
            if (errorState_) return;
            if (hadPendingOp) {
                syncToEditor(accumulator_);
            } else {
                const QString txt = formatCalcNumber(accumulator_);
                display_->setText(txt);
                if (targetEditor_) targetEditor_->setText(txt);
            }
        }
        pendingOp_ = token;
        enteringNewNumber_ = true;
        return;
    }

    if (token == QStringLiteral("=")) {
        commitPendingBinary(safeVal);
        pendingOp_.clear();
        enteringNewNumber_ = true;
        if (!errorState_) {
            syncToEditor(accumulator_);
        }
        return;
    }
}

void InlineCalculatorPopup::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        escaped_ = true;
        if (targetEditor_) targetEditor_->setText(originalText_);
        hide();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        pressKey(QStringLiteral("="));
        hide();
        event->accept();
        return;
    }
    const QString txt = event->text();
    if (!txt.isEmpty()) {
        const QChar ch = txt[0];
        if (ch.isDigit() || ch == '.' || ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%') {
            pressKey(QString(ch));
            event->accept();
            return;
        }
        if (ch == '=') {
            pressKey(QStringLiteral("="));
            event->accept();
            return;
        }
    }
    if (event->key() == Qt::Key_Backspace) {
        pressKey(QStringLiteral("Back"));
        event->accept();
        return;
    }
    QFrame::keyPressEvent(event);
}

void InlineCalculatorPopup::hideEvent(QHideEvent *event) {
    if (!escaped_ && !errorState_ && !pendingOp_.isEmpty() && !enteringNewNumber_) {
        pressKey(QStringLiteral("="));
    }
    QFrame::hideEvent(event);
}

// ============================================================================
// QuotationConfigDialog
// ============================================================================
QuotationConfigDialog::QuotationConfigDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent), controller_(controller), draft_(controller.reportQuotation()) {
    setObjectName(QStringLiteral("quotationConfigDialog"));
    setWindowTitle(QStringLiteral("General config para for report"));
    setModal(true);
    setFixedSize(754, 540);
    setStyleSheet(QStringLiteral(
        "QDialog { background:#f3f4f6; } "
        "QLabel { font:11px 'Segoe UI'; color:#111827; } "
        "QComboBox, QLineEdit { background:#ffffff; border:1px solid #9ca3af; padding:2px 6px; font:11px 'Segoe UI'; color:#111827; } "
        "QPushButton { background:#ffffff; border:1px solid #9ca3af; border-radius:2px; padding:4px 10px; font:11px 'Segoe UI'; color:#111827; } "
        "QPushButton:hover { background:#e0f2fe; border-color:#0284c7; } "
        "QTabWidget::pane { border:1px solid #cbd5e1; background:#ffffff; } "
        "QTabBar::tab { background:#e5e7eb; border:1px solid #cbd5e1; padding:6px 16px; font:11px 'Segoe UI'; color:#1e293b; } "
        "QTabBar::tab:selected { background:#ffffff; border-bottom-color:#ffffff; font-weight:bold; } "
        "QTableWidget { background:#ffffff; border:1px solid #cbd5e1; font:11px 'Segoe UI'; gridline-color:#e2e8f0; } "
        "QHeaderView::section { background:#f1f5f9; border:0; border-right:1px solid #cbd5e1; border-bottom:1px solid #cbd5e1; padding:5px 6px; font:bold 11px 'Segoe UI'; color:#1e293b; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 10, 12, 10);
    root->setSpacing(10);

    tabs_ = new QTabWidget(this);
    tabs_->setObjectName(QStringLiteral("quotationTabs"));

    auto *quotePage = new QWidget(tabs_);
    auto *pageLay = new QVBoxLayout(quotePage);
    pageLay->setContentsMargins(14, 14, 14, 14);
    pageLay->setSpacing(10);

    // Price unit row
    auto *unitRow = new QHBoxLayout;
    unitRow->setSpacing(10);
    unitRow->addWidget(new QLabel(QStringLiteral("Price unit"), quotePage));
    priceUnitCombo_ = new QComboBox(quotePage);
    priceUnitCombo_->setObjectName(QStringLiteral("quotePriceUnitCombo"));
    priceUnitCombo_->setFixedWidth(132);
    unitRow->addWidget(priceUnitCombo_);

    currencyNoteLabel_ = new QLabel(QStringLiteral("*Excluding currency conversion"), quotePage);
    currencyNoteLabel_->setObjectName(QStringLiteral("quoteCurrencyNote"));
    currencyNoteLabel_->setStyleSheet(QStringLiteral("color:#ea580c; font:11px 'Segoe UI';"));
    unitRow->addWidget(currencyNoteLabel_);
    unitRow->addStretch(1);
    pageLay->addLayout(unitRow);

    auto *sectionHeading = new QLabel(QStringLiteral("Unit price of part"), quotePage);
    sectionHeading->setObjectName(QStringLiteral("quoteUnitPriceHeading"));
    sectionHeading->setStyleSheet(QStringLiteral("font:13px 'Segoe UI'; color:#0f172a; margin-top:4px;"));
    pageLay->addWidget(sectionHeading);

    // 4-column table
    table_ = new QTableWidget(quotePage);
    table_->setObjectName(QStringLiteral("quotePartTable"));
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({
        QStringLiteral("Number"),
        QStringLiteral("Thumbnail"),
        QStringLiteral("Part name"),
        QStringLiteral("Unit price of part")
    });
    table_->verticalHeader()->hide();
    table_->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table_->verticalHeader()->setDefaultSectionSize(38);
    table_->setSelectionMode(QAbstractItemView::NoSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    table_->setColumnWidth(0, 74);
    table_->setColumnWidth(1, 96);
    table_->setColumnWidth(3, 210);
    pageLay->addWidget(table_, 1);

    tabs_->addTab(quotePage, QStringLiteral("Quotation para"));
    root->addWidget(tabs_, 1);

    auto *footer = new QHBoxLayout;
    footer->setSpacing(8);
    errorLabel_ = new QLabel(this);
    errorLabel_->setObjectName(QStringLiteral("quoteErrorLabel"));
    errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    footer->addWidget(errorLabel_, 1);

    confirmBtn_ = new QPushButton(QStringLiteral("Confirm"), this);
    confirmBtn_->setObjectName(QStringLiteral("quoteConfirmBtn"));
    confirmBtn_->setFixedSize(90, 30);
    cancelBtn_ = new QPushButton(QStringLiteral("Cancel"), this);
    cancelBtn_->setObjectName(QStringLiteral("quoteCancelBtn"));
    cancelBtn_->setFixedSize(90, 30);
    footer->addWidget(confirmBtn_);
    footer->addWidget(cancelBtn_);
    root->addLayout(footer);

    calcPopup_ = new InlineCalculatorPopup(this);

    rebuildCurrencyCombo(QString::fromStdString(draft_.priceUnit.empty() ? std::string("CNY") : draft_.priceUnit));
    populatePartTable();

    connect(priceUnitCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
        if (syncingCombo_ || idx < 0) return;
        const QString txt = priceUnitCombo_->itemText(idx);
        if (txt == QLatin1String(kNewCurrencySentinel)) {
            bool ok = false;
            const QString entered = QInputDialog::getText(
                this, QStringLiteral("New currency"),
                QStringLiteral("Currency unit / symbol:"), QLineEdit::Normal, QString(), &ok).trimmed();
            if (!ok || entered.isEmpty() || entered == QLatin1String(kNewCurrencySentinel)) {
                const QSignalBlocker blocker(priceUnitCombo_);
                priceUnitCombo_->setCurrentIndex(lastValidCurrencyIdx_);
                return;
            }
            addCustomCurrency(entered);
            return;
        }
        lastValidCurrencyIdx_ = idx;
        draft_.priceUnit = txt.toStdString();
    });

    connect(confirmBtn_, &QPushButton::clicked, this, [this] {
        if (tryCommitConfirm()) accept();
    });
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);

    centerQuoteDialog(this, parent);
}

void QuotationConfigDialog::rebuildCurrencyCombo(const QString &selectUnit) {
    syncingCombo_ = true;
    priceUnitCombo_->clear();
    const auto units = availablePriceUnits(draft_);
    int selIdx = 0;
    for (int i = 0; i < static_cast<int>(units.size()); ++i) {
        const QString u = QString::fromStdString(units[static_cast<std::size_t>(i)]);
        priceUnitCombo_->addItem(u);
        if (u == selectUnit) selIdx = i;
    }
    priceUnitCombo_->addItem(QString::fromLatin1(kNewCurrencySentinel));
    priceUnitCombo_->setCurrentIndex(selIdx);
    lastValidCurrencyIdx_ = selIdx;
    draft_.priceUnit = priceUnitCombo_->itemText(selIdx).toStdString();
    syncingCombo_ = false;
}

void QuotationConfigDialog::populatePartTable() {
    rows_.clear();
    const auto &lib = controller_.doc().library;
    int displayRow = 0;
    for (const auto &part : lib) {
        if (part.geometry.nestIsolatedClone) continue;
        ++displayRow;
    }
    table_->setUpdatesEnabled(false);
    for (int r = 0; r < table_->rowCount(); ++r) {
        for (int c : {1, 3}) {
            if (QWidget *old = table_->cellWidget(r, c)) {
                table_->removeCellWidget(r, c);
                old->hide();
                old->deleteLater();
            }
        }
    }
    table_->clearContents();
    table_->setRowCount(0);
    table_->setRowCount(displayRow);

    int r = 0;
    for (const auto &part : lib) {
        if (part.geometry.nestIsolatedClone) continue;

        auto *numItem = new QTableWidgetItem(QString::number(r + 1));
        numItem->setTextAlignment(Qt::AlignCenter);
        table_->setItem(r, 0, numItem);

        auto *thumbLbl = new QLabel(table_);
        thumbLbl->setPixmap(renderSectionThumbnail(part.profile));
        thumbLbl->setAlignment(Qt::AlignCenter);
        table_->setCellWidget(r, 1, thumbLbl);

        auto *nameItem = new QTableWidgetItem(QString::fromStdString(part.name));
        nameItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        table_->setItem(r, 2, nameItem);

        auto *priceCell = new QWidget();
        auto *priceLay = new QHBoxLayout(priceCell);
        priceLay->setContentsMargins(6, 4, 6, 4);
        priceLay->setSpacing(3);

        double initPrice = controller_.partUnitPrice(part.id);
        auto *edit = new QLineEdit(formatPriceNumber(initPrice), priceCell);
        edit->setObjectName(QStringLiteral("quotePriceEdit_%1").arg(r));
        edit->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        edit->setFixedHeight(26);

        auto *calcBtn = new QPushButton(QStringLiteral("▾"), priceCell);
        calcBtn->setObjectName(QStringLiteral("quoteCalcBtn_%1").arg(r));
        calcBtn->setFixedSize(26, 26);
        calcBtn->setToolTip(QStringLiteral("Open inline calculator"));

        priceLay->addWidget(edit, 1);
        priceLay->addWidget(calcBtn);
        table_->setCellWidget(r, 3, priceCell);

        const int capturedRow = r;
        connect(calcBtn, &QPushButton::clicked, this, [this, capturedRow] {
            openCalculatorForRow(capturedRow);
        });
        connect(edit, &QLineEdit::textEdited, this, [this, edit] {
            edit->setStyleSheet(QString());
            errorLabel_->clear();
        });

        rows_.push_back({part.id, part.name, edit, calcBtn});
        ++r;
    }
    table_->setUpdatesEnabled(true);
}

int QuotationConfigDialog::partRowCount() const {
    return static_cast<int>(rows_.size());
}

bool QuotationConfigDialog::setRowPriceText(int row, const QString &text) {
    if (row < 0 || row >= static_cast<int>(rows_.size()) || !rows_[static_cast<std::size_t>(row)].priceEdit) {
        return false;
    }
    rows_[static_cast<std::size_t>(row)].priceEdit->setText(text);
    return true;
}

QString QuotationConfigDialog::rowPriceText(int row) const {
    if (row < 0 || row >= static_cast<int>(rows_.size()) || !rows_[static_cast<std::size_t>(row)].priceEdit) {
        return {};
    }
    return rows_[static_cast<std::size_t>(row)].priceEdit->text();
}

InlineCalculatorPopup *QuotationConfigDialog::openCalculatorForRow(int row) {
    if (row < 0 || row >= static_cast<int>(rows_.size())) return nullptr;
    auto *edit = rows_[static_cast<std::size_t>(row)].priceEdit;
    if (!edit || !calcPopup_) return nullptr;
    calcPopup_->attachToEditor(edit);
    const QPoint globalBotLeft = edit->mapToGlobal(QPoint(0, edit->height() + 2));
    QRect avail(0, 0, 1366, 728);
    if (screen()) avail = screen()->availableGeometry();
    const int px = std::clamp(globalBotLeft.x(), avail.left() + 4,
                              std::max(avail.left() + 4, avail.right() - calcPopup_->width() - 4));
    const int py = (globalBotLeft.y() + calcPopup_->height() <= avail.bottom() - 4)
                       ? globalBotLeft.y()
                       : std::max(avail.top() + 4, edit->mapToGlobal(QPoint(0, 0)).y() - calcPopup_->height() - 2);
    calcPopup_->move(px, py);
    calcPopup_->show();
    calcPopup_->raise();
    return calcPopup_;
}

bool QuotationConfigDialog::selectPriceUnit(const QString &unitCode) {
    if (!priceUnitCombo_) return false;
    for (int i = 0; i < priceUnitCombo_->count(); ++i) {
        if (priceUnitCombo_->itemText(i) == unitCode && unitCode != QLatin1String(kNewCurrencySentinel)) {
            priceUnitCombo_->setCurrentIndex(i);
            return true;
        }
    }
    return false;
}

bool QuotationConfigDialog::addCustomCurrency(const QString &unitCode) {
    const QString cleaned = unitCode.trimmed();
    if (cleaned.isEmpty() || cleaned == QLatin1String(kNewCurrencySentinel)) return false;
    const std::string code = cleaned.toStdString();
    const auto existing = availablePriceUnits(draft_);
    if (std::find(existing.begin(), existing.end(), code) == existing.end()) {
        draft_.customCurrencies.push_back(code);
    }
    draft_.priceUnit = code;
    rebuildCurrencyCombo(cleaned);
    return true;
}

QString QuotationConfigDialog::currentPriceUnit() const {
    return QString::fromStdString(draft_.priceUnit);
}

QString QuotationConfigDialog::errorText() const {
    return errorLabel_ ? errorLabel_->text() : QString();
}

bool QuotationConfigDialog::tryCommitConfirm() {
    if (calcPopup_ && calcPopup_->isVisible()) {
        calcPopup_->hide();
    }
    errorLabel_->clear();
    std::map<std::string, double> parsedPrices = draft_.partUnitPrices;

    for (std::size_t i = 0; i < rows_.size(); ++i) {
        auto &rb = rows_[i];
        const QString raw = rb.priceEdit ? rb.priceEdit->text().trimmed() : QStringLiteral("0");
        double val = 0.0;
        if (!raw.isEmpty()) {
            bool ok = false;
            val = raw.toDouble(&ok);
            if (!ok || !std::isfinite(val) || val < 0.0) {
                if (rb.priceEdit) {
                    rb.priceEdit->setStyleSheet(QStringLiteral("border:1.5px solid #dc2626; background:#fef2f2;"));
                    rb.priceEdit->setFocus();
                }
                errorLabel_->setText(
                    QStringLiteral("Unit price cannot be negative or invalid (row %1 '%2': '%3').")
                        .arg(i + 1)
                        .arg(QString::fromStdString(rb.partName))
                        .arg(raw));
                return false;
            }
        }
        rb.priceEdit->setStyleSheet(QString());
        parsedPrices[rb.partId] = val;
        if (!rb.partName.empty()) {
            parsedPrices["name:" + rb.partName] = val;
        }
    }

    draft_.partUnitPrices = std::move(parsedPrices);
    QString err;
    if (!controller_.setReportQuotation(draft_, &err)) {
        errorLabel_->setText(err);
        return false;
    }
    return true;
}

} // namespace ltc
