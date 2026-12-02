#include "SystemConfigDialogs.h"
#include "../DocumentController.h"
#include <io/LtcpAuthoring.h>

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <set>

namespace ltc {
namespace {

void centerDialogOnScreen(QDialog *dlg, QWidget *parent) {
    if (!dlg) return;
    QRect avail(0, 0, 1366, 728);
    if (parent && parent->screen()) {
        avail = parent->screen()->availableGeometry();
    } else if (dlg->screen()) {
        avail = dlg->screen()->availableGeometry();
    }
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

QString formatHeadDim(double v) {
    if (!std::isfinite(v)) return QStringLiteral("0");
    if (std::abs(v - std::round(v)) <= 1e-6) {
        return QString::number(static_cast<long long>(std::llround(v)));
    }
    QString s = QString::number(v, 'f', 3);
    while (s.contains('.') && (s.endsWith('0') || s.endsWith('.'))) {
        const bool wasDot = s.endsWith('.');
        s.chop(1);
        if (wasDot) break;
    }
    return s;
}

class TubeKitAboutEmblem final : public QWidget {
public:
    explicit TubeKitAboutEmblem(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedSize(224, 386);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#f3f4f6"));

        // Stylized hexagonal red-ribbon Tube emblem inspired by TubeKit About badge
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#b91c1c"));
        p.drawPolygon(QPolygonF{{86, 18}, {182, 18}, {214, 108}, {96, 108}});
        p.setBrush(QColor("#991b1b"));
        p.drawPolygon(QPolygonF{{12, 106}, {82, 18}, {82, 232}, {12, 232}});
        p.setBrush(QColor("#dc2626"));
        p.drawPolygon(QPolygonF{{132, 118}, {214, 118}, {214, 272}, {132, 174}});
        p.setBrush(QColor("#ef4444"));
        p.drawPolygon(QPolygonF{{18, 250}, {106, 250}, {162, 368}, {72, 368}});

        // Diagonal "Tube" mark inside the central aperture
        p.save();
        p.translate(114, 224);
        p.rotate(54.0);
        QFont f(QStringLiteral("Segoe UI"), 34, QFont::Bold);
        p.setFont(f);
        p.setPen(QColor("#0f172a"));
        p.drawText(QRectF(-110, -34, 220, 68), Qt::AlignCenter, QStringLiteral("Tube"));
        p.restore();
    }
};

} // namespace

// ============================================================================
// CuttingHeadDiagramWidget
// ============================================================================
CuttingHeadDiagramWidget::CuttingHeadDiagramWidget(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("headCrossSectionDiagram"));
    setMinimumSize(164, 260);
    setFixedWidth(168);
}

void CuttingHeadDiagramWidget::setPreset(const CuttingHeadPreset &preset) {
    preset_ = preset;
    update();
}

void CuttingHeadDiagramWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor("#ffffff"));
    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    if (preset_.tiers.empty()) return;

    const double totalH = std::max(1.0, cuttingHeadTotalHeightMm(preset_));
    const double maxD = std::max(4.0, cuttingHeadMaxDiameterMm(preset_));

    const double padTop = 18.0;
    const double padBot = 30.0;
    const double availH = std::max(60.0, height() - padTop - padBot);
    const double availW = std::max(56.0, width() - 28.0);
    const double scale = std::min(availH / totalH, availW / maxD);

    const double cx = width() * 0.50;
    double curY = padTop + 0.5 * std::max(0.0, availH - totalH * scale);

    QPainterPath polyPath;
    std::vector<QPointF> rightChain;
    std::vector<QPointF> leftChain;
    std::vector<double> tierStepYs;
    tierStepYs.push_back(curY);

    for (const auto &tier : preset_.tiers) {
        const double rTopPx = 0.5 * std::max(0.5, tier.topDiaMm) * scale;
        const double rBotPx = 0.5 * std::max(0.5, tier.bottomDiaMm) * scale;
        const double hPx = std::max(1.5, tier.heightMm * scale);

        rightChain.emplace_back(cx + rTopPx, curY);
        rightChain.emplace_back(cx + rBotPx, curY + hPx);
        leftChain.emplace_back(cx - rTopPx, curY);
        leftChain.emplace_back(cx - rBotPx, curY + hPx);

        curY += hPx;
        tierStepYs.push_back(curY);
    }

    if (!rightChain.empty()) {
        polyPath.moveTo(leftChain.front());
        for (const auto &pt : rightChain) polyPath.lineTo(pt);
        for (auto it = leftChain.rbegin(); it != leftChain.rend(); ++it) polyPath.lineTo(*it);
        polyPath.closeSubpath();

        QLinearGradient grad(cx - 0.5 * maxD * scale, padTop, cx + 0.5 * maxD * scale, padTop);
        grad.setColorAt(0.0, QColor("#f1f5f9"));
        grad.setColorAt(0.5, QColor("#ffffff"));
        grad.setColorAt(1.0, QColor("#e2e8f0"));
        p.fillPath(polyPath, grad);

        p.setPen(QPen(QColor("#475569"), 1.3));
        p.drawPath(polyPath);

        // Internal tier seam lines matching EmpowerTubekit cross-section
        p.setPen(QPen(QColor("#64748b"), 1.0, Qt::SolidLine));
        for (std::size_t i = 0; i < preset_.tiers.size(); ++i) {
            const double yTop = tierStepYs[i];
            const double rTopPx = 0.5 * std::max(0.5, preset_.tiers[i].topDiaMm) * scale;
            p.drawLine(QPointF(cx - rTopPx, yTop), QPointF(cx + rTopPx, yTop));
        }
    }

    // Nozzle focal tip indicator
    p.setPen(QPen(QColor("#dc2626"), 1.6));
    p.drawLine(QPointF(cx, curY), QPointF(cx, curY + 9.0));

    p.setFont(QFont(QStringLiteral("Segoe UI"), 8));
    p.setPen(QColor("#475569"));
    p.drawText(QRectF(4, height() - 18, width() - 8, 15), Qt::AlignCenter,
               QStringLiteral("Ø%1 × H%2 mm").arg(formatHeadDim(maxD), formatHeadDim(totalH)));
}

