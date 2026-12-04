#include "NestingResultsWidget.h"
#include "LogWidget.h"
#include "LayerReviewFixture.h"
#include "LibraryCheckBox.h"
#include <QDialog>
#include <QHeaderView>
#include <QMenu>
#include <QLabel>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QColor>
#include <QStyledItemDelegate>
#include <QApplication>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <core/result_workflow.h>
#include <numeric>
#include <algorithm>
#include <array>
namespace ltc {
namespace {
class ResultsDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        QStyleOptionViewItem background(option);
        initStyleOption(&background,index);
        background.text.clear();
        background.features &= ~(QStyleOptionViewItem::HasDisplay|QStyleOptionViewItem::HasCheckIndicator);
        const auto* style=background.widget?background.widget->style():QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem,&background,painter,background.widget);
        painter->save();
        painter->setClipRect(option.rect);
        const auto state=index.data(Qt::CheckStateRole);
        if(state.isValid())
            paintLibraryCheck(*painter,QRectF(option.rect.x()+6,option.rect.y()+5,12,13),
                              Qt::CheckState(state.toInt()),option.state&QStyle::State_Enabled,2.5);
        const bool selected=option.state&QStyle::State_Selected;
        if (selected && index.column() == 0) {
            painter->fillRect(QRect(option.rect.x(), option.rect.y() + 2, 3, option.rect.height() - 4),
                              QColor("#2563EB"));
        }
        QFont font("Segoe UI");font.setPixelSize(11);
        if (selected) font.setWeight(QFont::DemiBold);
        font.setHintingPreference(QFont::PreferVerticalHinting);
        const QFontMetricsF metrics(font);
        const qreal baseline=option.rect.y()+7+(14-metrics.height())/2+metrics.ascent()-.25;
        painter->setFont(font);
        painter->setPen(selected ? QColor("#0F172A") : QColor("#1E293B"));
        const QString full=index.data(Qt::DisplayRole).toString();
        const QString name=index.column()==0?index.data(Qt::UserRole+1).toString():QString();
        const bool rightNumeric = (index.column() >= 1 && index.column() <= 5);
        if (rightNumeric) {
            const qreal textW = metrics.horizontalAdvance(full);
            const qreal rx = std::max<qreal>(option.rect.x() + 4.0, option.rect.right() - 8.0 - textW);
            painter->drawText(QPointF(rx, baseline), full);
        } else {
            const qreal x=option.rect.x()+(index.column()==0?26:5)+.25;
            painter->drawText(QPointF(x,baseline),name.isEmpty()?full:name);
            if(!name.isEmpty()) {
                QFont tagFont=font;tagFont.setPixelSize(10);painter->setFont(tagFont);
                const bool stale=full.endsWith(QStringLiteral(" · Stale"));
                painter->setPen(QColor(stale ? "#B45309" : "#059669"));
                painter->drawText(QPointF(x+metrics.horizontalAdvance(name)+6,baseline),full.mid(name.size()));
            }
        }
        painter->restore();
    }
};
}
NestingResultsWidget::NestingResultsWidget(LogWidget *logWidget, QWidget *parent)
    : QWidget(parent), log_(logWidget) {
    resultsPane_ = new QWidget(this);
    resultsPane_->setObjectName("camResults");
    auto *layout = new QVBoxLayout(resultsPane_);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    resultsPane_->setStyleSheet("QWidget#camResults {background:#FFFFFF;border:1px solid #CBD5E1;border-radius:3px;}");
    table_ = new QTableWidget(resultsPane_);
    table_->setObjectName("nestingTable");
    table_->viewport()->installEventFilter(this);
    table_->setItemDelegate(new ResultsDelegate(table_));
    table_->setColumnCount(7);
    table_->setHorizontalHeaderLabels(
        {"Name", "Repeats", "Parts / stock", "Stock mm", "Remnant mm", "Utilization", "Lock"});
    table_->setFrameShape(QFrame::NoFrame);
    table_->setShowGrid(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->hide();
    table_->verticalHeader()->setDefaultSectionSize(28);
    table_->horizontalHeader()->setFixedHeight(26);
    table_->horizontalHeader()->setMinimumSectionSize(25);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table_->setStyleSheet(
        "QTableWidget {background:#FFFFFF;color:#1E293B;border:0;font:11px 'Segoe "
        "UI';selection-background-color:#DBEAFE;selection-color:#0F172A;} QTableWidget::item "
        "{border-bottom:1px solid #E2E8F0;padding:4px;} QHeaderView::section "
        "{background:#F1F5F9;color:#475569;border:0;border-left:1px solid #CBD5E1;border-bottom:1px solid "
        "#CBD5E1;text-align:left;font:600 10px 'Segoe UI';padding:5px;}");
    layout->addWidget(table_);
    empty_ = new QLabel("No nesting results", resultsPane_);
    empty_->setObjectName("resultsEmpty");
    empty_->setAlignment(Qt::AlignCenter);
    empty_->setAttribute(Qt::WA_TransparentForMouseEvents);
    empty_->setStyleSheet("font:11px 'Segoe UI';color:#b0b0b0;background:transparent;border:0;");
    connect(table_->model(), &QAbstractItemModel::rowsInserted, this, &NestingResultsWidget::updateTableLayout);
    connect(table_->model(), &QAbstractItemModel::rowsRemoved, this, &NestingResultsWidget::updateTableLayout);
    connect(table_->model(), &QAbstractItemModel::modelReset, this, &NestingResultsWidget::updateTableLayout);
    connect(table_,&QTableWidget::cellClicked,this,[this](int row,int){emit resultSelected(row);});
    connect(table_,&QTableWidget::itemChanged,this,[this](QTableWidgetItem *item){
        if(item->column()==6)if(const auto *name=table_->item(item->row(),0))
            emit resultLockToggled(name->data(Qt::UserRole).toString(),item->checkState()==Qt::Checked);
    });
    log_->setParent(this);
    log_->setObjectName("camLog");
    // Keep the existing G-code preview reachable without putting tabs into the approved shell.
    gcodeView_ = new QTextEdit;
    gcodeView_->setReadOnly(true);
    gcodeView_->setFont(QFont("Consolas", 10));
    auto *dialog = new QDialog(this);
    dialog->setWindowTitle("Legacy G-code preview");
    dialog->resize(800, 500);
    auto *dl = new QVBoxLayout(dialog);
    dl->addWidget(gcodeView_);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table_, &QWidget::customContextMenuRequested, this, [this, dialog](const QPoint &pos) {
        QMenu menu(this);
        menu.addAction("Legacy G-code preview…", dialog, &QDialog::show);
        menu.exec(table_->mapToGlobal(pos));
    });
}
NestingResultsWidget::~NestingResultsWidget() {
    // QTableWidget resets its model in child teardown, after this derived
    // receiver's lifetime ends. Stop layout callbacks before QWidget destroys it.
    disconnect(table_->model(), nullptr, this, nullptr);
    disconnect(table_, nullptr, this, nullptr);
    table_->viewport()->removeEventFilter(this);
}
bool NestingResultsWidget::eventFilter(QObject *object,QEvent *event) {
    if(object==table_->viewport() && event->type()==QEvent::MouseButtonPress) {
        auto *mouse=static_cast<QMouseEvent*>(event);
        const auto index=table_->indexAt(mouse->position().toPoint());
        if(mouse->button()==Qt::LeftButton && index.isValid() && (index.column()==0 || index.column()==6)) {
            const auto rect=table_->visualRect(index);
            if(QRect(rect.left()+6,rect.top()+5,12,13).contains(mouse->position().toPoint())) {
                auto *item=table_->item(index.row(),index.column());
                item->setCheckState(item->checkState()==Qt::Checked?Qt::Unchecked:Qt::Checked);
                checkPressed_=true;return true;
            }
        }
    } else if(object==table_->viewport() && event->type()==QEvent::MouseButtonRelease && checkPressed_) {
        checkPressed_=false;return true;
    }
    return QWidget::eventFilter(object,event);
}
void NestingResultsWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    const int resultWidth = qRound(width() * .65);
    resultsPane_->setGeometry(0, 0, resultWidth, height());
    log_->setGeometry(resultWidth + 3, 0, width() - resultWidth - 3, height());
    updateTableLayout();
}
void NestingResultsWidget::updateTableLayout() {
    // Measured frozen R02 widths. Round cumulative edges once, rather than
    // accumulating seven independent rounding errors across the table.
    const bool empty = table_->rowCount() == 0;
    const std::array<double,7> columns = empty
        ? std::array<double,7>{37.421875,89.90625,127.59375,107.6875,138.15625,109.015625,61.265625}
        : std::array<double,7>{151.1875,73.765625,104.671875,88.359375,113.34375,89.4375,50.28125};
    const double total=std::accumulate(std::begin(columns),std::end(columns),0.);
    const int available = resultsPane_->width() - 2;
    int used = 0;
    double cumulative=0;
    for (int i = 0; i < 7; ++i) {
        cumulative+=columns[i];
        const int edge=i==6?available:qRound((available-1)*cumulative/total);
        const int w=edge-used;
        table_->setColumnWidth(i, w);
        used += w;
    }
    empty_->setGeometry(1, 63, available, 31);
    empty_->setVisible(empty);
    empty_->raise();
}
void NestingResultsWidget::setGcodePreview(const QString &gcode) { gcodeView_->setPlainText(gcode); }
void NestingResultsWidget::clearResults() {
    table_->setRowCount(0);
    gcodeView_->clear();
    updateTableLayout();
}
void NestingResultsWidget::setReviewPresentation(bool selected) {
    unitMode_ = SystemUnitMode::Metric;
    table_->setHorizontalHeaderLabels(
        {"Name", "Repeats", "Parts / stock", "Stock mm", "Remnant mm", "Utilization", "Lock"});
    const auto fixture=layerReviewFixture();
    refreshLayerState(fixture.project);
    if (selected)
        table_->selectRow(1);
}
void NestingResultsWidget::setSystemUnitMode(SystemUnitMode mode) {
    if (unitMode_ == mode) return;
    unitMode_ = mode;
    table_->setHorizontalHeaderLabels(
        mode == SystemUnitMode::Imperial
            ? QStringList{"Name", "Repeats", "Parts / stock", "Stock in", "Remnant in", "Utilization", "Lock"}
            : QStringList{"Name", "Repeats", "Parts / stock", "Stock mm", "Remnant mm", "Utilization", "Lock"});
}
QStringList NestingResultsWidget::checkedResultIds() const {
    QStringList ids;
    for(int row=0;row<table_->rowCount();++row) {
        const auto *item=table_->item(row,0);
        if(item && item->checkState()==Qt::Checked)ids<<item->data(Qt::UserRole).toString();
    }
    return ids;
}
void NestingResultsWidget::refreshLayerState(const LayerProject& project) {
    const auto *current=table_->item(table_->currentRow(),0);
    refreshLayerState(project,current?current->data(Qt::UserRole).toString():QString());
}
void NestingResultsWidget::refreshLayerState(const LayerProject& project,const QString &currentId) {
    const auto checked=checkedResultIds();
    const QSignalBlocker guard(table_);
    table_->setRowCount(static_cast<int>(project.results.size()));
    int selected=-1;
    for(int row=0;row<static_cast<int>(project.results.size());++row) {
        const auto &r=project.results[row];const auto id=QString::fromStdString(r.id);
        const bool stockReady=r.stock && validResultStock(*r.stock);
        const auto name=QString::fromStdString(r.stock && !r.stock->name.empty()?r.stock->name:r.id);
        const double stockDisp = stockReady ? mmToSystemUnit(r.stock->lengthMm, unitMode_) : 0.0;
        const double remDisp = stockReady ? mmToSystemUnit(std::max(0., r.stock->lengthMm - r.stock->usedSpanMm), unitMode_) : 0.0;
        const int prec = (unitMode_ == SystemUnitMode::Imperial) ? 6 : 12;
        const QStringList values{name+(r.stale.empty()?QStringLiteral(" · Fresh"):QStringLiteral(" · Stale")),
            stockReady?QString::number(r.stock->repeats):QStringLiteral("—"),QString::number(r.placements),
            stockReady?QString::number(stockDisp,'g',prec):QStringLiteral("—"),
            stockReady?QString::number(remDisp,'g',prec):QStringLiteral("—"),
            stockReady?QString::number(r.stock->usedSpanMm*100./r.stock->lengthMm,'f',3)+"%":QStringLiteral("—"),""};
        for(int col=0;col<7;++col) {
            auto *item=table_->item(row,col);
            if(!item) {item=new QTableWidgetItem;table_->setItem(row,col,item);}
            item->setText(values[col]);item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
            if(col==0) {
                item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
                item->setData(Qt::UserRole,id);item->setData(Qt::UserRole+1,name);
                item->setCheckState(checked.contains(id)?Qt::Checked:Qt::Unchecked);
                QStringList reasons;for(const auto &reason:r.stale)reasons<<QString::fromStdString(reason);
                if(r.stock && !stockReady)reasons<<"Invalid result stock accounting";
                item->setToolTip(reasons.join(", "));
            }
            if(col==6) {item->setFlags(item->flags()|Qt::ItemIsUserCheckable);item->setCheckState(r.locked?Qt::Checked:Qt::Unchecked);}
        }
        if(id==currentId)selected=row;
    }
    table_->clearSelection();table_->setCurrentCell(selected,selected>=0?0:-1);
    updateTableLayout();
}
} // namespace ltc
