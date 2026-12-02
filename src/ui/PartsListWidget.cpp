#include "PartsListWidget.h"
#include "LayerReviewFixture.h"
#include "LayerContextWidget.h"
#include "LibraryCheckBox.h"
#include <QMenu>
#include <QEvent>
#include <QMap>
#include <QPainter>
#include <QFontMetricsF>
#include <QScrollBar>
#include <QStyle>
#include <algorithm>
#include <unordered_map>
#include <core/tube_document.h>
#include <core/result_workflow.h>
#include <core/tolerances.h>
namespace ltc {
namespace {
std::unordered_map<std::string, std::int64_t> computePlacedDemandMap(const LayerProject &project) {
    std::unordered_map<std::string, std::int64_t> placedByPart;
    for (const auto &result : project.results) {
        const std::int64_t mult = result.stock ? result.stock->repeats : 1;
        if (result.placementItems.empty() && result.partIds.size() == 1) {
            placedByPart[result.partIds.front()] += static_cast<std::int64_t>(result.placements) * mult;
        } else {
            for (const auto &pid : result.partIds) {
                placedByPart[pid] += mult;
            }
        }
    }
    return placedByPart;
}

const QPixmap &cachedLibraryPartThumbnail() {
    static QPixmap thumb;
    if (thumb.isNull()) {
        thumb = QPixmap(62, 60);
        thumb.fill(Qt::transparent);
        QPainter p(&thumb);
        p.setRenderHint(QPainter::Antialiasing);
        // Frozen HTML uses the platform Cambria Math U+25D2 glyph, not a
        // tube-geometry thumbnail. Rotate its 62x50 line box about its center.
        QFont f("Cambria Math");
        f.setPixelSize(50);
        f.setHintingPreference(QFont::PreferVerticalHinting);
        const QFontMetricsF metrics(f);
        // Chromium's primary Segoe line metrics place the fallback glyph 3px
        // right / 5px down from a Cambria-only centered line (measured R02).
        p.translate(34, 35);
        p.rotate(-28);
        p.translate(-31, -25);
        p.setFont(f);
        p.setPen(QColor("#9371c4"));
        p.drawText(QPointF(0, (50 - metrics.height()) / 2 + metrics.ascent()), QStringLiteral("\u25d2"));
    }
    return thumb;
}
// Keep live QLabel text/accessibility and the inherited palette, with the
// explicit 15px browser line box and fractional glyph origin used in R02.
class LibraryText final : public QLabel {
public:
    LibraryText(const QString& text, QWidget* parent) : QLabel(text,parent) {
        setTextFormat(Qt::PlainText);
        setFixedHeight(15);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        QFont f=font();f.setHintingPreference(QFont::PreferVerticalHinting);
        const QFontMetricsF metrics(f);
        p.setFont(f);p.setPen(palette().color(QPalette::WindowText));
        p.drawText(QPointF(.25,(height()-metrics.height())/2+metrics.ascent()-.25),text());
    }
};
// Preserve QScrollBar hit testing/keyboard behavior; draw only the scoped end
// markers missing from the stylesheet-based scrollbar.
class ContextScrollBar final : public QScrollBar {
public:
    explicit ContextScrollBar(QWidget* parent) : QScrollBar(Qt::Vertical,parent) {}
protected:
    void paintEvent(QPaintEvent* event) override {
        QScrollBar::paintEvent(event);
        QPainter p(this);p.setPen(Qt::NoPen);p.setBrush(QColor("#8b8b8b"));
        const qreal x=width()/2.;
        p.drawPolygon(QPolygonF({{x-4,10},{x+5,10},{x+.5,5}}));
        p.drawPolygon(QPolygonF({{x-4,qreal(height()-12)},{x+5,qreal(height()-12)},{x+.5,qreal(height()-7)}}));
    }
};
}
PartsListWidget::PartsListWidget(QWidget *parent) : QWidget(parent) {
    auto *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 1, 0);
    main->setSpacing(0);
    setStyleSheet("QWidget#camLibrary {background:#F1F5F9;border-right:1px solid #CBD5E1;} "
                  "QLabel {border:0;background:transparent;color:#1E3A8A;font:11px 'Segoe UI';} "
                  "QWidget#partRow {background:#FFFFFF;border-bottom:1px solid #E2E8F0;} "
                  "QWidget#partRow[currentRow=\"true\"] {background:#EFF6FF;border-left:3px solid #2563EB;border-bottom:1px solid #BFDBFE;} "
                  "QWidget#partRow QSpinBox {background:#FFFFFF;border:1px solid #CBD5E1;border-radius:3px;font-size:11px;padding:2px 4px;}");
    miniToolbar_ = new QWidget(this);
    miniToolbar_->setObjectName("partTools");
    miniToolbar_->setFixedHeight(36);
    miniToolbar_->setStyleSheet("background:#E2E8F0;border-bottom:1px solid #CBD5E1;");
    auto *tools = new QHBoxLayout(miniToolbar_);
    tools->setContentsMargins(3, 0, 3, 0);
    tools->setSpacing(4);
    auto tool = [&](const QString &text, const QString &tip, bool enabled) {
        auto *b = new QToolButton(miniToolbar_);
        b->setText(text);
        b->setToolTip(tip);
        b->setEnabled(enabled);
        b->setFixedSize(31, 31);
        b->setStyleSheet("QToolButton {border:0;background:transparent;font-size:24px;color:#12385e;} "
                         "QToolButton:disabled {color:#aaa;}");
        tools->addWidget(b);
        return b;
    };
    auto *add = tool(QStringLiteral("+ \u25be"), "Add part", true);
    add->setFixedSize(44, 31);
    add->setStyleSheet(
        "QToolButton {border:1px solid transparent;background:transparent;font:bold 16px 'Segoe UI';color:#16a34a;padding:0 2px;} "
        "QToolButton:hover {background:#e2e8f0;border-color:#cbd5e1;border-radius:2px;}");
    add->setObjectName("addPart");
    add->setToolTip("Add part");
    connect(add, &QToolButton::clicked, this, &PartsListWidget::addMenuRequested);
    tool(QStringLiteral("\u2212"), "Remove part — unavailable", false);
    auto *stock = manualStockTool_ = tool("", "New stock", false);
    stock->setObjectName("newManualStock");
    stock->setAccessibleName("New stock");
    connect(stock,&QToolButton::clicked,this,[this] {
        emit manualStockRequested(manualStockTool_->property("partId").toString());
    });
    stock->setFixedWidth(36);
    stock->setStyleSheet("border:0;background:transparent;font-size:24px;color:#ff7b00;");
    // Chromium resolves U+25B0 to Cambria Math; Qt's automatic fallback is smaller.
    auto *stockGlyph = new QLabel(QStringLiteral("\u25b0"), stock);
    stockGlyph->setGeometry(2, 1, 25, 31);
    stockGlyph->setAttribute(Qt::WA_TransparentForMouseEvents);
    stockGlyph->setStyleSheet("font:24px 'Cambria Math';color:#ff7b00;background:transparent;border:0;");
    // The approved stock glyph has a separate 12px suffix, not a 24px '+'.
    auto *stockPlus = new QLabel("+", stock);
    stockPlus->setGeometry(26, 10, 10, 16);
    stockPlus->setAttribute(Qt::WA_TransparentForMouseEvents);
    stockPlus->setStyleSheet("font:12px 'Segoe UI';color:#ff7b00;background:transparent;border:0;");
    auto *result = placeTool_ = tool("", "Place one checked part in current stock", false);
    result->setObjectName("placeCheckedPart");
    result->setAccessibleName("Place part");
    connect(result,&QToolButton::clicked,this,[this] {
        emit placeCurrentRequested(placeTool_->property("resultId").toString());
    });
    result->setFixedWidth(48);
    auto *resultGlyph = new QLabel(QStringLiteral("\u25b0"), result);
    resultGlyph->setGeometry(2, 3, 25, 31);
    resultGlyph->setAttribute(Qt::WA_TransparentForMouseEvents);
    resultGlyph->setStyleSheet("font:24px 'Cambria Math';color:#aaa;background:transparent;border:0;");
    auto *resultArrow = new QLabel(QStringLiteral("\u2192"), result);
    resultArrow->setGeometry(25, -1, 23, 31);
    resultArrow->setAttribute(Qt::WA_TransparentForMouseEvents);
    resultArrow->setStyleSheet("font:24px 'Segoe UI';color:#aaa;background:transparent;border:0;");
    tools->addStretch();
    main->addWidget(miniToolbar_);
    setupHasPartsState();
    connect(context_,&LayerContextWidget::manualStockRequested,this,&PartsListWidget::manualStockRequested);
    connect(context_,&LayerContextWidget::placeCurrentRequested,this,&PartsListWidget::placeCurrentRequested);
    main->addWidget(partsContainer_, 1);
    auto *footer = new QWidget(this);
    footer->setObjectName("libraryFooter");
    footer->setFixedHeight(26);
    auto *fl = new QHBoxLayout(footer);
    fl->setContentsMargins(2, 0, 2, 0);
    fl->setSpacing(3);
    main->addWidget(footer);
    showEmptyState();
}
namespace {
QIcon makeAddEntryIcon(int index) {
    QPixmap pm(22, 22);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    switch (index) {
    case 0: { // Add from file: orange 3D I-beam
        p.setPen(QPen(QColor("#c2410c"), 1.3));
        p.setBrush(QColor("#fb923c"));
        p.drawPolygon(QPolygonF{{3, 5}, {15, 2}, {19, 5}, {7, 8}});
        p.drawRect(QRectF(8, 7, 5, 10));
        p.drawPolygon(QPolygonF{{3, 17}, {15, 14}, {19, 17}, {7, 20}});
        break;
    }
    case 1: { // Add standard part: 4 colorful section shapes
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#16a34a"), 1.8));
        p.drawRect(QRectF(2.5, 2.5, 7, 7));
        p.setPen(QPen(QColor("#2563eb"), 1.8));
        p.drawEllipse(QRectF(12, 2.5, 7.5, 7.5));
        p.setPen(QPen(QColor("#dc2626"), 1.8));
        p.drawRoundedRect(QRectF(2, 13, 8.5, 6), 3, 3);
        p.setPen(QPen(QColor("#ea580c"), 1.8));
        p.drawPolygon(QPolygonF{{13, 19}, {13, 12.5}, {19.5, 19}});
        break;
    }
    case 2: { // Add wrapping part: grey cylinder + green wrap helix
        p.setPen(QPen(QColor("#64748b"), 1.3));
        p.setBrush(QColor("#cbd5e1"));
        p.drawRoundedRect(QRectF(5, 2.5, 12, 17), 3, 3);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#16a34a"), 2.0));
        p.drawArc(QRectF(4.5, 5, 13, 6), -20 * 16, 200 * 16);
        p.drawArc(QRectF(4.5, 11, 13, 6), 160 * 16, 200 * 16);
        break;
    }
    case 3: { // Draw part: yellow CAD pencil
        p.translate(11, 11);
        p.rotate(-38);
        p.setPen(QPen(QColor("#b45309"), 1.2));
        p.setBrush(QColor("#facc15"));
        p.drawRect(QRectF(-3, -7, 6, 11));
        p.setBrush(QColor("#fde68a"));
        p.drawPolygon(QPolygonF{{-3, 4}, {3, 4}, {0, 9}});
        p.setBrush(QColor("#ef4444"));
        p.drawRect(QRectF(-3, -9.5, 6, 2.5));
        break;
    }
    case 4: { // Add railing part: blue railing fence
        p.setPen(QPen(QColor("#1d4ed8"), 1.6));
        p.drawLine(2, 5, 20, 5);
        p.drawLine(2, 17, 20, 17);
        for (int x : {4, 9, 14, 18}) p.drawLine(x, 5, x, 19);
        break;
    }
    case 5: { // Quick create part: red lightning bolt
        p.setPen(QPen(QColor("#b91c1c"), 1.1));
        p.setBrush(QColor("#ef4444"));
        p.drawPolygon(QPolygonF{{12, 2}, {5, 12}, {10.5, 12}, {8.5, 20}, {17, 9.5}, {11.5, 9.5}});
        break;
    }
    default: { // Dismantling of stair railings: stepped blue stair rail
        p.setPen(QPen(QColor("#0284c7"), 1.6));
        p.drawLine(3, 15, 19, 5);
        p.drawLine(5, 15, 5, 19);
        p.drawLine(11, 10, 11, 16);
        p.drawLine(17, 6, 17, 13);
        p.drawPolyline(QPolygonF{{3, 19}, {9, 19}, {9, 16}, {15, 16}, {15, 13}, {20, 13}});
        break;
    }
    }
    return QIcon(pm);
}
} // namespace
void PartsListWidget::setupEmptyState() {
    emptyState_ = new QWidget(partsContainer_);
    emptyState_->setObjectName("emptyPartsPanel");
    auto *layout = new QVBoxLayout(emptyState_);
    layout->setContentsMargins(10, 4, 10, 4);
    layout->setSpacing(4);
    auto *heading = new QLabel("No parts added. Please select:", emptyState_);
    heading->setObjectName("emptyPartsHeading");
    heading->setFixedHeight(22);
    heading->setStyleSheet("font:12px 'Segoe UI';color:#222;");
    layout->addWidget(heading);
    const QStringList labels{"Add from file",
                             "Add standard part",
                             "Add wrapping part",
                             "Draw part",
                             "Add railing part",
                             "Quick create part",
                             "Dismantling of stair railings"};
    for (int i = 0; i < labels.size(); ++i) {
        auto *b = new QPushButton(labels[i], emptyState_);
        b->setObjectName(QString("emptyAddBtn%1").arg(i));
        b->setIcon(makeAddEntryIcon(i));
        b->setIconSize(QSize(22, 22));
        b->setFixedHeight(35);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(
            "QPushButton {background:#FFFFFF;border:1px solid #CBD5E1;border-radius:5px;color:#0F172A;"
            "font:500 12px 'Segoe UI';text-align:left;padding-left:12px;} "
            "QPushButton:hover {background:#EFF6FF;border-color:#2563EB;color:#1D4ED8;}");
        if (i == 0)
            connect(b, &QPushButton::clicked, this, &PartsListWidget::addFromFileRequested);
        else if (i == 1)
            connect(b, &QPushButton::clicked, this, &PartsListWidget::standardPartRequested);
        else if (i == 2)
            connect(b, &QPushButton::clicked, this, &PartsListWidget::wrappingPartRequested);
        else if (i == 3)
            connect(b, &QPushButton::clicked, this, &PartsListWidget::drawPartRequested);
        else if (i == 4)
            connect(b, &QPushButton::clicked, this, &PartsListWidget::railingPartRequested);
        else if (i == 5)
            connect(b, &QPushButton::clicked, this, &PartsListWidget::quickCreateRequested);
        else
            connect(b, &QPushButton::clicked, this, &PartsListWidget::stairRailingRequested);
        layout->addWidget(b);
    }
}
void PartsListWidget::setupHasPartsState() {
    partsContainer_ = new QWidget(this);
    auto *layout = new QVBoxLayout(partsContainer_);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    setupEmptyState();
    layout->addWidget(emptyState_);
    // Legacy one-document state, without pretending these rows form a new project model.
    scrollArea_ = new QScrollArea(partsContainer_);
    scrollArea_->setObjectName("partList");
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setStyleSheet("QScrollArea {background:white;border:0;}");
    layout->addWidget(scrollArea_);
    summary_ = new QLabel(partsContainer_);
    summary_->setFixedHeight(35);
    summary_->setStyleSheet("padding:10px;font-size:10px;color:#666;");
    layout->addWidget(summary_);
    checksRow_ = new QWidget(partsContainer_);
    checksRow_->setFixedHeight(31);
    auto *checkLayout = new QHBoxLayout(checksRow_);
    checkLayout->setContentsMargins(10, 3, 10, 3);
    checkLayout->setSpacing(6);
    for (bool checked : {true, false}) {
        auto *b = new QPushButton(checked ? "Check all parts" : "Uncheck all", checksRow_);
        b->setStyleSheet("font-size:10px;background:white;border:1px solid #aaa;padding:5px;");
        connect(b, &QPushButton::clicked, this, [this, checked] {
            for (auto &row : items_)
                row.includeCheck->setChecked(checked);
        });
        checkLayout->addWidget(b);
    }
    checkLayout->addStretch();
    layout->addWidget(checksRow_);
    auto *contextScroll = new QScrollArea(partsContainer_);
    contextScroll_ = contextScroll;
    contextScroll->setObjectName("currentContext");
    contextScroll->setWidgetResizable(true);
    contextScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    contextScroll->setStyleSheet(
        "QScrollArea {border:1px solid #CBD5E1;border-radius:4px;background:#FFFFFF;} "
        + globalIndustrialScrollbarAndTooltipQss());
    context_ = new LayerContextWidget(contextScroll);
    connect(context_, &LayerContextWidget::exportCurrentRequested,
            this, &PartsListWidget::exportCurrentResultRequested);
    connect(context_, &LayerContextWidget::sortCurrentRequested,
            this, &PartsListWidget::sortCurrentResultRequested);
    contextScroll->setWidget(context_);
    auto *inset = new QHBoxLayout;
    inset->setContentsMargins(10, 6, 10, 6);
    inset->addWidget(contextScroll);
    layout->addLayout(inset, 1);
}
void PartsListWidget::showEmptyState() {
    emptyState_->show();
    partsContainer_->show();
    scrollArea_->hide();
    scrollArea_->setFixedHeight(0);
    summary_->hide();
    if (checksRow_) checksRow_->hide();
    activeIndex_ = -1;
    summary_->setText("0 types · demand and stock repeats are separate.");
    if (contextScroll_) {
        contextScroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        contextScroll_->setMaximumHeight(58);
        contextScroll_->setStyleSheet("QScrollArea {border:1px dashed #CBD5E1;border-radius:4px;background:#F8FAFC;}");
    }
    context_->setContext(LayerProject{},LayerWorkspace{},false);
}
void PartsListWidget::showHasPartsState() {
    emptyState_->hide();
    partsContainer_->show();
    scrollArea_->show();
    summary_->show();
    if (checksRow_) checksRow_->show();
    if (contextScroll_) {
        contextScroll_->setMaximumHeight(QWIDGETSIZE_MAX);
        contextScroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        contextScroll_->setStyleSheet(
            "QScrollArea {border:1px solid #CBD5E1;border-radius:4px;background:#FFFFFF;} "
            + globalIndustrialScrollbarAndTooltipQss());
    }
}
void PartsListWidget::resetRows() {
    items_.clear();
    originalOrder_.clear();
    if (auto *old = scrollArea_->takeWidget())
        old->deleteLater();
    listContent_ = new QWidget;
    auto *l = new QVBoxLayout(listContent_);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(0);
    scrollArea_->setWidget(listContent_);
}
void PartsListWidget::clearParts() {
    reviewPresentation_ = false;
    resetRows();
    activeIndex_ = -1;
    showEmptyState();
}
void PartsListWidget::addRow(const QString &name, const QString &description, int demand, bool checked,
                             bool current, const QString &smartEditPartId) {
    PartItem row;
    row.widget = new QWidget(listContent_);
    row.widget->setObjectName("partRow");
    row.widget->setFixedHeight(105);
    row.widget->setAttribute(Qt::WA_StyledBackground, true);
    row.widget->setProperty("currentRow", current);
    auto *line = new QHBoxLayout(row.widget);
    line->setContentsMargins(10, 10, 10, 10);
    line->setSpacing(6);
    row.includeCheck = new LibraryCheckBox(row.widget);
    row.includeCheck->setChecked(checked);
    connect(row.includeCheck,&QCheckBox::toggled,this,[this]{emit checkedPartsChanged();});
    row.includeCheck->setFixedWidth(15);
    row.includeCheck->setToolTip("Include part in checked scope");
    line->addWidget(row.includeCheck);
    row.thumbnail = new QLabel(row.widget);
    row.thumbnail->setFixedSize(62, 60);
    row.thumbnail->setPixmap(cachedLibraryPartThumbnail());
    line->addWidget(row.thumbnail);
    auto *info = new QVBoxLayout;
    info->setContentsMargins(0, 0, 0, 0);
    info->setSpacing(6);
    row.name = new LibraryText(name, row.widget);
    row.description = new LibraryText(description, row.widget);
    info->addWidget(row.name);
    info->addWidget(row.description);
    auto *quantityLine = new QHBoxLayout;
    quantityLine->setContentsMargins(0, 0, 0, 0);
    quantityLine->setSpacing(6);
    auto *requested = new LibraryText("Requested", row.widget);
    static const int kRequestedWidth = [] {
        QFont requestedFont("Segoe UI");
        requestedFont.setPixelSize(11);
        requestedFont.setHintingPreference(QFont::PreferVerticalHinting);
        return qRound(QFontMetricsF(requestedFont).horizontalAdvance(QStringLiteral("Requested")));
    }();
    requested->setFixedWidth(kRequestedWidth);
    quantityLine->addWidget(requested);
    row.quantity = new QSpinBox(row.widget);
    row.quantity->setRange(0, 9999);
    row.quantity->setValue(demand);
    row.quantity->setButtonSymbols(QAbstractSpinBox::NoButtons);
    row.quantity->setFixedSize(45, 21);
    quantityLine->addWidget(row.quantity);
    if (!smartEditPartId.isEmpty()) {
        auto *editBtn = new QPushButton(QStringLiteral("\u270E"), row.widget);
        editBtn->setObjectName("editDrawnPart-" + smartEditPartId);
        editBtn->setToolTip("Edit drawn part");
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setFixedSize(24, 21);
        editBtn->setEnabled(isEnabled());
        editBtn->setStyleSheet(
            "QPushButton {background:#fafafa;border:1px solid #9db4d0;color:#1d5bbf;font-size:12px;padding:0;} "
            "QPushButton:hover {background:#e8f1fb;} "
            "QPushButton:disabled {color:#999;border-color:#ccc;background:#f2f2f2;}");
        connect(editBtn, &QPushButton::clicked, this, [this, smartEditPartId] {
            emit editDrawnPartRequested(smartEditPartId);
        });
        quantityLine->addWidget(editBtn);
        row.editButton = editBtn;
    }
    quantityLine->addStretch();
    info->addLayout(quantityLine);
    connect(row.quantity, &QSpinBox::valueChanged, this, [this, widget=row.widget](int n) {
        const auto found = std::find_if(items_.begin(), items_.end(),
            [&](const auto &item) { return item.widget == widget; });
        if (found == items_.end()) return;
        const auto id=found->id;
        const auto index=int(std::distance(items_.begin(), found));
        if(found->demandSummary)found->demandSummary->setText(QString("%1 unplaced / %2 requested").arg(std::max<std::int64_t>(0,n-found->placedCount)).arg(n));
        updatePartCount();
        emit demandChanged(id, n);
        emit partQuantityChanged(index, n);
    });
    auto *count = new LibraryText(QString("%1 unplaced / %1 requested").arg(demand), row.widget);
    row.demandSummary=count;
    info->addWidget(count);
    line->addLayout(info, 1);
    static_cast<QVBoxLayout *>(listContent_->layout())->addWidget(row.widget);
    items_.append(row);
    row.widget->show(); // Explicitly visible before any immediate modal/layout pass.
}
bool PartsListWidget::eventFilter(QObject *watched, QEvent *event) {
    if (qobject_cast<QAbstractButton *>(watched))
        return QWidget::eventFilter(watched, event);
    if (event->type() == QEvent::MouseButtonRelease) {
        auto *widget = qobject_cast<QWidget *>(watched);
        while (widget && widget->objectName() != "partRow") widget = widget->parentWidget();
        const auto row = std::find_if(items_.begin(), items_.end(),
            [&](const auto &item) { return item.widget == widget; });
        if (row != items_.end() && !row->id.isEmpty()) {
            const auto id=row->id;
            const auto index=int(std::distance(items_.begin(), row));
            activeIndex_ = index;
            emit partActivated(id);
            emit partSelected(index);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
void PartsListWidget::setDocument(const TubeDocument &doc) {
    reviewPresentation_ = false;
    const auto previous=property("sourceDocumentGeneration");
    const bool sameGeneration=!previous.isValid() || previous.toULongLong()==doc.layerProject.generation;
    setProperty("sourceDocumentGeneration",QVariant::fromValue<qulonglong>(doc.layerProject.generation));
    QMap<QString, bool> checked;
    if(sameGeneration)
        for (const auto &row : items_) if (!row.id.isEmpty()) checked[row.id] = row.includeCheck->isChecked();
    resetRows();
    if (doc.library.empty()) {
        // Diagnostic fixtures/legacy callers may have no library producer.
        if (!doc.importedGeom.hasGeometry()) { showEmptyState(); return; }
        showHasPartsState();
        auto name=QString::fromStdString(doc.importedGeom.originalFile.stem().string());
        addRow(name.isEmpty()?"Part-1":name,QStringLiteral("D%1 \u00b7 t%2 \u00b7 L%3")
            .arg(doc.profile.outerRadius*2).arg(doc.profile.wallThickness).arg(doc.profile.length),1,true,true);
        items_.last().quantity->setEnabled(false);
        activeIndex_=0;
    } else {
        showHasPartsState();
        activeIndex_=-1;
        QWidget *detachedContent = scrollArea_->takeWidget();
        if (detachedContent) detachedContent->setUpdatesEnabled(false);
        auto placedByPart = computePlacedDemandMap(doc.layerProject);
        std::unordered_map<std::string, QStringList> cloneIdsByOrigin;
        for (const auto &other : doc.library) {
            if (other.geometry.nestIsolatedClone && !other.geometry.originPartId.empty()) {
                cloneIdsByOrigin[other.geometry.originPartId] << QString::fromStdString(other.id);
                const auto it = placedByPart.find(other.id);
                if (it != placedByPart.end()) {
                    placedByPart[other.geometry.originPartId] += it->second;
                }
            }
        }
        const CircleExpressionMode circleExpr = doc.systemConfig.circleExpression;
        const SystemUnitMode unitMode = doc.systemConfig.systemUnit;
        const QString unitTag = QString::fromLatin1(systemUnitSuffix(unitMode));
        const auto toDisp = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };
        for (const auto &part : doc.library) {
            if (part.geometry.nestIsolatedClone) continue;
            const auto id=QString::fromStdString(part.id);
            const auto &profile=part.profile;
            const auto fmtCompact = [](double v) {
                const double rounded = std::round(v * 1000.0) / 1000.0;
                return QString::number(std::abs(rounded) < 1e-9 ? 0.0 : rounded, 'g', 8);
            };
            const bool showR = (profile.type == ProfileType::Square || profile.isRectangular()) &&
                               profile.cornerRadius > tol::coincident;
            const QString typeName = profile.type==ProfileType::Square?"Square":
                profile.type==ProfileType::Rectangular?"Rectangle":profile.type==ProfileType::Ellipse?"Ellipse":
                profile.type==ProfileType::Angle?"Angle":profile.type==ProfileType::HotRolledAngle?"Hot-rolled angle":
                profile.type==ProfileType::Channel?"Channel":profile.type==ProfileType::HotRolledChannel?"Hot-rolled U":
                profile.type==ProfileType::FlatSteel?"Flat steel":profile.type==ProfileType::CSteel?"C steel":
                profile.type==ProfileType::TSteel?"T steel":profile.type==ProfileType::HBeam?"H-beam":"Stadium";
            const QString section = profile.isRound()
                ? (circleExpr == CircleExpressionMode::Radius
                       ? QStringLiteral("Circle R%1").arg(fmtCompact(toDisp(profile.outerRadius)))
                       : QStringLiteral("Circle D%1").arg(fmtCompact(toDisp(profile.outerRadius * 2.0))))
                : (showR
                       ? QStringLiteral("%1 W%2\u00d7H%3 R%4")
                             .arg(typeName,
                                  fmtCompact(toDisp(profile.width)),
                                  fmtCompact(toDisp(profile.height)),
                                  fmtCompact(toDisp(profile.cornerRadius)))
                       : QStringLiteral("%1 W%2 \u00d7 H%3")
                             .arg(typeName,
                                  fmtCompact(toDisp(profile.width)),
                                  fmtCompact(toDisp(profile.height))));
            const bool isSmartDraw = part.geometry.isDrawn() && part.geometry.drawSpec &&
                                     part.geometry.drawSpec->authoredInSmartDraw;
            double dispLength = profile.length;
            const bool hasWeldSection = std::any_of(part.craft.contours.begin(), part.craft.contours.end(),
                [](const auto &kv) {
                    return kv.second.weldseam && kv.second.weldseam->mode == WeldseamMode::SectionAntiInterference;
                });
            if (hasWeldSection && profile.wallThickness > tol::coincident) {
                const auto cIt = doc.camCache.find(part.id);
                if (cIt != doc.camCache.end() && cIt->second && cIt->second->crafted &&
                    !cIt->second->crafted->paths.empty()) {
                    double minX = 1e30, maxX = -1e30;
                    for (const auto &cp : cIt->second->crafted->paths) {
                        for (const auto &seg : cp.segments) {
                            if (const auto *ln = std::get_if<ChartLine>(&seg.curve)) {
                                minX = std::min({minX, ln->start.chart.xMm, ln->end.chart.xMm});
                                maxX = std::max({maxX, ln->start.chart.xMm, ln->end.chart.xMm});
                            } else if (const auto *ar = std::get_if<ChartArc>(&seg.curve)) {
                                minX = std::min({minX, ar->start.chart.xMm, ar->end.chart.xMm});
                                maxX = std::max({maxX, ar->start.chart.xMm, ar->end.chart.xMm});
                            }
                        }
                    }
                    if (maxX > minX) dispLength = maxX - minX;
                } else {
                    const double crossSpan = profile.isRound() ? (profile.outerRadius * 2.0)
                                                               : std::max(profile.width, profile.height);
                    if (crossSpan > tol::coincident) {
                        double pMin = 0.0, pMax = profile.length;
                        for (const auto &f : part.features.features) {
                            if (!f.isEndCut() || f.boundary3D.points.empty()) continue;
                            const auto fit = part.craft.contours.find(std::to_string(f.id));
                            if (fit == part.craft.contours.end() || !fit->second.weldseam ||
                                fit->second.weldseam->mode != WeldseamMode::SectionAntiInterference)
                                continue;
                            double fMin = 1e30, fMax = -1e30;
                            for (const auto &pt : f.boundary3D.points) {
                                fMin = std::min(fMin, pt.x);
                                fMax = std::max(fMax, pt.x);
                            }
                            if ((fMax - fMin) > tol::coincident * 5.0) {
                                const double trim = profile.wallThickness * ((fMax - fMin) / crossSpan);
                                if (f.axialPosition <= profile.length * 0.5) pMin = std::max(pMin, fMin + trim);
                                else pMax = std::min(pMax, fMax - trim);
                            }
                        }
                        dispLength = std::max(tol::gapClose, pMax - pMin);
                    }
                }
            }
            const QString tail = (showR && unitMode == SystemUnitMode::Metric)
                ? QStringLiteral(" \u00b7 t%1 \u00b7 L%2").arg(fmtCompact(toDisp(profile.wallThickness)), fmtCompact(toDisp(dispLength)))
                : QStringLiteral(" \u00b7 t%1 \u00b7 L%2 %3").arg(fmtCompact(toDisp(profile.wallThickness)), fmtCompact(toDisp(dispLength)), unitTag);
            addRow(QString::fromStdString(part.name),section+tail,
                part.demand,checked.value(id,sameGeneration),false,
                isSmartDraw ? id : QString());
            auto &row=items_.last(); row.id=id; row.length=part.profile.length;
            const auto placedIt = placedByPart.find(part.id);
            row.placedCount = (placedIt != placedByPart.end()) ? placedIt->second : 0;
            row.demandSummary->setText(QString("%1 unplaced / %2 requested").arg(std::max<std::int64_t>(0,part.demand-row.placedCount)).arg(part.demand));
            row.widget->setProperty("partId",id);
            const auto clIt = cloneIdsByOrigin.find(part.id);
            row.widget->setProperty("cloneIds", clIt != cloneIdsByOrigin.end() ? clIt->second : QStringList{});
            row.quantity->setObjectName("partDemand-"+id);
            row.widget->installEventFilter(this);
            row.thumbnail->installEventFilter(this);
            row.name->installEventFilter(this);
            row.description->installEventFilter(this);
            if (row.demandSummary) row.demandSummary->installEventFilter(this);
        }
        if (detachedContent) {
            detachedContent->setUpdatesEnabled(true);
            scrollArea_->setWidget(detachedContent);
        }
    }
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setFixedHeight(std::min(315,int(items_.size())*105));
    originalOrder_=items_;
    updatePartCount();
    context_->setContext(doc.layerProject, LayerWorkspace{}, false);
    partsContainer_->layout()->invalidate(); partsContainer_->layout()->activate();
}
void PartsListWidget::setReviewPresentation(bool resultContext) {
    reviewPresentation_ = true;
    const auto fixture = layerReviewFixture();
    resetRows();
    showHasPartsState();
    for (size_t i=0;i<fixture.parts.size();++i) {
        const auto& part=fixture.parts[i];
        addRow(part.name.section(QStringLiteral(" · "),0,0),part.name,part.demand,part.checked,i==0&&!resultContext);
    }
    scrollArea_->setFixedHeight(210);
    activeIndex_ = 0;
    originalOrder_ = items_;
    summary_->setText("2 types · demand and stock repeats are separate.");
    partsContainer_->layout()->invalidate();
    partsContainer_->layout()->activate();
}
void PartsListWidget::updateHeader(const TubeDocument &) { updatePartCount(); }
void PartsListWidget::setLayerContext(const LayerProject& p,const LayerWorkspace& w, bool camGeometryCurrent) {
    if (contextScroll_ && !reviewPresentation_) {
        const bool emptyAll = p.parts.empty() && p.results.empty() && items_.isEmpty();
        if (emptyAll) {
            contextScroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            contextScroll_->setMaximumHeight(44);
            contextScroll_->setStyleSheet("QScrollArea {border:1px dashed #CBD5E1;border-radius:4px;background:#F8FAFC;}");
        } else {
            contextScroll_->setMaximumHeight(QWIDGETSIZE_MAX);
            contextScroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            contextScroll_->setStyleSheet(
                "QScrollArea {border:1px solid #CBD5E1;border-radius:4px;background:#FFFFFF;} "
                + globalIndustrialScrollbarAndTooltipQss());
        }
    }
    context_->setContext(p, w, reviewPresentation_, camGeometryCurrent);
    if(!reviewPresentation_) {
        const auto placedByPart = computePlacedDemandMap(p);
        for(auto &row:items_) {
            const auto pIt = placedByPart.find(row.id.toStdString());
            std::int64_t totalPlaced = (pIt != placedByPart.end()) ? pIt->second : 0;
            if (row.widget) {
                const QStringList cloneIds = row.widget->property("cloneIds").toStringList();
                for (const QString &cid : cloneIds) {
                    const auto cIt = placedByPart.find(cid.toStdString());
                    if (cIt != placedByPart.end()) totalPlaced += cIt->second;
                }
            }
            row.placedCount = totalPlaced;
            if(row.demandSummary)row.demandSummary->setText(QString("%1 unplaced / %2 requested").arg(std::max<std::int64_t>(0,row.quantity->value()-row.placedCount)).arg(row.quantity->value()));
            if(row.editButton)row.editButton->setEnabled(isEnabled()&&!w.busy);
        }
    }
    auto part=std::find_if(p.parts.begin(),p.parts.end(),[&](const auto &item){return item.id==w.partId;});
    if(part==p.parts.end()&&!p.parts.empty())part=p.parts.begin();
    manualStockTool_->setProperty("partId",part==p.parts.end()?QString():QString::fromStdString(part->id));
    manualStockTool_->setEnabled(!w.busy&&part!=p.parts.end());
    placeTool_->setProperty("resultId",QString::fromStdString(w.resultId));
    bool canPlace=!w.busy&&w.resultContext&&checkResultAction(p,w.resultId,ResultAction::ManualEdit).allowed;
    const auto ids=checkedPartIds();
    const auto result=std::find_if(p.results.begin(),p.results.end(),[&](const auto &r){return r.id==w.resultId;});
    canPlace=canPlace&&ids.size()==1&&result!=p.results.end()&&result->stock.has_value();
    if(canPlace) {
        const auto anchor=!result->sectionPartId.empty()?result->sectionPartId:
            (result->partIds.empty()?std::string():result->partIds.front());
        const auto item=std::find_if(items_.begin(),items_.end(),[&](const auto &row){return row.id==ids.front();});
        canPlace=item!=items_.end()&&sameStockSection(p,anchor,ids.front().toStdString())&&
            item->quantity->value()-item->placedCount>=result->stock->repeats&&
            item->length>0&&result->stock->usedSpanMm+(result->placements>0?result->stock->gapMm:0)+item->length<=
                result->stock->lengthMm-result->stock->reservedTailMm+tol::coincident;
    }
    placeTool_->setEnabled(canPlace);context_->setPlaceAvailable(canPlace);
    for(auto *glyph:placeTool_->findChildren<QLabel*>())
        glyph->setStyleSheet(QString("font:24px 'Segoe UI';color:%1;background:transparent;border:0;")
                            .arg(placeTool_->isEnabled()?"#12385e":"#aaa"));
    if (!reviewPresentation_) {
        activeIndex_=-1;
        for (int i=0;i<items_.size();++i) {
            const bool current=!w.resultContext && items_[i].id.toStdString()==w.partId;
            if (items_[i].widget->property("currentRow").toBool() != current) {
                items_[i].widget->setProperty("currentRow", current);
                items_[i].widget->style()->unpolish(items_[i].widget);
                items_[i].widget->style()->polish(items_[i].widget);
                items_[i].widget->update();
            }
            if(current) activeIndex_=i;
        }
    }
}
QStringList PartsListWidget::checkedPartIds() const {
    QStringList ids;
    for (const auto &item : items_)
        if (item.includeCheck && item.includeCheck->isChecked() && !item.id.isEmpty()) ids << item.id;
    return ids;
}
void PartsListWidget::updatePartCount() {
    if (summary_)
        summary_->setText(QString("%1 types · demand and stock repeats are separate.").arg(items_.size()));
}
// Task 5.1: Sort methods
void PartsListWidget::sortParts(SortMode mode) {
    if (items_.isEmpty())
        return;

    auto *content = scrollArea_->widget();
    if (!content)
        return;

    std::sort(items_.begin(), items_.end(), [mode](const PartItem &a, const PartItem &b) {
        switch (mode) {
        case SortByLength:
        case SortByLengthReverse: {
            const double lenA=a.length, lenB=b.length;
            return (mode == SortByLength) ? (lenA < lenB) : (lenA > lenB);
        }
        case SortByName:
            return a.name->text() < b.name->text();
        case SortByNameReverse:
            return a.name->text() > b.name->text();
        }
        return false;
    });

    auto *contentLayout = qobject_cast<QVBoxLayout *>(content->layout());
    if (contentLayout) {
        while (contentLayout->count() > 0) {
            delete contentLayout->takeAt(0);
        }
        for (const auto &item : items_) {
            contentLayout->addWidget(item.widget);
        }
        contentLayout->addStretch();
    }

    updatePartCount();
}

void PartsListWidget::restorePartOrder() {
    if (originalOrder_.isEmpty())
        return;

    items_ = originalOrder_;

    auto *content = scrollArea_->widget();
    if (!content)
        return;

    auto *contentLayout = qobject_cast<QVBoxLayout *>(content->layout());
    if (contentLayout) {
        while (contentLayout->count() > 0) {
            delete contentLayout->takeAt(0);
        }
        for (const auto &item : items_) {
            contentLayout->addWidget(item.widget);
        }
        contentLayout->addStretch();
    }

    updatePartCount();
}

// Task 5.2: Copy/Delete parts
void PartsListWidget::copyActivePart() {
    if (activeIndex_ < 0 || activeIndex_ >= items_.size())
        return;
    emit copyPartRequested(activeIndex_);
}

void PartsListWidget::deleteActivePart() {
    if (activeIndex_ < 0 || activeIndex_ >= items_.size())
        return;
    emit deletePartRequested(activeIndex_);
}

void PartsListWidget::applyLanguage(UiLanguage lang) {
    if (auto *h = findChild<QLabel *>(QStringLiteral("emptyPartsHeading"))) {
        h->setText(trHmi(lang, "empty_heading"));
    }
    static const char *const kAddKeys[7] = {"add_0", "add_1", "add_2", "add_3", "add_4", "add_5", "add_6"};
    for (int i = 0; i < 7; ++i) {
        if (auto *b = findChild<QPushButton *>(QStringLiteral("emptyAddBtn%1").arg(i))) {
            b->setText(trHmi(lang, kAddKeys[i]));
        }
    }
}

// Task 5.4: Set error state for a part (red text)
void PartsListWidget::setPartError(int partIndex, bool hasError) {
    if (partIndex < 0 || partIndex >= items_.size())
        return;

    auto &item = items_[partIndex];
    if (item.name) {
        if (hasError) {
            item.name->setStyleSheet("font-weight: 600; color: #d32f2f; font-size: 12px;");
        } else {
            item.name->setStyleSheet("font-weight: 600; color: #222; font-size: 12px;");
        }
    }
}

} // namespace ltc