// ============================================================================
// CuttingHeadParaDialog
// ============================================================================
CuttingHeadParaDialog::CuttingHeadParaDialog(const SystemConfig &initialConfig, QWidget *parent)
    : QDialog(parent), working_(initialConfig) {
    setObjectName(QStringLiteral("cuttingHeadParaDialog"));
    setWindowTitle(QStringLiteral("Cutting head para"));
    setModal(true);
    setFixedSize(728, 616);
    setStyleSheet(QStringLiteral(
        "QDialog { background:#f3f4f6; } "
        "QLabel, QCheckBox, QGroupBox { font:11px 'Segoe UI'; color:#111827; } "
        "QGroupBox { border:1px solid #cbd5e1; margin-top:7px; padding-top:7px; } "
        "QGroupBox::title { subcontrol-origin:margin; left:8px; padding:0 4px; } "
        "QLineEdit { background:#ffffff; border:1px solid #9ca3af; padding:2px 6px; font:11px 'Segoe UI'; } "
        "QLineEdit:disabled { background:#e5e7eb; color:#6b7280; } "
        "QPushButton { background:#ffffff; border:1px solid #9ca3af; border-radius:2px; padding:3px 8px; font:11px 'Segoe UI'; color:#111827; } "
        "QPushButton:hover { background:#e0f2fe; border-color:#0284c7; } "
        "QPushButton:disabled { background:#e5e7eb; color:#9ca3af; } "
        "QListWidget, QTableWidget { background:#ffffff; border:1px solid #cbd5e1; font:11px 'Segoe UI'; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 8, 10, 10);
    root->setSpacing(8);

    // Top white OEM header banner
    auto *hdrFrame = new QFrame(this);
    hdrFrame->setStyleSheet(QStringLiteral("QFrame { background:#ffffff; border:1px solid #e2e8f0; }"));
    auto *hdrLay = new QVBoxLayout(hdrFrame);
    hdrLay->setContentsMargins(10, 6, 10, 6);
    hdrLay->setSpacing(2);
    auto *hdrTitle = new QLabel(QStringLiteral("Cutting head para"), hdrFrame);
    hdrTitle->setStyleSheet(QStringLiteral("font:bold 13px 'Segoe UI'; color:#0f172a; border:0;"));
    auto *hdrSub = new QLabel(
        QStringLiteral("Configure the cutting head para for interference detection and model for simulation"),
        hdrFrame);
    hdrSub->setStyleSheet(QStringLiteral("font:11px 'Segoe UI'; color:#334155; border:0;"));
    hdrLay->addWidget(hdrTitle);
    hdrLay->addWidget(hdrSub);
    root->addWidget(hdrFrame);

    auto *cols = new QHBoxLayout;
    cols->setSpacing(10);

    // Left column: Preset list + +/-/Copy + Import/Export config
    auto *leftCol = new QVBoxLayout;
    leftCol->setSpacing(6);

    auto *listTools = new QHBoxLayout;
    listTools->setSpacing(4);
    auto *presetHdr = new QLabel(QStringLiteral("List"), this);
    presetHdr->setStyleSheet(QStringLiteral("font:bold 11px 'Segoe UI'; color:#1e293b;"));
    listTools->addWidget(presetHdr);
    listTools->addStretch(1);

    addPresetBtn_ = new QPushButton(QStringLiteral("+"), this);
    addPresetBtn_->setObjectName(QStringLiteral("headPresetAddBtn"));
    addPresetBtn_->setFixedSize(28, 24);
    addPresetBtn_->setToolTip(QStringLiteral("Add custom cutting head preset"));

    delPresetBtn_ = new QPushButton(QStringLiteral("−"), this);
    delPresetBtn_->setObjectName(QStringLiteral("headPresetDeleteBtn"));
    delPresetBtn_->setFixedSize(28, 24);
    delPresetBtn_->setToolTip(QStringLiteral("Delete custom cutting head preset"));

    copyPresetBtn_ = new QPushButton(QStringLiteral("Copy"), this);
    copyPresetBtn_->setObjectName(QStringLiteral("headPresetCopyBtn"));
    copyPresetBtn_->setFixedSize(48, 24);
    copyPresetBtn_->setToolTip(QStringLiteral("Duplicate selected preset as custom preset"));

    listTools->addWidget(addPresetBtn_);
    listTools->addWidget(delPresetBtn_);
    listTools->addWidget(copyPresetBtn_);
    leftCol->addLayout(listTools);

    presetList_ = new QListWidget(this);
    presetList_->setObjectName(QStringLiteral("headPresetList"));
    presetList_->setFixedWidth(196);
    leftCol->addWidget(presetList_, 1);

    auto *ioRow = new QHBoxLayout;
    ioRow->setSpacing(6);
    importBtn_ = new QPushButton(QStringLiteral("Import config"), this);
    importBtn_->setObjectName(QStringLiteral("headImportConfigBtn"));
    importBtn_->setFixedHeight(27);
    exportBtn_ = new QPushButton(QStringLiteral("Export config"), this);
    exportBtn_->setObjectName(QStringLiteral("headExportConfigBtn"));
    exportBtn_->setFixedHeight(27);
    ioRow->addWidget(importBtn_, 1);
    ioRow->addWidget(exportBtn_, 1);
    leftCol->addLayout(ioRow);

    cols->addLayout(leftCol);

    // Right column: Name + Side-by-side Size group (2D cross-section | Tiers table) + 3d model group
    auto *rightCol = new QVBoxLayout;
    rightCol->setSpacing(6);

    auto *nameRow = new QHBoxLayout;
    nameRow->setSpacing(8);
    auto *nameLbl = new QLabel(QStringLiteral("Name:"), this);
    nameRow->addWidget(nameLbl);
    nameEdit_ = new QLineEdit(this);
    nameEdit_->setObjectName(QStringLiteral("headNameEdit"));
    nameEdit_->setFixedHeight(25);
    nameRow->addWidget(nameEdit_, 1);
    rightCol->addLayout(nameRow);

    auto *sizeGroup = new QGroupBox(QStringLiteral("Size"), this);
    auto *sizeRow = new QHBoxLayout(sizeGroup);
    sizeRow->setContentsMargins(8, 8, 8, 8);
    sizeRow->setSpacing(8);

    diagram_ = new CuttingHeadDiagramWidget(sizeGroup);
    sizeRow->addWidget(diagram_);

    tierTable_ = new QTableWidget(sizeGroup);
    tierTable_->setObjectName(QStringLiteral("headTierTable"));
    tierTable_->setColumnCount(4);
    tierTable_->setHorizontalHeaderLabels({
        QStringLiteral("Bottom dia."),
        QStringLiteral("Top dia."),
        QStringLiteral("Height"),
        QStringLiteral("Operation")
    });
    tierTable_->verticalHeader()->setVisible(false);
    tierTable_->verticalHeader()->setDefaultSectionSize(24);
    tierTable_->horizontalHeader()->setStretchLastSection(false);
    tierTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tierTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tierTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    tierTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    tierTable_->setColumnWidth(3, 76);
    tierTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    sizeRow->addWidget(tierTable_, 1);
    rightCol->addWidget(sizeGroup, 1);

    auto *assocGroup = new QGroupBox(QStringLiteral("3d model"), this);
    auto *assocLay = new QVBoxLayout(assocGroup);
    assocLay->setContentsMargins(10, 8, 10, 6);
    assocLay->setSpacing(5);
    auto *assocRow = new QHBoxLayout;
    assocRow->setSpacing(6);
    assocRow->addWidget(new QLabel(QStringLiteral("Associate 3D files:"), assocGroup));
    assocSelectBtn_ = new QPushButton(QStringLiteral("Select"), assocGroup);
    assocSelectBtn_->setObjectName(QStringLiteral("headAssoc3DSelectBtn"));
    assocSelectBtn_->setFixedSize(62, 25);
    assocClearBtn_ = new QPushButton(QStringLiteral("Clear"), assocGroup);
    assocClearBtn_->setObjectName(QStringLiteral("headAssoc3DClearBtn"));
    assocClearBtn_->setFixedSize(62, 25);
    assocPathEdit_ = new QLineEdit(assocGroup);
    assocPathEdit_->setObjectName(QStringLiteral("headAssoc3DPathEdit"));
    assocPathEdit_->setReadOnly(true);
    assocPathEdit_->setPlaceholderText(QStringLiteral("None (.step/.stp/.stl/.brep)"));
    assocRow->addWidget(assocSelectBtn_);
    assocRow->addWidget(assocClearBtn_);
    assocRow->addWidget(assocPathEdit_, 1);
    assocLay->addLayout(assocRow);

    warningLabel_ = new QLabel(
        QStringLiteral("Attention: The 3D model and its display for simulation purposes are not intended for interference detection!"),
        assocGroup);
    warningLabel_->setObjectName(QStringLiteral("headAssoc3DWarning"));
    warningLabel_->setWordWrap(true);
    warningLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    assocLay->addWidget(warningLabel_);
    rightCol->addWidget(assocGroup);

    cols->addLayout(rightCol, 1);
    root->addLayout(cols, 1);

    auto *footer = new QHBoxLayout;
    footer->setSpacing(8);
    errorLabel_ = new QLabel(this);
    errorLabel_->setObjectName(QStringLiteral("headErrorLabel"));
    errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    footer->addWidget(errorLabel_, 1);

    confirmBtn_ = new QPushButton(QStringLiteral("Confirm"), this);
    confirmBtn_->setObjectName(QStringLiteral("headConfirmBtn"));
    confirmBtn_->setFixedSize(88, 30);
    cancelBtn_ = new QPushButton(QStringLiteral("Cancel"), this);
    cancelBtn_->setObjectName(QStringLiteral("headCancelBtn"));
    cancelBtn_->setFixedSize(88, 30);
    footer->addWidget(confirmBtn_);
    footer->addWidget(cancelBtn_);
    root->addLayout(footer);

    rebuildCatalogFromWorking();
    refreshPresetList(QString::fromStdString(working_.activeCuttingHeadName));

    connect(presetList_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (syncingUi_) return;
        loadSelectedIntoEditor(row);
    });
    connect(presetList_, &QListWidget::itemChanged, this, [this](QListWidgetItem *changed) {
        if (syncingUi_ || !changed) return;
        const int row = presetList_->row(changed);
        if (row < 0 || row >= static_cast<int>(catalog_.size())) return;
        const QSignalBlocker blocker(presetList_);
        if (changed->checkState() == Qt::Checked) {
            working_.activeCuttingHeadName = catalog_[static_cast<std::size_t>(row)].name;
            for (int i = 0; i < presetList_->count(); ++i) {
                if (i != row) presetList_->item(i)->setCheckState(Qt::Unchecked);
            }
            presetList_->setCurrentRow(row);
            loadSelectedIntoEditor(row);
        } else {
            // Keep at least one active head checked
            if (working_.activeCuttingHeadName == catalog_[static_cast<std::size_t>(row)].name) {
                changed->setCheckState(Qt::Checked);
            }
        }
    });

    connect(nameEdit_, &QLineEdit::textEdited, this, [this](const QString &txt) {
        if (syncingUi_ || currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return;
        auto &cur = catalog_[static_cast<std::size_t>(currentIndex_)];
        if (cur.builtIn) return;
        cur.name = txt.trimmed().toStdString();
        if (auto *it = presetList_->item(currentIndex_)) {
            const QSignalBlocker blocker(presetList_);
            it->setText(txt.trimmed());
            if (it->checkState() == Qt::Checked && !cur.name.empty()) {
                working_.activeCuttingHeadName = cur.name;
            }
        }
        errorLabel_->clear();
    });

    connect(tierTable_, &QTableWidget::cellChanged, this, [this](int r, int c) {
        if (syncingUi_) return;
        onTierCellEdited(r, c);
    });

    connect(addPresetBtn_, &QPushButton::clicked, this, &CuttingHeadParaDialog::addCustomPreset);
    connect(copyPresetBtn_, &QPushButton::clicked, this, &CuttingHeadParaDialog::copySelectedPreset);
    connect(delPresetBtn_, &QPushButton::clicked, this, &CuttingHeadParaDialog::deleteSelectedPreset);

    connect(assocSelectBtn_, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(
            this, QStringLiteral("Select 3D Cutting Head Model"), QString(),
            QStringLiteral("3D Models (*.step *.stp *.igs *.iges *.stl *.brep *.brp);;All Files (*.*)"));
        if (!file.isEmpty()) setAssociated3DFilePath(file);
    });
    connect(assocClearBtn_, &QPushButton::clicked, this, &CuttingHeadParaDialog::clearAssociated3DFilePath);

    connect(exportBtn_, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getSaveFileName(
            this, QStringLiteral("Export Cutting Head Config"), QStringLiteral("cutting-head-config.json"),
            QStringLiteral("Head Config (*.json)"));
        if (file.isEmpty()) return;
        QString err;
        if (!exportConfigToPath(file, &err)) errorLabel_->setText(err);
        else errorLabel_->clear();
    });
    connect(importBtn_, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(
            this, QStringLiteral("Import Cutting Head Config"), QString(),
            QStringLiteral("Head Config (*.json);;All Files (*.*)"));
        if (file.isEmpty()) return;
        QString err;
        if (!importConfigFromPath(file, &err)) errorLabel_->setText(err);
        else errorLabel_->clear();
    });

    connect(confirmBtn_, &QPushButton::clicked, this, [this] {
        QString err;
        if (!validateAllBeforeAccept(&err)) {
            errorLabel_->setText(err);
            return;
        }
        syncWorkingFromCatalog();
        accept();
    });
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);

    centerDialogOnScreen(this, parent);
}

void CuttingHeadParaDialog::rebuildCatalogFromWorking() {
    catalog_ = effectiveCuttingHeadCatalog(working_);
    if (std::none_of(catalog_.begin(), catalog_.end(),
                     [&](const CuttingHeadPreset &p) { return p.name == working_.activeCuttingHeadName; })) {
        working_.activeCuttingHeadName = catalog_.front().name;
    }
}

void CuttingHeadParaDialog::syncWorkingFromCatalog() {
    working_.customHeadPresets.clear();
    working_.builtinAssociated3DFiles.clear();
    if (presetList_) {
        for (int i = 0; i < presetList_->count() && i < static_cast<int>(catalog_.size()); ++i) {
            if (presetList_->item(i)->checkState() == Qt::Checked &&
                !catalog_[static_cast<std::size_t>(i)].name.empty()) {
                working_.activeCuttingHeadName = catalog_[static_cast<std::size_t>(i)].name;
                break;
            }
        }
    }
    for (const auto &p : catalog_) {
        if (p.builtIn) {
            if (!p.associated3DFile.empty()) {
                working_.builtinAssociated3DFiles[p.name] = p.associated3DFile;
            }
        } else {
            CuttingHeadPreset copy = p;
            copy.builtIn = false;
            if (copy.id.empty()) copy.id = "custom-" + copy.name;
            working_.customHeadPresets.push_back(std::move(copy));
        }
    }
    if (std::none_of(catalog_.begin(), catalog_.end(),
                     [&](const CuttingHeadPreset &p) { return p.name == working_.activeCuttingHeadName; })) {
        working_.activeCuttingHeadName = catalog_.front().name;
    }
}

void CuttingHeadParaDialog::refreshPresetList(const QString &selectName) {
    syncingUi_ = true;
    presetList_->clear();
    int targetRow = 0;
    for (int i = 0; i < static_cast<int>(catalog_.size()); ++i) {
        const auto &p = catalog_[static_cast<std::size_t>(i)];
        auto *item = new QListWidgetItem(QString::fromStdString(p.name), presetList_);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        item->setCheckState(p.name == working_.activeCuttingHeadName ? Qt::Checked : Qt::Unchecked);
        if (QString::fromStdString(p.name) == selectName) targetRow = i;
    }
    if (!catalog_.empty()) {
        presetList_->setCurrentRow(targetRow);
    }
    syncingUi_ = false;
    loadSelectedIntoEditor(targetRow);
}

void CuttingHeadParaDialog::loadSelectedIntoEditor(int index) {
    if (index < 0 || index >= static_cast<int>(catalog_.size())) {
        currentIndex_ = -1;
        return;
    }
    currentIndex_ = index;
    const auto &cur = catalog_[static_cast<std::size_t>(index)];
    syncingUi_ = true;
    nameEdit_->setText(QString::fromStdString(cur.name));
    nameEdit_->setReadOnly(cur.builtIn);
    nameEdit_->setEnabled(!cur.builtIn);
    delPresetBtn_->setEnabled(!cur.builtIn);
    assocPathEdit_->setText(QString::fromStdString(cur.associated3DFile));
    diagram_->setPreset(cur);
    rebuildTierTable(cur);
    syncingUi_ = false;
}

void CuttingHeadParaDialog::rebuildTierTable(const CuttingHeadPreset &preset) {
    const QSignalBlocker blocker(tierTable_);
    for (int r = 0; r < tierTable_->rowCount(); ++r) {
        if (QWidget *old = tierTable_->cellWidget(r, 3)) {
            tierTable_->removeCellWidget(r, 3);
            old->hide();
            old->deleteLater();
        }
    }
    tierTable_->clearContents();
    tierTable_->setRowCount(0);
    tierTable_->setRowCount(static_cast<int>(preset.tiers.size()));
    for (int r = 0; r < static_cast<int>(preset.tiers.size()); ++r) {
        const auto &t = preset.tiers[static_cast<std::size_t>(r)];
        const double vals[3]{t.bottomDiaMm, t.topDiaMm, t.heightMm};
        for (int c = 0; c < 3; ++c) {
            auto *item = new QTableWidgetItem(formatHeadDim(vals[c]));
            item->setTextAlignment(Qt::AlignCenter);
            if (preset.builtIn) {
                item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
                item->setForeground(QColor("#475569"));
            } else {
                item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);
            }
            tierTable_->setItem(r, c, item);
        }

        auto *opCell = new QWidget();
        auto *opLay = new QHBoxLayout(opCell);
        opLay->setContentsMargins(4, 1, 4, 1);
        opLay->setSpacing(4);
        auto *plusBtn = new QPushButton(QStringLiteral("+"), opCell);
        plusBtn->setObjectName(QStringLiteral("headTierAdd_%1").arg(r));
        plusBtn->setFixedSize(26, 20);
        plusBtn->setEnabled(!preset.builtIn);
        auto *minusBtn = new QPushButton(QStringLiteral("−"), opCell);
        minusBtn->setObjectName(QStringLiteral("headTierDel_%1").arg(r));
        minusBtn->setFixedSize(26, 20);
        minusBtn->setEnabled(!preset.builtIn && preset.tiers.size() > 1);
        opLay->addStretch(1);
        opLay->addWidget(plusBtn);
        opLay->addWidget(minusBtn);
        opLay->addStretch(1);
        connect(plusBtn, &QPushButton::clicked, this, [this, r] { insertTierAfter(r); });
        connect(minusBtn, &QPushButton::clicked, this, [this, r] { removeTierAt(r); });
        tierTable_->setCellWidget(r, 3, opCell);
    }
}

void CuttingHeadParaDialog::onTierCellEdited(int row, int col) {
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return;
    auto &cur = catalog_[static_cast<std::size_t>(currentIndex_)];
    if (cur.builtIn || row < 0 || row >= static_cast<int>(cur.tiers.size()) || col < 0 || col >= 3) return;
    auto *item = tierTable_->item(row, col);
    if (!item) return;

    bool ok = false;
    const double val = item->text().trimmed().toDouble(&ok);
    auto &tier = cur.tiers[static_cast<std::size_t>(row)];
    double *field = (col == 0) ? &tier.bottomDiaMm : (col == 1 ? &tier.topDiaMm : &tier.heightMm);
    if (!ok || !std::isfinite(val) || val <= 0.0) {
        errorLabel_->setText(QStringLiteral("Tier dimensions must be finite values > 0 mm."));
        const QSignalBlocker blocker(tierTable_);
        item->setText(formatHeadDim(*field));
        return;
    }
    *field = val;
    const QSignalBlocker blocker(tierTable_);
    item->setText(formatHeadDim(val));
    diagram_->setPreset(cur);
    errorLabel_->clear();
}

void CuttingHeadParaDialog::insertTierAfter(int row) {
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return;
    auto &cur = catalog_[static_cast<std::size_t>(currentIndex_)];
    if (cur.builtIn) return;
    const int clamped = std::clamp(row, 0, std::max(0, static_cast<int>(cur.tiers.size()) - 1));
    const CuttingHeadTier ref = cur.tiers.empty() ? CuttingHeadTier{10.0, 14.0, 10.0}
                                                  : cur.tiers[static_cast<std::size_t>(clamped)];
    CuttingHeadTier inserted{ref.bottomDiaMm, ref.bottomDiaMm, 10.0};
    cur.tiers.insert(cur.tiers.begin() + (cur.tiers.empty() ? 0 : clamped + 1), inserted);
    syncingUi_ = true;
    diagram_->setPreset(cur);
    rebuildTierTable(cur);
    syncingUi_ = false;
}

void CuttingHeadParaDialog::removeTierAt(int row) {
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return;
    auto &cur = catalog_[static_cast<std::size_t>(currentIndex_)];
    if (cur.builtIn || cur.tiers.size() <= 1 || row < 0 || row >= static_cast<int>(cur.tiers.size())) return;
    cur.tiers.erase(cur.tiers.begin() + row);
    syncingUi_ = true;
    diagram_->setPreset(cur);
    rebuildTierTable(cur);
    syncingUi_ = false;
}

bool CuttingHeadParaDialog::selectPresetByName(const QString &name) {
    for (int i = 0; i < static_cast<int>(catalog_.size()); ++i) {
        if (QString::fromStdString(catalog_[static_cast<std::size_t>(i)].name) == name) {
            {
                const QSignalBlocker blocker(presetList_);
                presetList_->setCurrentRow(i);
            }
            loadSelectedIntoEditor(i);
            return true;
        }
    }
    return false;
}

bool CuttingHeadParaDialog::setActivePresetByName(const QString &name) {
    for (int i = 0; i < static_cast<int>(catalog_.size()); ++i) {
        if (QString::fromStdString(catalog_[static_cast<std::size_t>(i)].name) == name) {
            working_.activeCuttingHeadName = name.toStdString();
            const QSignalBlocker blocker(presetList_);
            for (int k = 0; k < presetList_->count(); ++k) {
                presetList_->item(k)->setCheckState(k == i ? Qt::Checked : Qt::Unchecked);
            }
            presetList_->setCurrentRow(i);
            loadSelectedIntoEditor(i);
            return true;
        }
    }
    return false;
}

QString CuttingHeadParaDialog::selectedPresetName() const {
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return {};
    return QString::fromStdString(catalog_[static_cast<std::size_t>(currentIndex_)].name);
}

int CuttingHeadParaDialog::tierRowCount() const {
    return tierTable_ ? tierTable_->rowCount() : 0;
}

bool CuttingHeadParaDialog::setTierCellValue(int row, int col, double valueMm) {
    if (!tierTable_ || row < 0 || row >= tierTable_->rowCount() || col < 0 || col >= 3) return false;
    if (currentIndex_ < 0 || catalog_[static_cast<std::size_t>(currentIndex_)].builtIn) return false;
    if (auto *it = tierTable_->item(row, col)) {
        it->setText(formatHeadDim(valueMm));
        return true;
    }
    return false;
}

void CuttingHeadParaDialog::addCustomPreset() {
    int seq = 1;
    std::string candidate;
    do {
        candidate = "Custom_" + std::to_string(seq++);
    } while (std::any_of(catalog_.begin(), catalog_.end(),
                         [&](const CuttingHeadPreset &p) { return p.name == candidate; }));

    CuttingHeadPreset custom;
    custom.id = "custom-" + std::to_string(catalog_.size() + 1);
    custom.name = candidate;
    custom.builtIn = false;
    custom.tiers = {
        {72.0, 72.0, 48.0},
        {34.0, 48.0, 24.0},
        {16.0, 28.0, 18.0},
        {3.2, 8.0, 10.0}
    };
    catalog_.push_back(custom);
    refreshPresetList(QString::fromStdString(custom.name));
}

void CuttingHeadParaDialog::copySelectedPreset() {
    const CuttingHeadPreset base =
        (currentIndex_ >= 0 && currentIndex_ < static_cast<int>(catalog_.size()))
            ? catalog_[static_cast<std::size_t>(currentIndex_)]
            : builtinCuttingHeadPresets().front();
    int seq = 1;
    std::string candidate = base.name + "_copy";
    while (std::any_of(catalog_.begin(), catalog_.end(),
                       [&](const CuttingHeadPreset &p) { return p.name == candidate; })) {
        candidate = base.name + "_copy" + std::to_string(++seq);
    }
    CuttingHeadPreset cloned = base;
    cloned.id = "custom-" + std::to_string(catalog_.size() + 1);
    cloned.name = candidate;
    cloned.builtIn = false;
    catalog_.push_back(cloned);
    refreshPresetList(QString::fromStdString(cloned.name));
}

void CuttingHeadParaDialog::deleteSelectedPreset() {
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return;
    if (catalog_[static_cast<std::size_t>(currentIndex_)].builtIn) return;
    const std::string removedName = catalog_[static_cast<std::size_t>(currentIndex_)].name;
    catalog_.erase(catalog_.begin() + currentIndex_);
    if (working_.activeCuttingHeadName == removedName) {
        working_.activeCuttingHeadName = catalog_.front().name;
    }
    const int nextIdx = std::clamp(currentIndex_ - 1, 0, static_cast<int>(catalog_.size()) - 1);
    refreshPresetList(QString::fromStdString(catalog_[static_cast<std::size_t>(nextIdx)].name));
}

void CuttingHeadParaDialog::setAssociated3DFilePath(const QString &filePath) {
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(catalog_.size())) return;
    catalog_[static_cast<std::size_t>(currentIndex_)].associated3DFile = filePath.trimmed().toStdString();
    assocPathEdit_->setText(filePath.trimmed());
}

void CuttingHeadParaDialog::clearAssociated3DFilePath() {
    setAssociated3DFilePath(QString());
}

bool CuttingHeadParaDialog::exportConfigToPath(const QString &filePath, QString *error) const {
    std::vector<CuttingHeadPreset> customOnly;
    std::map<std::string, std::string> builtinAssoc3D;
    std::string activeName = working_.activeCuttingHeadName;
    if (presetList_) {
        for (int i = 0; i < presetList_->count() && i < static_cast<int>(catalog_.size()); ++i) {
            if (presetList_->item(i)->checkState() == Qt::Checked &&
                !catalog_[static_cast<std::size_t>(i)].name.empty()) {
                activeName = catalog_[static_cast<std::size_t>(i)].name;
                break;
            }
        }
    }
    for (const auto &p : catalog_) {
        if (p.builtIn) {
            if (!p.associated3DFile.empty()) {
                builtinAssoc3D[p.name] = p.associated3DFile;
            }
        } else {
            customOnly.push_back(p);
        }
    }
    const std::string payload = io::writeCuttingHeadConfigJson(customOnly, activeName, builtinAssoc3D);
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = QStringLiteral("Failed to write cutting head config file.");
        return false;
    }
    if (f.write(payload.data(), static_cast<qint64>(payload.size())) != static_cast<qint64>(payload.size())) {
        if (error) *error = QStringLiteral("Incomplete write while exporting cutting head config.");
        return false;
    }
    return true;
}

bool CuttingHeadParaDialog::importConfigFromPath(const QString &filePath, QString *error) {
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open cutting head config file.");
        return false;
    }
    const QByteArray raw = f.readAll();
    std::vector<CuttingHeadPreset> imported;
    std::string importedActive;
    std::map<std::string, std::string> importedBuiltinAssoc3D;
    std::string parseErr;
    if (!io::readCuttingHeadConfigJson(std::string(raw.constData(), static_cast<std::size_t>(raw.size())),
                                       &imported, &importedActive, &parseErr, &importedBuiltinAssoc3D)) {
        if (error) *error = QString::fromStdString(parseErr);
        return false;
    }
    for (auto &[builtinName, assocPath] : importedBuiltinAssoc3D) {
        auto bIt = std::find_if(catalog_.begin(), catalog_.end(),
                                [&](const CuttingHeadPreset &p) { return p.builtIn && p.name == builtinName; });
        if (bIt != catalog_.end()) {
            bIt->associated3DFile = assocPath;
        }
    }
    for (auto &imp : imported) {
        if (isBuiltinCuttingHeadName(imp.name)) continue;
        imp.builtIn = false;
        auto existing = std::find_if(catalog_.begin(), catalog_.end(),
                                     [&](const CuttingHeadPreset &p) { return !p.builtIn && p.name == imp.name; });
        if (existing != catalog_.end()) {
            *existing = imp;
        } else {
            catalog_.push_back(imp);
        }
    }
    if (!importedActive.empty() &&
        std::any_of(catalog_.begin(), catalog_.end(),
                    [&](const CuttingHeadPreset &p) { return p.name == importedActive; })) {
        working_.activeCuttingHeadName = importedActive;
    }
    refreshPresetList(QString::fromStdString(working_.activeCuttingHeadName));
    return true;
}

bool CuttingHeadParaDialog::validateAllBeforeAccept(QString *errorOut) {
    std::set<std::string> seen;
    for (const auto &p : catalog_) {
        std::string vErr;
        if (!validateCuttingHeadPreset(p, &vErr)) {
            if (errorOut) *errorOut = QString::fromStdString(vErr);
            return false;
        }
        if (!p.builtIn && isBuiltinCuttingHeadName(p.name)) {
            if (errorOut) *errorOut = QStringLiteral("Custom preset cannot overwrite built-in head name '%1'.")
                                          .arg(QString::fromStdString(p.name));
            return false;
        }
        if (!seen.insert(p.name).second) {
            if (errorOut) *errorOut = QStringLiteral("Duplicate cutting head preset name '%1'.")
                                          .arg(QString::fromStdString(p.name));
            return false;
        }
    }
    return true;
}

// ============================================================================
// UserParaConfigDialog
// ============================================================================
UserParaConfigDialog::UserParaConfigDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent), controller_(controller), draft_(controller.systemConfig()) {
    setObjectName(QStringLiteral("userParaConfigDialog"));
    setWindowTitle(QStringLiteral("User para config"));
    setModal(true);
    setFixedSize(628, 456);
    setStyleSheet(QStringLiteral(
        "QDialog { background:#f3f4f6; } "
        "QLabel, QCheckBox, QRadioButton, QGroupBox { font:11px 'Segoe UI'; color:#111827; } "
        "QSpinBox, QDoubleSpinBox { background:#ffffff; border:1px solid #9ca3af; padding:2px 6px; font:11px 'Segoe UI'; } "
        "QPushButton { background:#ffffff; border:1px solid #9ca3af; border-radius:2px; padding:4px 10px; font:11px 'Segoe UI'; color:#111827; } "
        "QPushButton:hover { background:#e0f2fe; border-color:#0284c7; } "
        "QTabWidget::pane { border:1px solid #cbd5e1; background:#ffffff; } "
        "QTabBar::tab { background:#e5e7eb; border:1px solid #cbd5e1; padding:6px 14px; font:11px 'Segoe UI'; color:#1e293b; } "
        "QTabBar::tab:selected { background:#ffffff; border-bottom-color:#ffffff; font-weight:bold; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 10, 12, 10);
    root->setSpacing(10);

    tabs_ = new QTabWidget(this);
    tabs_->setObjectName(QStringLiteral("userParaTabs"));

    // --- Tab 0: User preference ---
    auto *prefPage = new QWidget(tabs_);
    auto *prefLay = new QVBoxLayout(prefPage);
    prefLay->setContentsMargins(16, 16, 16, 16);
    auto *prefGroup = new QGroupBox(QStringLiteral("User preference"), prefPage);
    auto *prefGrid = new QGridLayout(prefGroup);
    prefGrid->setContentsMargins(18, 18, 18, 18);
    prefGrid->setHorizontalSpacing(24);
    prefGrid->setVerticalSpacing(16);

    thicknessDiffCheck_ = new QCheckBox(QStringLiteral("Part thickness differentiation"), prefGroup);
    thicknessDiffCheck_->setObjectName(QStringLiteral("userPrefThicknessDiff"));
    prefGrid->addWidget(thicknessDiffCheck_, 0, 0, 1, 3);

    prefGrid->addWidget(new QLabel(QStringLiteral("Circle expression"), prefGroup), 1, 0);
    auto *circleGroup = new QButtonGroup(prefGroup);
    circleDiaRadio_ = new QRadioButton(QStringLiteral("Dia"), prefGroup);
    circleDiaRadio_->setObjectName(QStringLiteral("userPrefCircleDia"));
    circleRadiusRadio_ = new QRadioButton(QStringLiteral("Radius"), prefGroup);
    circleRadiusRadio_->setObjectName(QStringLiteral("userPrefCircleRadius"));
    circleGroup->addButton(circleDiaRadio_);
    circleGroup->addButton(circleRadiusRadio_);
    prefGrid->addWidget(circleDiaRadio_, 1, 1);
    prefGrid->addWidget(circleRadiusRadio_, 1, 2);

    prefGrid->addWidget(new QLabel(QStringLiteral("System unit"), prefGroup), 2, 0);
    auto *unitGroup = new QButtonGroup(prefGroup);
    unitMetricRadio_ = new QRadioButton(QStringLiteral("Metric"), prefGroup);
    unitMetricRadio_->setObjectName(QStringLiteral("userPrefUnitMetric"));
    unitImperialRadio_ = new QRadioButton(QStringLiteral("Imperial"), prefGroup);
    unitImperialRadio_->setObjectName(QStringLiteral("userPrefUnitImperial"));
    unitGroup->addButton(unitMetricRadio_);
    unitGroup->addButton(unitImperialRadio_);
    prefGrid->addWidget(unitMetricRadio_, 2, 1);
    prefGrid->addWidget(unitImperialRadio_, 2, 2);
    prefGrid->setColumnStretch(3, 1);

    prefLay->addWidget(prefGroup);
    prefLay->addStretch(1);
    tabs_->addTab(prefPage, QStringLiteral("User preference"));

    // --- Tab 1: Algorithm accuracy ---
    auto *accPage = new QWidget(tabs_);
    auto *accLay = new QVBoxLayout(accPage);
    accLay->setContentsMargins(16, 16, 16, 16);
    auto *accGroup = new QGroupBox(QStringLiteral("Algorithm accuracy"), accPage);
    auto *accGrid = new QGridLayout(accGroup);
    accGrid->setContentsMargins(16, 18, 16, 18);
    accGrid->setHorizontalSpacing(14);
    accGrid->setVerticalSpacing(14);

    accGrid->addWidget(new QLabel(QStringLiteral("Points count for non-line segment"), accGroup), 0, 0);
    nonLinePointsSpin_ = new QSpinBox(accGroup);
    nonLinePointsSpin_->setObjectName(QStringLiteral("userAccNonLinePoints"));
    nonLinePointsSpin_->setRange(8, 2000);
    nonLinePointsSpin_->setFixedWidth(108);
    accGrid->addWidget(nonLinePointsSpin_, 0, 1);
    auto *note1 = new QLabel(QStringLiteral("*Take effect on new imported files"), accGroup);
    note1->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    accGrid->addWidget(note1, 0, 2);

    accGrid->addWidget(new QLabel(QStringLiteral("Curve point angle"), accGroup), 1, 0);
    curveAngleSpin_ = new QDoubleSpinBox(accGroup);
    curveAngleSpin_->setObjectName(QStringLiteral("userAccCurveAngle"));
    curveAngleSpin_->setRange(0.1, 45.0);
    curveAngleSpin_->setDecimals(2);
    curveAngleSpin_->setSingleStep(0.5);
    curveAngleSpin_->setSuffix(QStringLiteral(" °"));
    curveAngleSpin_->setFixedWidth(108);
    accGrid->addWidget(curveAngleSpin_, 1, 1);
    auto *note2 = new QLabel(QStringLiteral("*Take effect on new imported files"), accGroup);
    note2->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    accGrid->addWidget(note2, 1, 2);

    accGrid->addWidget(new QLabel(QStringLiteral("Identical co-edge accuracy"), accGroup), 2, 0);
    identicalCoEdgeSpin_ = new QDoubleSpinBox(accGroup);
    identicalCoEdgeSpin_->setObjectName(QStringLiteral("userAccIdenticalCoEdge"));
    identicalCoEdgeSpin_->setRange(0.001, 50.0);
    identicalCoEdgeSpin_->setDecimals(3);
    identicalCoEdgeSpin_->setSingleStep(0.05);
    identicalCoEdgeSpin_->setSuffix(QStringLiteral(" mm"));
    identicalCoEdgeSpin_->setFixedWidth(108);
    accGrid->addWidget(identicalCoEdgeSpin_, 2, 1);

    accGrid->addWidget(new QLabel(QStringLiteral("Island co-edge accuracy"), accGroup), 3, 0);
    islandCoEdgeSpin_ = new QDoubleSpinBox(accGroup);
    islandCoEdgeSpin_->setObjectName(QStringLiteral("userAccIslandCoEdge"));
    islandCoEdgeSpin_->setRange(0.001, 50.0);
    islandCoEdgeSpin_->setDecimals(3);
    islandCoEdgeSpin_->setSingleStep(0.05);
    islandCoEdgeSpin_->setSuffix(QStringLiteral(" mm"));
    islandCoEdgeSpin_->setFixedWidth(108);
    accGrid->addWidget(islandCoEdgeSpin_, 3, 1);

    accGrid->addWidget(new QLabel(QStringLiteral("Min co-edge accuracy"), accGroup), 4, 0);
    minCoEdgeSpin_ = new QDoubleSpinBox(accGroup);
    minCoEdgeSpin_->setObjectName(QStringLiteral("userAccMinCoEdge"));
    minCoEdgeSpin_->setRange(0.01, 200.0);
    minCoEdgeSpin_->setDecimals(2);
    minCoEdgeSpin_->setSingleStep(0.5);
    minCoEdgeSpin_->setSuffix(QStringLiteral(" mm"));
    minCoEdgeSpin_->setFixedWidth(108);
    accGrid->addWidget(minCoEdgeSpin_, 4, 1);

    accLay->addWidget(accGroup);
    accLay->addStretch(1);
    tabs_->addTab(accPage, QStringLiteral("Algorithm accuracy"));

    // --- Tab 2: Pre-cut check ---
    auto *precutPage = new QWidget(tabs_);
    auto *precutLay = new QVBoxLayout(precutPage);
    precutLay->setContentsMargins(16, 16, 16, 16);
    auto *precutGroup = new QGroupBox(QStringLiteral("Pre-cut check"), precutPage);
    auto *precutV = new QVBoxLayout(precutGroup);
    precutV->setContentsMargins(18, 20, 18, 20);
    precutV->setSpacing(14);

    auto *checkRow = new QHBoxLayout;
    checkRow->setSpacing(12);
    simInterferenceCheck_ = new QCheckBox(QStringLiteral("Simulate detection of cutting head interference"), precutGroup);
    simInterferenceCheck_->setObjectName(QStringLiteral("userPrecutSimInterference"));
    headConfigBtn_ = new QPushButton(QStringLiteral("Cutting head config"), precutGroup);
    headConfigBtn_->setObjectName(QStringLiteral("userPrecutHeadConfigBtn"));
    headConfigBtn_->setFixedSize(148, 28);
    checkRow->addWidget(simInterferenceCheck_);
    checkRow->addStretch(1);
    checkRow->addWidget(headConfigBtn_);
    precutV->addLayout(checkRow);

    activeHeadSummaryLabel_ = new QLabel(precutGroup);
    activeHeadSummaryLabel_->setObjectName(QStringLiteral("userPrecutActiveHeadLabel"));
    activeHeadSummaryLabel_->setStyleSheet(QStringLiteral("color:#334155; font:11px 'Segoe UI';"));
    precutV->addWidget(activeHeadSummaryLabel_);

    precutLay->addWidget(precutGroup);
    precutLay->addStretch(1);
    tabs_->addTab(precutPage, QStringLiteral("Pre-cut check"));

    root->addWidget(tabs_, 1);

    auto *footer = new QHBoxLayout;
    footer->setSpacing(8);
    errorLabel_ = new QLabel(this);
    errorLabel_->setObjectName(QStringLiteral("userParaErrorLabel"));
    errorLabel_->setStyleSheet(QStringLiteral("color:#dc2626; font:11px 'Segoe UI';"));
    footer->addWidget(errorLabel_, 1);

    confirmBtn_ = new QPushButton(QStringLiteral("Confirm"), this);
    confirmBtn_->setObjectName(QStringLiteral("userParaConfirmBtn"));
    confirmBtn_->setFixedSize(88, 30);
    cancelBtn_ = new QPushButton(QStringLiteral("Cancel"), this);
    cancelBtn_->setObjectName(QStringLiteral("userParaCancelBtn"));
    cancelBtn_->setFixedSize(88, 30);
    footer->addWidget(confirmBtn_);
    footer->addWidget(cancelBtn_);
    root->addLayout(footer);

    loadFromDraft();

    connect(headConfigBtn_, &QPushButton::clicked, this, &UserParaConfigDialog::openCuttingHeadConfigModal);
    connect(confirmBtn_, &QPushButton::clicked, this, [this] {
        pullControlsIntoDraft();
        QString err;
        if (!controller_.setSystemConfig(draft_, &err)) {
            errorLabel_->setText(err);
            return;
        }
        accept();
    });
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);

    centerDialogOnScreen(this, parent);
}

void UserParaConfigDialog::loadFromDraft() {
    thicknessDiffCheck_->setChecked(draft_.partThicknessDifferentiation);
    circleDiaRadio_->setChecked(draft_.circleExpression == CircleExpressionMode::Diameter);
    circleRadiusRadio_->setChecked(draft_.circleExpression == CircleExpressionMode::Radius);
    unitMetricRadio_->setChecked(draft_.systemUnit == SystemUnitMode::Metric);
    unitImperialRadio_->setChecked(draft_.systemUnit == SystemUnitMode::Imperial);

    nonLinePointsSpin_->setValue(draft_.accuracy.nonLineSegmentPoints);
    curveAngleSpin_->setValue(draft_.accuracy.curvePointAngleDeg);
    identicalCoEdgeSpin_->setValue(draft_.accuracy.identicalCoEdgeAccuracyMm);
    islandCoEdgeSpin_->setValue(draft_.accuracy.islandCoEdgeAccuracyMm);
    minCoEdgeSpin_->setValue(draft_.accuracy.minCoEdgeAccuracyMm);

    simInterferenceCheck_->setChecked(draft_.simulateHeadInterference);
    const auto activePreset = resolveActiveCuttingHeadPreset(draft_);
    activeHeadSummaryLabel_->setText(
        QStringLiteral("Active cutting head: %1 (%2 tiers, total height %3 mm)")
            .arg(QString::fromStdString(activePreset.name))
            .arg(activePreset.tiers.size())
            .arg(formatHeadDim(cuttingHeadTotalHeightMm(activePreset))));
}

void UserParaConfigDialog::pullControlsIntoDraft() {
    draft_.partThicknessDifferentiation = thicknessDiffCheck_->isChecked();
    draft_.circleExpression = circleRadiusRadio_->isChecked()
                                  ? CircleExpressionMode::Radius
                                  : CircleExpressionMode::Diameter;
    draft_.systemUnit = unitImperialRadio_->isChecked()
                            ? SystemUnitMode::Imperial
                            : SystemUnitMode::Metric;
    draft_.accuracy.nonLineSegmentPoints = nonLinePointsSpin_->value();
    draft_.accuracy.curvePointAngleDeg = curveAngleSpin_->value();
    draft_.accuracy.identicalCoEdgeAccuracyMm = identicalCoEdgeSpin_->value();
    draft_.accuracy.islandCoEdgeAccuracyMm = islandCoEdgeSpin_->value();
    draft_.accuracy.minCoEdgeAccuracyMm = minCoEdgeSpin_->value();
    draft_.simulateHeadInterference = simInterferenceCheck_->isChecked();
}

SystemConfig UserParaConfigDialog::stagedConfig() const {
    UserParaConfigDialog *self = const_cast<UserParaConfigDialog *>(this);
    self->pullControlsIntoDraft();
    return self->draft_;
}

void UserParaConfigDialog::openCuttingHeadConfigModal() {
    pullControlsIntoDraft();
    CuttingHeadParaDialog headDlg(draft_, this);
    if (headDlg.exec() == QDialog::Accepted) {
        const auto res = headDlg.resultConfig();
        draft_.activeCuttingHeadName = res.activeCuttingHeadName;
        draft_.customHeadPresets = res.customHeadPresets;
        draft_.builtinAssociated3DFiles = res.builtinAssociated3DFiles;
        loadFromDraft();
    }
}

// ============================================================================
// AboutTubekitDialog
// ============================================================================
AboutTubekitDialog::AboutTubekitDialog(QWidget *parent) : QDialog(parent) {
    setObjectName(QStringLiteral("aboutTubekitDialog"));
    setWindowTitle(QStringLiteral("About Tubekit"));
    setModal(true);
    setFixedSize(646, 430);
    setStyleSheet(QStringLiteral(
        "QDialog { background:#f3f4f6; } "
        "QLabel { font:11px 'Segoe UI'; color:#111827; } "
        "QPlainTextEdit { background:#f3f4f6; border:1px solid #9ca3af; font:11px 'Segoe UI'; color:#111827; padding:6px; } "
        "QPushButton { background:#ffffff; border:1px solid #0284c7; border-radius:2px; padding:3px 12px; font:11px 'Segoe UI'; color:#111827; } "
        "QPushButton:hover { background:#e0f2fe; }"));

    auto *cols = new QHBoxLayout(this);
    cols->setContentsMargins(12, 12, 14, 12);
    cols->setSpacing(16);

    cols->addWidget(new TubeKitAboutEmblem(this), 0, Qt::AlignTop);

    auto *rightCol = new QVBoxLayout;
    rightCol->setSpacing(12);

    auto *titleLbl = new QLabel(QStringLiteral("Tube cutting CAM software-TubeKit (4-Axis Edition)"), this);
    titleLbl->setObjectName(QStringLiteral("aboutTitleLabel"));
    titleLbl->setStyleSheet(QStringLiteral("font:12px 'Segoe UI'; color:#0f172a;"));
    rightCol->addWidget(titleLbl);

    auto *verLbl = new QLabel(
        QStringLiteral("Version 2.0.0.53437 · Build r63"), this);
    verLbl->setObjectName(QStringLiteral("aboutVersionLabel"));
    rightCol->addWidget(verLbl);

    auto *rightsLbl = new QLabel(QStringLiteral("All rights reserved"), this);
    rightCol->addWidget(rightsLbl);

    auto *kinLbl = new QLabel(
        QStringLiteral("Strict 4-Axis XYZA Rotary Tube CAM (ADR-001 · OCCT + Qt 6)"), this);
    kinLbl->setObjectName(QStringLiteral("aboutKinematicsLabel"));
    rightCol->addWidget(kinLbl);

    auto *descBox = new QPlainTextEdit(this);
    descBox->setObjectName(QStringLiteral("aboutDescriptionBox"));
    descBox->setReadOnly(true);
    descBox->setPlainText(QStringLiteral(
        "It's used to auto extract STP 3D file info and auto generate processing code of NC tube cutter.\n\n"
        "• Part Authoring & Import: Standard tubes, Profile steel (Angle/Channel/H-Beam/C/T/Flat), "
        "Smart 3D Draw Part, 2D DXF Wrapping, Railing & Stair BOM, STEP/EEDF/LTCP G3 authoring.\n"
        "• Special Process & Anti-Collision: Intersect hole, Inner contour, Weldseam, Splicing, "
        "13-tool Part Correction, Multi-tier Cutting Head Presets (PC-12..13).\n"
        "• Nesting, Simulation & Quotation Reports: Identical/Island co-edge, 4-Axis XYZA Sim, "
        "Quotation pricing calculator, User templates, Excel (.xlsx), Vector PDF & Print."));
    rightCol->addWidget(descBox, 1);

    auto *footer = new QHBoxLayout;
    footer->addStretch(1);
    auto *confirmBtn = new QPushButton(QStringLiteral("Confirm"), this);
    confirmBtn->setObjectName(QStringLiteral("aboutConfirmBtn"));
    confirmBtn->setFixedSize(84, 26);
    connect(confirmBtn, &QPushButton::clicked, this, &QDialog::accept);
    footer->addWidget(confirmBtn);
    rightCol->addLayout(footer);

    cols->addLayout(rightCol, 1);

    centerDialogOnScreen(this, parent);
}

} // namespace ltc
