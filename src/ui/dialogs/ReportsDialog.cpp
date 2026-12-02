#include "ReportsDialog.h"
#include "QuotationConfigDialog.h"
#include "../DocumentController.h"
#include "../ReportDocumentRenderer.h"
#include <core/report_excel_writer.h>
#include <io/LtcpAuthoring.h>

#include <QButtonGroup>
#include <QCheckBox>
#include <QFile>
#include <QFileDialog>
#include <QFontMetrics>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numeric>
#include <tuple>

namespace ltc {
namespace {

QString s(const std::string &value) { return QString::fromStdString(value); }
QString count(std::int64_t value) { return QString::number(static_cast<qlonglong>(value)); }

QString mm(double value) {
    if (!std::isfinite(value)) return QStringLiteral("0");
    auto text = QString::number(value, 'f', 3);
    while (text.contains('.') && text.endsWith('0')) text.chop(1);
    if (text.endsWith('.')) text.chop(1);
    return text;
}

QString money(double value) {
    if (!std::isfinite(value) || std::abs(value) < 1e-12) return QStringLiteral("0");
    if (std::abs(value) < 1e15 && std::abs(value - std::round(value)) <= 1e-9) {
        return QString::number(static_cast<long long>(std::llround(value)));
    }
    if (std::abs(value) >= 1e15 && std::abs(value) < 1e21 && std::abs(value - std::round(value)) <= 1e-9) {
        return QString::number(value, 'f', 0);
    }
    if (std::abs(value) >= 1e21) {
        return QString::number(value, 'g', 15);
    }
    auto text = QString::number(value, 'f', 4);
    while (text.contains('.') && text.endsWith('0')) text.chop(1);
    if (text.endsWith('.')) text.chop(1);
    return text;
}

QLabel *label(QWidget *parent, const QString &text, const QString &name = {}) {
    auto *item = new QLabel(text, parent);
    item->setTextFormat(Qt::PlainText);
    item->setObjectName(name);
    return item;
}

QPushButton *button(QWidget *parent, const QString &text, const QString &name) {
    auto *item = new QPushButton(text, parent);
    item->setObjectName(name);
    item->setAutoDefault(false);
    item->setMinimumHeight(27);
    return item;
}

QWidget *table(QWidget *parent, const QStringList &heads,
               const std::vector<QStringList> &rows, const std::vector<int> &weights,
               int width = 802) {
    auto *widget = new QWidget(parent);
    widget->setFixedWidth(width);
    widget->setStyleSheet(
        "QLabel {color:#111;background:white;border:1px solid #aaa;font:12px 'Times New Roman';padding:3px;}"
        "QLabel[header=true] {background:#d1d1d1;} QLabel[unknown=true] {color:#656565;}");
    QFont cellFont(QStringLiteral("Times New Roman"));
    cellFont.setPixelSize(12);
    const QFontMetrics fm(cellFont);
    const QRegularExpression wsRe(QStringLiteral("\\s+"));

    const int total = std::max(1, std::accumulate(weights.begin(), weights.end(), 0));
    std::vector<int> widths;
    std::vector<int> minW(weights.size(), 24);
    int used = 0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        const int next = i + 1 == weights.size() ? width - used : width * weights[i] / total;
        widths.push_back(next);
        used += next;

        auto bumpMinForText = [&](const QString &txt) {
            if (txt == QLatin1String("[tube]")) {
                minW[i] = std::max(minW[i], 50);
                return;
            }
            const QStringList toks = txt.split(wsRe, Qt::SkipEmptyParts);
            for (const QString &tok : toks) {
                minW[i] = std::max(minW[i], fm.horizontalAdvance(tok) + 12);
            }
        };
        if (static_cast<int>(i) < heads.size()) bumpMinForText(heads[static_cast<int>(i)]);
        for (const auto &r : rows) {
            if (static_cast<int>(i) < r.size()) bumpMinForText(r[static_cast<int>(i)]);
        }
    }
    const int minSum = std::accumulate(minW.begin(), minW.end(), 0);
    if (!widths.empty() && minSum <= width) {
        int deficit = 0;
        for (std::size_t i = 0; i < widths.size(); ++i) {
            if (widths[i] < minW[i]) {
                deficit += (minW[i] - widths[i]);
                widths[i] = minW[i];
            }
        }
        while (deficit > 0) {
            std::size_t bestIdx = widths.size();
            int bestSurplus = 0;
            for (std::size_t i = 0; i < widths.size(); ++i) {
                const int surplus = widths[i] - minW[i];
                if (surplus > bestSurplus) {
                    bestSurplus = surplus;
                    bestIdx = i;
                }
            }
            if (bestIdx == widths.size()) break;
            --widths[bestIdx];
            --deficit;
        }
    }
    int y = 0;
    auto row = [&](const QStringList &texts, bool header) {
        std::vector<QLabel *> cells;
        int height = 24;
        for (int i = 0; i < texts.size() && i < static_cast<int>(widths.size()); ++i) {
            auto *cell = label(widget, texts[i]);
            cell->setFont(cellFont);
            cell->setAlignment(Qt::AlignCenter);
            cell->setWordWrap(true);
            if (header) cell->setProperty("header", true);
            if (texts[i] == "Not available") cell->setProperty("unknown", true);
            const int textAvailW = std::max(1, widths[i] - 12);
            const auto bounds = fm.boundingRect(
                QRect(0, 0, textAvailW, 100000), Qt::AlignCenter | Qt::TextWordWrap, texts[i]);
            height = std::max(height, bounds.height() + 12);
            cells.push_back(cell);
        }
        int x = 0;
        for (int i = 0; i < static_cast<int>(cells.size()); ++i) {
            cells[i]->setGeometry(x, y, widths[i], height);
            if (texts[i] == "[tube]") {
                cells[i]->setText("");
                auto *thumb = label(cells[i], "", "reportSchematicThumbnail");
                thumb->setAccessibleName("Schematic tube thumbnail");
                thumb->setToolTip("Schematic tube thumbnail");
                thumb->setGeometry((widths[i] - 41) / 2, (height - 19) / 2, 41, 19);
                thumb->setStyleSheet("background:#a78bdd;border:1px solid #8365b1;border-radius:9px;");
            }
            x += widths[i];
        }
        y += height;
    };
    row(heads, true);
    for (const auto &values : rows) row(values, false);
    widget->setFixedHeight(y);
    return widget;
}

// Detached V1 RP-R01-P1 paper renderer (used when controller_ == nullptr)
QWidget *detachedV1Paper(const ReportSnapshot &snapshot, bool detailed, QWidget *parent) {
    auto *page = new QWidget(parent);
    page->setObjectName("reportPaper");
    page->setFixedWidth(890);
    page->setStyleSheet("QWidget#reportPaper {background:white;border:1px solid #aaa;}"
                        "QLabel {font:13px 'Times New Roman';color:black;border:0;background:transparent;}");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(44, 32, 44, 32);
    layout->setSpacing(0);
    auto *title = label(page, "Nest report");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font:27px 'Times New Roman';letter-spacing:2px;");
    title->setFixedHeight(32);
    layout->addWidget(title);
    layout->addSpacing(8);
    auto *rule = label(page, "Nest report");
    rule->setFixedHeight(26);
    rule->setStyleSheet("font:11px 'Times New Roman';border-bottom:1px solid #222;padding-bottom:9px;");
    layout->addWidget(rule);
    layout->addSpacing(25);
    QStringList keys;
    for (const auto &part : snapshot.parts)
        if (!keys.contains(s(part.source.sectionKey))) keys << s(part.source.sectionKey);
    auto parts = [&](const QString &key) {
        std::vector<std::size_t> found;
        for (std::size_t i = 0; i < snapshot.parts.size(); ++i)
            if (s(snapshot.parts[i].source.sectionKey) == key) found.push_back(i);
        return found;
    };
    auto rows = [&](const QString &key) {
        std::vector<const ReportRow *> found;
        for (const auto &r : snapshot.rows)
            if (s(r.sectionKey) == key) found.push_back(&r);
        return found;
    };
    auto heading = [&](const QString &text, const QString &name) {
        auto *item = label(page, text, name);
        item->setStyleSheet("font:bold 16px 'Times New Roman';");
        item->setFixedHeight(22);
        layout->addWidget(item);
    };
    auto group = [&](const QString &key, const QString &extra = QString()) {
        const auto indices = parts(key);
        const QString section = indices.empty() ? key : s(snapshot.parts[indices[0]].source.sectionLabel);
        auto *line = new QWidget(page);
        auto *box = new QHBoxLayout(line);
        box->setContentsMargins(0, 0, 0, 0);
        box->setSpacing(9);
        auto *icon = label(line, "");
        icon->setFixedSize(32, 32);
        icon->setStyleSheet("border:1px solid #555;border-radius:16px;");
        box->addWidget(icon);
        auto *text = label(line, "Section: " + section + (extra.isEmpty() ? "" : "   " + extra));
        text->setWordWrap(true);
        box->addWidget(text, 1);
        text->ensurePolished();
        const int h = QFontMetrics(text->font())
                          .boundingRect(QRect(0, 0, 761, 100000), Qt::TextWordWrap, text->text())
                          .height();
        line->setFixedHeight(std::max(32, h));
        layout->addSpacing(6);
        layout->addWidget(line);
        layout->addSpacing(6);
    };
    auto addTable = [&](const QStringList &heads, const std::vector<QStringList> &values, const std::vector<int> &weights) {
        layout->addWidget(table(page, heads, values, weights));
        layout->addSpacing(10);
    };
    const QString na = "Not available";
    const QStringList stockHeads{"Nesting result", "Count", "Part count of\nsingle tube", "Tube length\n(mm)", "Remnant length\n(mm)"};
    heading("Part info:", "reportPartSection");
    for (const auto &key : keys) {
        const auto indices = parts(key);
        std::int64_t placed = 0;
        std::vector<QStringList> values;
        for (const auto i : indices) {
            const auto &p = snapshot.parts[i];
            placed += p.placed;
            values.push_back({QString::number(i + 1), s(p.source.name), count(p.placed) + "/" + QString::number(p.source.demand), mm(p.source.lengthMm)});
        }
        group(key, QString("Part type: %1   Total part count: %2").arg(indices.size()).arg(count(placed)));
        addTable({"Number", "Part name", "Count", "Part length (mm)"}, values, {75, 625, 160, 140});
    }
    layout->addSpacing(10);
    heading("Tube info:", "reportTubeSection");
    for (const auto &key : keys) {
        group(key);
        std::vector<std::pair<double, std::int64_t>> lengths;
        for (const auto *r : rows(key)) {
            auto found = std::find_if(lengths.begin(), lengths.end(), [&](const auto &v) { return std::abs(v.first - r->stockLengthMm) < .001; });
            if (found == lengths.end()) lengths.emplace_back(r->stockLengthMm, r->repeats);
            else found->second += r->repeats;
        }
        std::vector<QStringList> values;
        for (std::size_t i = 0; i < lengths.size(); ++i) values.push_back({QString::number(i + 1), count(lengths[i].second), mm(lengths[i].first), na});
        addTable({"Number", "Tube count (used)", "Tube length (mm)", "Cut distance (mm)"}, values, {12, 25, 25, 38});
    }
    if (detailed) {
        layout->addSpacing(10);
        heading("Nest summary:", "reportSummarySection");
        for (const auto &key : keys) {
            std::int64_t stocks = 0;
            std::vector<QStringList> values;
            for (const auto *r : rows(key)) {
                stocks += r->repeats;
                values.push_back({s(r->name), QString::number(r->repeats), count(r->partCount), mm(r->stockLengthMm), mm(r->remnantMm), mm(r->utilization) + "%", na, na, na});
            }
            group(key, "Tube count: " + count(stocks) + "   Price: Not available");
            auto heads = stockHeads;
            heads << "Utilization" << "Contour\ncount" << "Cutting length\n(mm)" << "Price";
            addTable(heads, values, {22, 6, 10, 10, 10, 10, 8, 14, 10});
        }
    }
    layout->addSpacing(10);
    heading("Nest list:", "reportListSection");
    for (const auto &key : keys) {
        std::int64_t placed = 0;
        for (const auto index : parts(key)) placed += snapshot.parts[index].placed;
        group(key, "Total part count: " + count(placed) + "   Contour count: Not available   Cutting length: Not available   Price: Not available");
        for (const auto *r : rows(key)) {
            addTable(stockHeads, {{s(r->name), QString::number(r->repeats), count(r->partCount), mm(r->stockLengthMm), mm(r->remnantMm)}}, {40, 8, 14, 18, 20});
            std::vector<QStringList> values;
            std::size_t number = 0;
            for (const auto &[index, perStock] : r->sourceCounts) {
                const auto &source = snapshot.parts[index].source;
                values.push_back({QString::number(++number), s(source.name), QString::number(r->repeats), count(perStock), mm(source.lengthMm), "[tube]"});
            }
            addTable({"Number", "Part name", "Count\nstock repeats", "Same-part count\nof single tube", "Part length (mm)", "Thumbnail"}, values, {75, 425, 80, 160, 140, 120});
            layout->addSpacing(8);
        }
    }
    layout->addSpacing(30);
    auto *totalRule = label(page, "");
    totalRule->setFixedSize(620, 1);
    totalRule->setStyleSheet("background:#666;");
    layout->addWidget(totalRule);
    layout->addSpacing(10);
    heading("Totals", "reportTotalsSection");
    auto *totals = new QWidget(page);
    totals->setFixedWidth(620);
    auto *grid = new QGridLayout(totals);
    grid->setContentsMargins(0, 10, 0, 10);
    const std::vector<std::tuple<QString, QString, QString>> values{
        {"Placed parts", count(snapshot.partCount), "reportPlacedTotal"},
        {"Stocks used", count(snapshot.stockCount), "reportStockTotal"},
        {"Total stock length (mm)", mm(snapshot.stockLengthMm), "reportStockLengthTotal"},
        {"Used span including gaps (mm)", mm(snapshot.spanMm), "reportSpanTotal"},
        {"Remnant including reserved tail (mm)", mm(snapshot.remnantMm), "reportRemnantTotal"},
        {"Weighted utilization", mm(snapshot.utilization) + "%", "reportUtilizationTotal"}};
    int row = 0;
    for (const auto &[name, value, id] : values) {
        grid->addWidget(label(totals, name), row, 0);
        auto *valueLabel = label(totals, value, id);
        valueLabel->setAlignment(Qt::AlignRight);
        grid->addWidget(valueLabel, row++, 1);
    }
    layout->addWidget(totals);
    std::vector<QStringList> demand;
    bool overplaced = false;
    for (const auto &p : snapshot.parts) {
        demand.push_back({s(p.source.name) + " · L" + mm(p.source.lengthMm), QString::number(p.source.demand), count(p.placed), count(p.unplaced), count(p.overplaced)});
        overplaced |= p.overplaced > 0;
    }
    layout->addWidget(table(page, {"Part name", "Requested", "Placed", "Unplaced", "Overplaced"}, demand, {20, 20, 20, 20, 20}, 620));
    auto *note = label(page, (overplaced ? QString("Some placed counts exceed requested demand. ") : QString()) +
                                 "Span includes inter-part gaps. Remnant includes reserved tail. Quantities and lengths are available; cutting geometry, prices and output are not available in this version.");
    note->setWordWrap(true);
    note->setFixedWidth(620);
    note->setMinimumHeight(55);
    note->setStyleSheet("color:#555;font:12px 'Times New Roman';");
    layout->addSpacing(10);
    layout->addWidget(note);
    layout->addStretch();
    layout->activate();
    page->setFixedHeight(std::max(1040, layout->sizeHint().height()));
    return page;
}

// Live CF-03 paper renderer (with real pricing, contour count, cutting length, user template modules & columns)
QWidget *liveCf03Paper(const ReportSnapshot &snapshot,
                       const ReportUserTemplate &tmpl,
                       SystemUnitMode unitMode,
                       int paperWidth,
                       bool editViewMode,
                       QWidget *parent) {
    const int contentW = std::max(560, paperWidth - 88);
    auto *page = new QWidget(parent);
    page->setObjectName("reportPaper");
    page->setFixedWidth(paperWidth);
    page->setStyleSheet("QWidget#reportPaper {background:white;border:1px solid #aaa;}"
                        "QLabel {font:13px 'Times New Roman';color:black;border:0;background:transparent;}");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(44, 32, 44, 32);
    layout->setSpacing(0);

    const QString unitLbl = QString::fromLatin1(systemUnitSuffix(unitMode));
    const auto fmtLen = [unitMode](double mmVal) { return mm(mmToSystemUnit(mmVal, unitMode)); };
    const bool isBuiltinTmpl = (tmpl.id == "builtin-simple" || tmpl.id == "builtin-detailed");
    const bool showPriceCols = isBuiltinTmpl ? (snapshot.grandTotalPrice > 0.0) : tmpl.colPrice;
    const QString sym = s(snapshot.priceSymbol.empty() ? currencySymbolForUnit(snapshot.priceUnit) : snapshot.priceSymbol);
    const QString priceColHead = QStringLiteral("Price(%1)").arg(sym);
    const QString titleStr = tmpl.titleText.empty() ? QStringLiteral("Nest report") : s(tmpl.titleText);
    const QString remarkStr = tmpl.remarkText.empty() ? QStringLiteral("Nest report") : s(tmpl.remarkText);

    if (editViewMode) {
        auto *hdrBanner = new QWidget(page);
        auto *hdrRow = new QHBoxLayout(hdrBanner);
        hdrRow->setContentsMargins(0, 0, 0, 8);
        hdrRow->setSpacing(14);

        auto *logoBox = label(hdrBanner, QStringLiteral("Click to add\nimage"), "reportLogoPlaceholder");
        logoBox->setAlignment(Qt::AlignCenter);
        logoBox->setFixedSize(98, 64);
        logoBox->setStyleSheet("border:1px solid #666;color:#64748b;font:11px 'Segoe UI';background:#ffffff;");
        hdrRow->addWidget(logoBox, 0, Qt::AlignTop);

        auto *midCol = new QVBoxLayout;
        midCol->setSpacing(6);
        auto *title = label(hdrBanner, titleStr, "reportPaperTitle");
        title->setAlignment(Qt::AlignCenter);
        title->setFixedHeight(36);
        title->setStyleSheet("font:24px 'Times New Roman';letter-spacing:1.5px;border:1px solid #94a3b8;background:#ffffff;");
        midCol->addWidget(title);

        auto *remRow = new QHBoxLayout;
        remRow->setSpacing(8);
        auto *remLbl = label(hdrBanner, QStringLiteral("Remark:"));
        remLbl->setStyleSheet("font:11px 'Segoe UI';color:#334155;");
        remRow->addWidget(remLbl);
        auto *rule = label(hdrBanner, remarkStr, "reportPaperRemark");
        rule->setFixedHeight(22);
        rule->setStyleSheet("font:11px 'Times New Roman';border:1px solid #cbd5e1;padding-left:6px;background:#ffffff;");
        remRow->addWidget(rule, 1);
        midCol->addLayout(remRow);

        hdrRow->addLayout(midCol, 1);
        hdrBanner->setStyleSheet("QWidget { border-bottom:1px solid #222; }");
        layout->addWidget(hdrBanner);
        layout->addSpacing(18);
    } else {
        auto *title = label(page, titleStr, "reportPaperTitle");
        title->setAlignment(Qt::AlignCenter);
        title->setStyleSheet("font:26px 'Times New Roman';letter-spacing:1.5px;");
        title->setFixedHeight(32);
        layout->addWidget(title);
        layout->addSpacing(8);

        auto *rule = label(page, remarkStr, "reportPaperRemark");
        rule->setFixedHeight(26);
        rule->setStyleSheet("font:11px 'Times New Roman';border-bottom:1px solid #222;padding-bottom:9px;");
        layout->addWidget(rule);
        layout->addSpacing(22);
    }

    QStringList keys;
    for (const auto &part : snapshot.parts) {
        if (!keys.contains(s(part.source.sectionKey))) keys << s(part.source.sectionKey);
    }
    auto parts = [&](const QString &key) {
        std::vector<std::size_t> found;
        for (std::size_t i = 0; i < snapshot.parts.size(); ++i)
            if (s(snapshot.parts[i].source.sectionKey) == key) found.push_back(i);
        return found;
    };
    auto rows = [&](const QString &key) {
        std::vector<const ReportRow *> found;
        for (const auto &r : snapshot.rows)
            if (s(r.sectionKey) == key) found.push_back(&r);
        return found;
    };
    auto heading = [&](const QString &text, const QString &name) {
        auto *item = label(page, text, name);
        item->setStyleSheet("font:bold 16px 'Times New Roman';");
        item->setFixedHeight(22);
        layout->addWidget(item);
    };

    int secCounter = 0;
    auto group = [&](const QString &key, std::size_t typeCount, std::int64_t totalCount, const QString &extra = QString()) {
        ++secCounter;
        const auto indices = parts(key);
        const QString section = indices.empty() ? key : s(snapshot.parts[indices[0]].source.sectionLabel);
        auto *line = new QWidget(page);
        auto *box = new QHBoxLayout(line);
        box->setContentsMargins(0, 0, 0, 0);
        box->setSpacing(9);
        if (tmpl.showSectionThumbnail) {
            auto *icon = label(line, "");
            icon->setFixedSize(30, 22);
            icon->setStyleSheet("border:1.5px solid #2563eb;background:#eff6ff;border-radius:3px;");
            box->addWidget(icon);
        }
        QStringList segs;
        if (tmpl.showSectionNumber) segs << QStringLiteral("No.%1").arg(secCounter);
        if (tmpl.showSectionName) segs << QStringLiteral("Section: %1").arg(section);
        if (tmpl.showPartType && typeCount > 0) segs << QStringLiteral("Part type: %1").arg(typeCount);
        if (tmpl.showTotalPartCount && totalCount >= 0) segs << QStringLiteral("Total part count: %1").arg(count(totalCount));
        if (!extra.isEmpty()) segs << extra;

        auto *text = label(line, segs.join(QStringLiteral("   ")));
        text->setWordWrap(true);
        box->addWidget(text, 1);
        text->ensurePolished();
        const int h = QFontMetrics(text->font())
                          .boundingRect(QRect(0, 0, std::max(200, contentW - 42), 100000), Qt::TextWordWrap, text->text())
                          .height();
        line->setFixedHeight(std::max(28, h));
        layout->addSpacing(6);
        layout->addWidget(line);
        layout->addSpacing(6);
    };

    auto addTable = [&](const QStringList &heads, const std::vector<QStringList> &values, const std::vector<int> &weights) {
        layout->addWidget(table(page, heads, values, weights, contentW));
        layout->addSpacing(10);
    };

    // 1. Part info
    if (tmpl.showPartInfo) {
        secCounter = 0;
        heading("Part info:", "reportPartSection");
        for (const auto &key : keys) {
            const auto indices = parts(key);
            std::int64_t placed = 0;
            double secPrice = 0.0;
            for (const auto i : indices) {
                placed += snapshot.parts[i].placed;
                secPrice += snapshot.parts[i].totalPrice;
            }
            group(key, indices.size(), placed,
                  showPriceCols ? QStringLiteral("Price(%1): %2").arg(sym, money(secPrice)) : QString());

            QStringList heads;
            std::vector<int> weights;
            if (tmpl.colNumber) { heads << "Number"; weights.push_back(8); }
            if (tmpl.colPartName) { heads << "Part name"; weights.push_back(26); }
            if (tmpl.colCount) { heads << "Count"; weights.push_back(11); }
            if (tmpl.colPartLength) { heads << QStringLiteral("Part length(%1)").arg(unitLbl); weights.push_back(13); }
            if (tmpl.colContourCount) { heads << "Contour count"; weights.push_back(11); }
            if (tmpl.colCuttingLength) { heads << QStringLiteral("Cutting length(%1)").arg(unitLbl); weights.push_back(14); }
            if (showPriceCols) {
                heads << QStringLiteral("Unit price(%1)").arg(sym);
                weights.push_back(11);
                heads << priceColHead;
                weights.push_back(12);
            }
            if (tmpl.colThumbnail) { heads << "Thumbnail"; weights.push_back(10); }
            if (heads.isEmpty()) {
                heads = {"Part name", "Count"};
                weights = {70, 30};
            }

            std::vector<QStringList> values;
            for (const auto i : indices) {
                const auto &p = snapshot.parts[i];
                QStringList row;
                if (tmpl.colNumber) row << QString::number(i + 1);
                if (tmpl.colPartName) row << s(p.source.name);
                if (tmpl.colCount) row << count(p.placed) + "/" + QString::number(p.source.demand);
                if (tmpl.colPartLength) row << fmtLen(p.source.lengthMm);
                if (tmpl.colContourCount) row << (p.source.contourCount >= 0 ? count(p.source.contourCount) : QStringLiteral("0"));
                if (tmpl.colCuttingLength) row << fmtLen(std::max(0.0, p.source.cuttingLengthMm));
                if (showPriceCols) {
                    row << money(p.unitPrice);
                    row << money(p.totalPrice);
                }
                if (tmpl.colThumbnail) row << "[tube]";
                if (row.isEmpty()) row << s(p.source.name) << count(p.placed);
                values.push_back(std::move(row));
            }
            addTable(heads, values, weights);
        }
    }

    // 2. Tube info
    if (tmpl.showTubeInfo) {
        secCounter = 0;
        layout->addSpacing(8);
        heading("Tube info:", "reportTubeSection");
        for (const auto &key : keys) {
            group(key, 0, -1);
            struct TubeBucket {
                double stockLen = 0.0;
                double cutDist = 0.0;
                std::int64_t count = 0;
            };
            std::vector<TubeBucket> buckets;
            for (const auto *r : rows(key)) {
                const double cd = r->cutDistanceMm >= 0.0 ? r->cutDistanceMm : r->tailMm;
                auto found = std::find_if(buckets.begin(), buckets.end(), [&](const TubeBucket &b) {
                    return std::abs(b.stockLen - r->stockLengthMm) < .001 && std::abs(b.cutDist - cd) < .001;
                });
                if (found == buckets.end()) buckets.push_back({r->stockLengthMm, cd, r->repeats});
                else found->count += r->repeats;
            }
            std::vector<QStringList> values;
            for (std::size_t i = 0; i < buckets.size(); ++i) {
                values.push_back({
                    QString::number(i + 1),
                    count(buckets[i].count),
                    fmtLen(buckets[i].stockLen),
                    fmtLen(buckets[i].cutDist)
                });
            }
            addTable({"Number", "Tube count (used)", QStringLiteral("Tube length(%1)").arg(unitLbl), QStringLiteral("Cut distance(%1)").arg(unitLbl)}, values, {12, 26, 31, 31});
        }
    }

    // 3. Nest summary
    if (tmpl.showNestSummary) {
        secCounter = 0;
        layout->addSpacing(8);
        heading("Nest summary:", "reportSummarySection");
        for (const auto &key : keys) {
            std::int64_t stocks = 0;
            double secPrice = 0.0;
            std::vector<QStringList> values;
            for (const auto *r : rows(key)) {
                stocks += r->repeats;
                secPrice += r->totalPrice;
                values.push_back({
                    s(r->name),
                    QString::number(r->repeats),
                    count(r->partCount),
                    fmtLen(r->stockLengthMm),
                    fmtLen(r->remnantMm),
                    mm(r->utilization) + "%",
                    count(std::max<std::int64_t>(0, r->contourCount)),
                    fmtLen(std::max(0.0, r->cuttingLengthMm)),
                    money(r->totalPrice)
                });
            }
            group(key, 0, -1, QStringLiteral("Tube count: %1   %2: %3").arg(count(stocks), priceColHead, money(secPrice)));
            addTable({"Nesting result", "Count", "Part count of\nsingle tube",
                      QStringLiteral("Tube length\n(%1)").arg(unitLbl),
                      QStringLiteral("Remnant length\n(%1)").arg(unitLbl),
                      "Utilization", "Contour\ncount",
                      QStringLiteral("Cutting length\n(%1)").arg(unitLbl), priceColHead},
                     values, {19, 6, 12, 10, 11, 10, 8, 13, 11});
        }
    }

    // 4. Nest list
    if (tmpl.showNestList) {
        secCounter = 0;
        layout->addSpacing(8);
        heading("Nest list:", "reportListSection");
        for (const auto &key : keys) {
            std::int64_t placed = 0;
            std::int64_t secContours = 0;
            double secCutLen = 0.0;
            double secPrice = 0.0;
            for (const auto index : parts(key)) placed += snapshot.parts[index].placed;
            for (const auto *r : rows(key)) {
                secContours += std::max<std::int64_t>(0, r->contourCount) * r->repeats;
                secCutLen += std::max(0.0, r->cuttingLengthMm) * static_cast<double>(r->repeats);
                secPrice += r->totalPrice;
            }
            group(key, 0, placed,
                  QStringLiteral("Contour count: %1   Cutting length(%2): %3   %4: %5")
                      .arg(count(secContours), unitLbl, fmtLen(secCutLen), priceColHead, money(secPrice)));

            for (const auto *r : rows(key)) {
                addTable({"Nesting result", "Count", "Part count of\nsingle tube",
                          QStringLiteral("Tube length\n(%1)").arg(unitLbl),
                          QStringLiteral("Remnant length\n(%1)").arg(unitLbl), "Utilization", priceColHead},
                         {{s(r->name), QString::number(r->repeats), count(r->partCount), fmtLen(r->stockLengthMm), fmtLen(r->remnantMm), mm(r->utilization) + "%", money(r->totalPrice)}},
                         {28, 8, 13, 14, 15, 11, 11});
                std::vector<QStringList> values;
                std::size_t number = 0;
                for (const auto &[index, perStock] : r->sourceCounts) {
                    const auto &part = snapshot.parts[index];
                    const double lineVal = part.unitPrice * static_cast<double>(perStock * r->repeats);
                    values.push_back({
                        QString::number(++number),
                        s(part.source.name),
                        QString::number(r->repeats),
                        count(perStock),
                        fmtLen(part.source.lengthMm),
                        money(part.unitPrice),
                        money(lineVal),
                        "[tube]"
                    });
                }
                addTable({"Number", "Part name", "Count\nstock repeats", "Same-part count\nof single tube",
                          QStringLiteral("Part length(%1)").arg(unitLbl),
                          QStringLiteral("Unit price(%1)").arg(sym), priceColHead, "Thumbnail"},
                         values, {8, 28, 10, 14, 12, 10, 10, 8});
                layout->addSpacing(8);
            }
        }
    }

    // 5. Totals
    layout->addSpacing(24);
    auto *totalRule = label(page, "");
    totalRule->setFixedSize(std::min(620, contentW), 1);
    totalRule->setStyleSheet("background:#666;");
    layout->addWidget(totalRule);
    layout->addSpacing(10);
    heading("Totals", "reportTotalsSection");
    auto *totals = new QWidget(page);
    totals->setFixedWidth(std::min(620, contentW));
    auto *grid = new QGridLayout(totals);
    grid->setContentsMargins(0, 10, 0, 10);
    const std::vector<std::tuple<QString, QString, QString>> values{
        {"Placed parts", count(snapshot.partCount), "reportPlacedTotal"},
        {"Stocks used", count(snapshot.stockCount), "reportStockTotal"},
        {QStringLiteral("Total stock length (%1)").arg(unitLbl), fmtLen(snapshot.stockLengthMm), "reportStockLengthTotal"},
        {QStringLiteral("Used span including gaps (%1)").arg(unitLbl), fmtLen(snapshot.spanMm), "reportSpanTotal"},
        {QStringLiteral("Remnant including reserved tail (%1)").arg(unitLbl), fmtLen(snapshot.remnantMm), "reportRemnantTotal"},
        {"Weighted utilization", mm(snapshot.utilization) + "%", "reportUtilizationTotal"},
        {"Total contour count", count(snapshot.totalContourCount), "reportContourTotal"},
        {QStringLiteral("Total cutting length (%1)").arg(unitLbl), fmtLen(snapshot.totalCuttingLengthMm), "reportCuttingLengthTotal"},
        {QStringLiteral("Grand total price (%1)").arg(sym), money(snapshot.grandTotalPrice), "reportGrandPriceTotal"}
    };
    int row = 0;
    for (const auto &[name, value, id] : values) {
        grid->addWidget(label(totals, name), row, 0);
        auto *valueLabel = label(totals, value, id);
        valueLabel->setAlignment(Qt::AlignRight);
        grid->addWidget(valueLabel, row++, 1);
    }
    layout->addWidget(totals);

    std::vector<QStringList> demand;
    for (const auto &p : snapshot.parts) {
        demand.push_back({
            s(p.source.name) + " · L" + fmtLen(p.source.lengthMm),
            QString::number(p.source.demand),
            count(p.placed),
            money(p.unitPrice),
            money(p.totalPrice)
        });
    }
    layout->addWidget(table(page, {"Part name", "Requested", "Placed", QStringLiteral("Unit price(%1)").arg(sym), priceColHead},
                            demand, {34, 14, 14, 19, 19}, std::min(620, contentW)));

    layout->addStretch();
    layout->activate();
    page->setFixedHeight(std::max(1040, layout->sizeHint().height()));
    return page;
}

} // namespace

// ============================================================================
// ReportsDialog Constructors & Setup
// ============================================================================
ReportsDialog::ReportsDialog(ReportSnapshot snapshot, QWidget *owner)
    : QDialog(owner, Qt::Dialog | Qt::FramelessWindowHint),
      controller_(nullptr),
      snapshot_(std::move(snapshot)),
      workingTemplate_(builtinSimpleReportTemplate()) {
    initShell(owner);
    render();
    arrange();
}

ReportsDialog::ReportsDialog(DocumentController &controller, QWidget *owner)
    : QDialog(owner, Qt::Dialog | Qt::FramelessWindowHint),
      controller_(&controller),
      snapshot_(controller.liveReportSnapshot()),
      workingTemplate_(builtinSimpleReportTemplate()) {
    initShell(owner);
    syncUserTemplateList();
    render();
    arrange();
}

void ReportsDialog::initShell(QWidget *owner) {
    setObjectName("reportsDialog");
    setWindowTitle("Nesting report");
    setWindowModality(Qt::WindowModal);
    resize(owner ? owner->size() : QSize(1366, 768));
    setMinimumSize(960, 500);
    setStyleSheet(
        "QDialog#reportsDialog {background:#f0f0f0;} "
        "QLabel {color:#163b68;font:12px 'Segoe UI';} "
        "QPushButton {background:#fafafa;color:#163b68;border:1px solid #aaa;font:11px 'Segoe UI';padding:4px 1px;} "
        "QPushButton:hover {background:#dfebfa;border-color:#799ac0;} "
        "QPushButton:disabled {color:#888;background:#eee;}");

    title_ = label(this, QStringLiteral("▣  Nesting report"));
    title_->setStyleSheet("background:#f4f4f4;");
    close_ = button(this, QStringLiteral("×"), "reportClose");
    close_->setAccessibleName("Close Nesting report");
    close_->setStyleSheet("border:0;background:transparent;font-size:20px;");
    connect(close_, &QPushButton::clicked, this, &QDialog::reject);

    sidebar_ = new QWidget(this);
    sidebar_->setStyleSheet("background:white;");
    importBtn_ = button(sidebar_, "Import template", "reportImportTemplate");
    importBtn_->setGeometry(6, 6, 92, 27);
    exportTemplateBtn_ = button(sidebar_, "Export template", "reportExportTemplate");
    exportTemplateBtn_->setGeometry(104, 6, 92, 27);

    simple_ = button(sidebar_, "▤ Simple template", "reportSimple");
    simple_->setGeometry(15, 47, 178, 23);
    detailedButton_ = button(sidebar_, "▤ Detailed template", "reportDetailed");
    detailedButton_->setGeometry(15, 70, 178, 23);
    for (auto *item : {simple_, detailedButton_}) {
        item->setMinimumHeight(23);
        item->setCheckable(true);
        item->setStyleSheet(
            "QPushButton {text-align:left;background:white;border:1px solid transparent;padding:2px 3px;font:12px 'Segoe UI';} "
            "QPushButton:checked {background:#bdcfe3;border:1px dotted #777;}");
    }

    auto *user = label(sidebar_, "User template");
    user->setGeometry(15, 101, 145, 22);
    user->setStyleSheet("font:bold 13px 'Segoe UI';color:black;");

    if (controller_) {
        deleteUserTemplateBtn_ = button(sidebar_, QStringLiteral("−"), "reportDeleteUserTemplate");
        deleteUserTemplateBtn_->setGeometry(168, 100, 26, 22);
        deleteUserTemplateBtn_->setMinimumHeight(20);
        deleteUserTemplateBtn_->setToolTip(QStringLiteral("Delete selected user template"));
        deleteUserTemplateBtn_->setEnabled(false);

        userTemplateList_ = new QListWidget(sidebar_);
        userTemplateList_->setObjectName(QStringLiteral("reportUserTemplateList"));
        userTemplateList_->setGeometry(12, 125, 184, 168);
        userTemplateList_->setStyleSheet(
            "QListWidget {background:#ffffff;border:1px solid #e2e8f0;font:11px 'Segoe UI';color:#163b68;} "
            "QListWidget::item {padding:3px 6px;} "
            "QListWidget::item:selected {background:#bdcfe3;color:#0f172a;}");
    }

    quoteBtn_ = button(sidebar_, "Quotation config                       ⚒", "reportQuotation");
    quoteBtn_->setGeometry(0, 301, 208, 44);
    quoteBtn_->setStyleSheet(
        "text-align:left;background:white;border:0;border-top:5px solid #f0f0f0;padding:6px;font:12px 'Segoe UI';");

    toolbar_ = new QWidget(this);
    toolbar_->setStyleSheet("background:white;");
    saveBtn_ = button(toolbar_, "Save template", "reportSaveTemplate");
    saveBtn_->setGeometry(6, 8, 84, 27);
    saveBtn_->setEnabled(false);
    saveBtn_->setToolTip("Built-in templates are read-only");
    saveAsBtn_ = button(toolbar_, "Save as new template", "reportSaveAs");
    saveAsBtn_->setGeometry(94, 8, 120, 27);
    excelBtn_ = button(toolbar_, "Export excel file", "reportExcel");
    excelBtn_->setGeometry(514, 8, 92, 27);
    pdfBtn_ = button(toolbar_, "Export pdf file", "reportPdf");
    pdfBtn_->setGeometry(611, 8, 82, 27);
    printBtn_ = button(toolbar_, "Printing", "reportPrinting");
    printBtn_->setGeometry(698, 8, 50, 27);

    scope_ = label(this, controller_ ? "All nesting results · Live quotation & templates" : "All nesting results · Read-only", "reportScope");
    templateLabel_ = label(this, "Simple template", "reportTemplateLabel");
    templateLabel_->setAlignment(Qt::AlignRight);

    previewTab_ = label(this, "Print preview");
    previewTab_->setStyleSheet("background:#f7f7f7;border:1px solid #aaa;padding:5px 7px;font:11px 'Segoe UI';");

    if (controller_) {
        reportViewTabBtn_ = button(this, "Report view", "reportEditViewTabBtn");
        reportViewTabBtn_->setCheckable(true);
        reportViewTabBtn_->setMinimumHeight(26);
        reportViewTabBtn_->hide();

        printPreviewTabBtn_ = button(this, "Print preview", "reportPrintPreviewTabBtn");
        printPreviewTabBtn_->setCheckable(true);
        printPreviewTabBtn_->setMinimumHeight(26);
        printPreviewTabBtn_->hide();

        const QString tabStyle = QStringLiteral(
            "QPushButton {background:#e5e7eb;border:1px solid #aaa;padding:3px 8px;font:11px 'Segoe UI';color:#1e293b;} "
            "QPushButton:checked {background:#ffffff;border-bottom-color:#ffffff;font-weight:bold;}");
        reportViewTabBtn_->setStyleSheet(tabStyle);
        printPreviewTabBtn_->setStyleSheet(tabStyle);

        buildInspectorPanel();
    }

    preview_ = new QScrollArea(this);
    preview_->setObjectName("reportPreview");
    preview_->setFocusPolicy(Qt::StrongFocus);
    preview_->setWidgetResizable(false);
    preview_->setStyleSheet("QScrollArea {background:#d1d1d1;border:1px solid #aaa;} QScrollArea>QWidget {background:#d1d1d1;}");

    status_ = label(this, "", "reportStatus");
    status_->setStyleSheet("border-top:1px solid #bbb;padding-left:10px;color:#555;font:11px 'Segoe UI';");

    if (!controller_) {
        const std::vector<std::pair<QPushButton *, QString>> deferred{
            {importBtn_, "Import template"},
            {exportTemplateBtn_, "Export template"},
            {saveAsBtn_, "Save as new template"},
            {excelBtn_, "Export excel file"},
            {pdfBtn_, "Export pdf file"},
            {printBtn_, "Printing"},
            {quoteBtn_, "Quotation config"}};
        for (const auto &[item, action] : deferred) {
            connect(item, &QPushButton::clicked, this, [this, action] { showScopeNotice(action); });
        }
        connect(simple_, &QPushButton::clicked, this, [this] {
            detailed_ = false;
            render();
        });
        connect(detailedButton_, &QPushButton::clicked, this, [this] {
            detailed_ = true;
            render();
        });
    } else {
        connect(simple_, &QPushButton::clicked, this, [this] { selectBuiltInTemplate(false); });
        connect(detailedButton_, &QPushButton::clicked, this, [this] { selectBuiltInTemplate(true); });

        connect(userTemplateList_, &QListWidget::currentRowChanged, this, [this](int row) {
            if (syncingInspector_ || row < 0) return;
            const auto &tmpls = controller_->reportUserTemplates();
            if (row >= static_cast<int>(tmpls.size())) return;
            activeUserTemplateIdx_ = row;
            workingTemplate_ = tmpls[static_cast<std::size_t>(row)];
            editViewMode_ = true;
            loadTemplateIntoInspector(workingTemplate_);
            render();
            arrange();
        });

        connect(deleteUserTemplateBtn_, &QPushButton::clicked, this, [this] {
            deleteSelectedUserTemplate();
        });

        connect(reportViewTabBtn_, &QPushButton::clicked, this, [this] { setReportEditViewMode(true); });
        connect(printPreviewTabBtn_, &QPushButton::clicked, this, [this] { setReportEditViewMode(false); });

        connect(saveAsBtn_, &QPushButton::clicked, this, [this] {
            if (!controller_) return;
            const auto &tmpls = controller_->reportUserTemplates();
            const QString baseName = s(activeTemplate().name.empty() ? "Detailed template" : activeTemplate().name);
            QString candidate = baseName;
            int suffix = 1;
            while (std::any_of(tmpls.begin(), tmpls.end(),
                               [&](const ReportUserTemplate &t) { return s(t.name) == candidate; })) {
                candidate = QStringLiteral("%1 (%2)").arg(baseName).arg(++suffix);
            }
            QString err;
            if (!saveAsNewTemplate(candidate, &err) && !err.isEmpty()) {
                status_->setText(err);
            } else {
                status_->setText(QStringLiteral("Created user template '%1'.").arg(candidate));
            }
        });

        connect(saveBtn_, &QPushButton::clicked, this, [this] {
            QString err;
            if (saveCurrentUserTemplate(&err)) {
                status_->setText(QStringLiteral("Saved template '%1'.").arg(s(workingTemplate_.name)));
            } else if (!err.isEmpty()) {
                status_->setText(err);
            }
        });

        connect(importBtn_, &QPushButton::clicked, this, [this] {
            const QString file = QFileDialog::getOpenFileName(
                this, QStringLiteral("Import Report Template"), QString(),
                QStringLiteral("Report Template (*.json);;All Files (*.*)"));
            if (file.isEmpty()) return;
            QString err;
            if (!importTemplateFromPath(file, &err) && !err.isEmpty()) status_->setText(err);
        });

        connect(exportTemplateBtn_, &QPushButton::clicked, this, [this] {
            const ReportUserTemplate cur = activeTemplate();
            const QString defName = s(cur.name.empty() ? "report-template" : cur.name) + QStringLiteral(".json");
            const QString file = QFileDialog::getSaveFileName(
                this, QStringLiteral("Export Report Template"), defName,
                QStringLiteral("Report Template (*.json)"));
            if (file.isEmpty()) return;
            QString err;
            if (exportTemplateToPath(file, &err)) {
                status_->setText(QStringLiteral("Exported template to %1").arg(file));
            } else if (!err.isEmpty()) {
                status_->setText(err);
            }
        });

        connect(quoteBtn_, &QPushButton::clicked, this, [this] {
            QuotationConfigDialog qdlg(*controller_, this);
            if (qdlg.exec() == QDialog::Accepted) {
                refreshFromController();
            }
        });

        connect(excelBtn_, &QPushButton::clicked, this, [this] {
            const QString file = QFileDialog::getSaveFileName(
                this, QStringLiteral("Export Excel Report"), QStringLiteral("Nesting_Report.xlsx"),
                QStringLiteral("Excel Workbook (*.xlsx);;Excel SpreadsheetML (*.xml)"));
            if (file.isEmpty()) return;
            QString err;
            if (exportExcelToPath(file, &err)) {
                status_->setText(QStringLiteral("Exported Excel report: %1").arg(file));
            } else if (!err.isEmpty()) {
                status_->setText(err);
            }
        });

        connect(pdfBtn_, &QPushButton::clicked, this, [this] {
            const QString file = QFileDialog::getSaveFileName(
                this, QStringLiteral("Export PDF Report"), QStringLiteral("Nesting_Report.pdf"),
                QStringLiteral("PDF Files (*.pdf)"));
            if (file.isEmpty()) return;
            QString err;
            if (exportPdfToPath(file, &err)) {
                status_->setText(QStringLiteral("Exported PDF report: %1").arg(file));
            } else if (!err.isEmpty()) {
                status_->setText(err);
            }
        });

        connect(printBtn_, &QPushButton::clicked, this, [this] {
            if (snapshot_.status != ReportStatus::Ready) {
                status_->setText(s(snapshot_.reason));
                return;
            }
            QPrinter printer(QPrinter::HighResolution);
            QPrintDialog pd(&printer, this);
            pd.setWindowTitle(QStringLiteral("Print Nesting Report"));
            if (pd.exec() == QDialog::Accepted) {
                QString err;
                if (renderToPrinter(printer, &err)) {
                    status_->setText(QStringLiteral("Sent Nesting report to printer."));
                } else if (!err.isEmpty()) {
                    status_->setText(err);
                }
            }
        });
    }

    const std::vector<QWidget *> cycle{
        close_, importBtn_, exportTemplateBtn_, simple_, detailedButton_,
        quoteBtn_, saveAsBtn_, excelBtn_, pdfBtn_, printBtn_, preview_};
    for (std::size_t i = 1; i < cycle.size(); ++i) setTabOrder(cycle[i - 1], cycle[i]);
    setTabOrder(cycle.back(), cycle.front());
}

void ReportsDialog::buildInspectorPanel() {
    inspectorPanel_ = new QWidget(this);
    inspectorPanel_->setObjectName(QStringLiteral("reportTemplateInspector"));
    inspectorPanel_->setStyleSheet(
        "QWidget#reportTemplateInspector {background:#ffffff;border:1px solid #aaa;} "
        "QGroupBox {font:bold 11px 'Segoe UI';color:#1e293b;border:1px solid #cbd5e1;margin-top:8px;padding-top:8px;} "
        "QGroupBox::title {subcontrol-origin:margin;left:8px;padding:0 3px;} "
        "QCheckBox, QLabel {font:11px 'Segoe UI';color:#1e293b;} "
        "QLineEdit {background:#ffffff;border:1px solid #94a3b8;padding:2px 5px;font:11px 'Segoe UI';color:#0f172a;}");

    auto *lay = new QVBoxLayout(inspectorPanel_);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(6);

    auto *hdrGroup = new QGroupBox(QStringLiteral("Header && Remark"), inspectorPanel_);
    auto *hdrGrid = new QGridLayout(hdrGroup);
    hdrGrid->setContentsMargins(8, 6, 8, 6);
    hdrGrid->setSpacing(4);
    hdrGrid->addWidget(new QLabel(QStringLiteral("Title:"), hdrGroup), 0, 0);
    inspTitleEdit_ = new QLineEdit(QStringLiteral("Nest report"), hdrGroup);
    inspTitleEdit_->setObjectName(QStringLiteral("reportTitleEdit"));
    hdrGrid->addWidget(inspTitleEdit_, 0, 1);
    hdrGrid->addWidget(new QLabel(QStringLiteral("Remark:"), hdrGroup), 1, 0);
    inspRemarkEdit_ = new QLineEdit(QStringLiteral("Nest report"), hdrGroup);
    inspRemarkEdit_->setObjectName(QStringLiteral("reportRemarkEdit"));
    hdrGrid->addWidget(inspRemarkEdit_, 1, 1);
    lay->addWidget(hdrGroup);

    auto makeCheck = [&](QWidget *p, const QString &txt, const QString &objName) {
        auto *cb = new QCheckBox(txt, p);
        cb->setObjectName(objName);
        connect(cb, &QCheckBox::toggled, this, [this](bool) {
            if (syncingInspector_) return;
            pullInspectorIntoWorkingTemplate();
            render();
        });
        return cb;
    };

    auto *modGroup = new QGroupBox(QStringLiteral("Module info"), inspectorPanel_);
    auto *modGrid = new QGridLayout(modGroup);
    modGrid->setContentsMargins(8, 6, 8, 6);
    modGrid->setSpacing(4);
    modPartInfo_ = makeCheck(modGroup, QStringLiteral("Part info"), QStringLiteral("inspModPartInfo"));
    modTubeInfo_ = makeCheck(modGroup, QStringLiteral("Tube info"), QStringLiteral("inspModTubeInfo"));
    modNestSummary_ = makeCheck(modGroup, QStringLiteral("Nest summary:"), QStringLiteral("inspModNestSummary"));
    modNestList_ = makeCheck(modGroup, QStringLiteral("Nest list:"), QStringLiteral("inspModNestList"));
    modGrid->addWidget(modPartInfo_, 0, 0);
    modGrid->addWidget(modTubeInfo_, 0, 1);
    modGrid->addWidget(modNestSummary_, 1, 0);
    modGrid->addWidget(modNestList_, 1, 1);
    lay->addWidget(modGroup);

    auto *secGroup = new QGroupBox(QStringLiteral("Section info"), inspectorPanel_);
    auto *secGrid = new QGridLayout(secGroup);
    secGrid->setContentsMargins(8, 6, 8, 6);
    secGrid->setSpacing(4);
    secNumber_ = makeCheck(secGroup, QStringLiteral("Section number"), QStringLiteral("inspSecNumber"));
    secThumb_ = makeCheck(secGroup, QStringLiteral("Section thumbnail"), QStringLiteral("inspSecThumb"));
    secName_ = makeCheck(secGroup, QStringLiteral("Section name"), QStringLiteral("inspSecName"));
    secPartType_ = makeCheck(secGroup, QStringLiteral("Part type"), QStringLiteral("inspSecPartType"));
    secTotalCount_ = makeCheck(secGroup, QStringLiteral("Total part count"), QStringLiteral("inspSecTotalCount"));
    secGrid->addWidget(secNumber_, 0, 0);
    secGrid->addWidget(secThumb_, 0, 1);
    secGrid->addWidget(secName_, 1, 0);
    secGrid->addWidget(secPartType_, 1, 1);
    secGrid->addWidget(secTotalCount_, 2, 0, 1, 2);
    lay->addWidget(secGroup);

    auto *colGroup = new QGroupBox(QStringLiteral("Part info"), inspectorPanel_);
    auto *colGrid = new QGridLayout(colGroup);
    colGrid->setContentsMargins(8, 6, 8, 6);
    colGrid->setSpacing(4);
    colNumber_ = makeCheck(colGroup, QStringLiteral("Number"), QStringLiteral("inspColNumber"));
    colPartName_ = makeCheck(colGroup, QStringLiteral("Part name"), QStringLiteral("inspColPartName"));
    colCount_ = makeCheck(colGroup, QStringLiteral("Count"), QStringLiteral("inspColCount"));
    colPartLength_ = makeCheck(colGroup, QStringLiteral("Part length"), QStringLiteral("inspColPartLength"));
    colContourCount_ = makeCheck(colGroup, QStringLiteral("Contour count"), QStringLiteral("inspColContourCount"));
    colCuttingLength_ = makeCheck(colGroup, QStringLiteral("Cutting length"), QStringLiteral("inspColCuttingLength"));
    colPrice_ = makeCheck(colGroup, QStringLiteral("Price"), QStringLiteral("inspColPrice"));
    colThumb_ = makeCheck(colGroup, QStringLiteral("Thumbnail"), QStringLiteral("inspColThumb"));
    colGrid->addWidget(colNumber_, 0, 0);
    colGrid->addWidget(colPartName_, 0, 1);
    colGrid->addWidget(colCount_, 1, 0);
    colGrid->addWidget(colPartLength_, 1, 1);
    colGrid->addWidget(colContourCount_, 2, 0);
    colGrid->addWidget(colCuttingLength_, 2, 1);
    colGrid->addWidget(colPrice_, 3, 0);
    colGrid->addWidget(colThumb_, 3, 1);
    lay->addWidget(colGroup);

    lay->addStretch(1);

    connect(inspTitleEdit_, &QLineEdit::textEdited, this, [this](const QString &) {
        if (syncingInspector_) return;
        pullInspectorIntoWorkingTemplate();
        render();
    });
    connect(inspRemarkEdit_, &QLineEdit::textEdited, this, [this](const QString &) {
        if (syncingInspector_) return;
        pullInspectorIntoWorkingTemplate();
        render();
    });

    inspectorPanel_->hide();
}

void ReportsDialog::syncUserTemplateList() {
    if (!controller_ || !userTemplateList_) return;
    syncingInspector_ = true;
    userTemplateList_->clear();
    const auto &tmpls = controller_->reportUserTemplates();
    for (const auto &t : tmpls) {
        userTemplateList_->addItem(QStringLiteral("▤ ") + s(t.name));
    }
    if (activeUserTemplateIdx_ >= 0 && activeUserTemplateIdx_ < static_cast<int>(tmpls.size())) {
        userTemplateList_->setCurrentRow(activeUserTemplateIdx_);
    } else {
        activeUserTemplateIdx_ = -1;
        userTemplateList_->clearSelection();
    }
    syncingInspector_ = false;
}

void ReportsDialog::loadTemplateIntoInspector(const ReportUserTemplate &t) {
    if (!inspectorPanel_) return;
    syncingInspector_ = true;
    inspTitleEdit_->setText(s(t.titleText));
    inspRemarkEdit_->setText(s(t.remarkText));
    modPartInfo_->setChecked(t.showPartInfo);
    modTubeInfo_->setChecked(t.showTubeInfo);
    modNestSummary_->setChecked(t.showNestSummary);
    modNestList_->setChecked(t.showNestList);
    secNumber_->setChecked(t.showSectionNumber);
    secThumb_->setChecked(t.showSectionThumbnail);
    secName_->setChecked(t.showSectionName);
    secPartType_->setChecked(t.showPartType);
    secTotalCount_->setChecked(t.showTotalPartCount);
    colNumber_->setChecked(t.colNumber);
    colPartName_->setChecked(t.colPartName);
    colCount_->setChecked(t.colCount);
    colPartLength_->setChecked(t.colPartLength);
    colContourCount_->setChecked(t.colContourCount);
    colCuttingLength_->setChecked(t.colCuttingLength);
    colPrice_->setChecked(t.colPrice);
    colThumb_->setChecked(t.colThumbnail);
    syncingInspector_ = false;
}

void ReportsDialog::pullInspectorIntoWorkingTemplate() {
    if (!inspectorPanel_) return;
    workingTemplate_.titleText = inspTitleEdit_->text().trimmed().isEmpty()
                                     ? std::string("Nest report")
                                     : inspTitleEdit_->text().trimmed().toStdString();
    workingTemplate_.remarkText = inspRemarkEdit_->text().trimmed().isEmpty()
                                      ? std::string("Nest report")
                                      : inspRemarkEdit_->text().trimmed().toStdString();
    workingTemplate_.showPartInfo = modPartInfo_->isChecked();
    workingTemplate_.showTubeInfo = modTubeInfo_->isChecked();
    workingTemplate_.showNestSummary = modNestSummary_->isChecked();
    workingTemplate_.showNestList = modNestList_->isChecked();
    workingTemplate_.showSectionNumber = secNumber_->isChecked();
    workingTemplate_.showSectionThumbnail = secThumb_->isChecked();
    workingTemplate_.showSectionName = secName_->isChecked();
    workingTemplate_.showPartType = secPartType_->isChecked();
    workingTemplate_.showTotalPartCount = secTotalCount_->isChecked();
    workingTemplate_.colNumber = colNumber_->isChecked();
    workingTemplate_.colPartName = colPartName_->isChecked();
    workingTemplate_.colCount = colCount_->isChecked();
    workingTemplate_.colPartLength = colPartLength_->isChecked();
    workingTemplate_.colContourCount = colContourCount_->isChecked();
    workingTemplate_.colCuttingLength = colCuttingLength_->isChecked();
    workingTemplate_.colPrice = colPrice_->isChecked();
    workingTemplate_.colThumbnail = colThumb_->isChecked();
}

ReportUserTemplate ReportsDialog::activeTemplate() const {
    if (activeUserTemplateIdx_ >= 0) {
        return workingTemplate_;
    }
    return detailed_ ? builtinDetailedReportTemplate() : builtinSimpleReportTemplate();
}

bool ReportsDialog::selectBuiltInTemplate(bool detailed) {
    detailed_ = detailed;
    activeUserTemplateIdx_ = -1;
    editViewMode_ = false;
    workingTemplate_ = detailed ? builtinDetailedReportTemplate() : builtinSimpleReportTemplate();
    if (userTemplateList_) {
        const QSignalBlocker blocker(userTemplateList_);
        userTemplateList_->clearSelection();
        userTemplateList_->setCurrentRow(-1);
    }
    render();
    arrange();
    return true;
}

bool ReportsDialog::selectUserTemplateByName(const QString &name) {
    if (!controller_) return false;
    const auto &tmpls = controller_->reportUserTemplates();
    for (int i = 0; i < static_cast<int>(tmpls.size()); ++i) {
        if (s(tmpls[static_cast<std::size_t>(i)].name) == name) {
            activeUserTemplateIdx_ = i;
            workingTemplate_ = tmpls[static_cast<std::size_t>(i)];
            editViewMode_ = true;
            if (userTemplateList_) {
                const QSignalBlocker blocker(userTemplateList_);
                userTemplateList_->setCurrentRow(i);
            }
            loadTemplateIntoInspector(workingTemplate_);
            render();
            arrange();
            return true;
        }
    }
    return false;
}

bool ReportsDialog::saveAsNewTemplate(const QString &name, QString *error) {
    if (!controller_) {
        if (error) *error = QStringLiteral("Controller unavailable.");
        return false;
    }
    const QString cleaned = name.trimmed();
    if (cleaned.isEmpty()) {
        if (error) *error = QStringLiteral("Template name cannot be empty.");
        return false;
    }
    auto tmpls = controller_->reportUserTemplates();
    if (std::any_of(tmpls.begin(), tmpls.end(), [&](const ReportUserTemplate &t) { return s(t.name) == cleaned; })) {
        if (error) *error = QStringLiteral("Template '%1' already exists.").arg(cleaned);
        return false;
    }
    ReportUserTemplate created = activeTemplate();
    const bool clonedFromBuiltin = (created.id == "builtin-simple" || created.id == "builtin-detailed");
    created.id = "user-tmpl-" + std::to_string(tmpls.size() + 1);
    created.name = cleaned.toStdString();
    if (clonedFromBuiltin) {
        created.colPrice = true;
        created.colContourCount = true;
        created.colCuttingLength = true;
    }
    tmpls.push_back(created);
    if (!controller_->setReportUserTemplates(tmpls, error)) return false;

    activeUserTemplateIdx_ = static_cast<int>(tmpls.size()) - 1;
    workingTemplate_ = created;
    editViewMode_ = true;
    syncUserTemplateList();
    loadTemplateIntoInspector(workingTemplate_);
    render();
    arrange();
    return true;
}

bool ReportsDialog::saveCurrentUserTemplate(QString *error) {
    if (!controller_ || activeUserTemplateIdx_ < 0) {
        if (error) *error = QStringLiteral("Built-in templates are read-only.");
        return false;
    }
    pullInspectorIntoWorkingTemplate();
    auto tmpls = controller_->reportUserTemplates();
    if (activeUserTemplateIdx_ >= static_cast<int>(tmpls.size())) {
        if (error) *error = QStringLiteral("Selected user template index out of range.");
        return false;
    }
    tmpls[static_cast<std::size_t>(activeUserTemplateIdx_)] = workingTemplate_;
    return controller_->setReportUserTemplates(tmpls, error);
}

bool ReportsDialog::deleteSelectedUserTemplate(QString *error) {
    if (!controller_ || activeUserTemplateIdx_ < 0) return false;
    auto tmpls = controller_->reportUserTemplates();
    if (activeUserTemplateIdx_ >= static_cast<int>(tmpls.size())) return false;
    tmpls.erase(tmpls.begin() + activeUserTemplateIdx_);
    if (!controller_->setReportUserTemplates(tmpls, error)) return false;
    activeUserTemplateIdx_ = -1;
    editViewMode_ = false;
    workingTemplate_ = detailed_ ? builtinDetailedReportTemplate() : builtinSimpleReportTemplate();
    syncUserTemplateList();
    render();
    arrange();
    return true;
}

void ReportsDialog::setReportEditViewMode(bool editView) {
    if (activeUserTemplateIdx_ < 0) {
        editViewMode_ = false;
    } else {
        editViewMode_ = editView;
    }
    render();
    arrange();
}

void ReportsDialog::refreshFromController() {
    if (!controller_) return;
    snapshot_ = controller_->liveReportSnapshot();
    syncUserTemplateList();
    render();
    arrange();
}

bool ReportsDialog::exportTemplateToPath(const QString &filePath, QString *error) const {
    const ReportUserTemplate cur = activeTemplate();
    const std::string bytes = io::writeReportTemplateJson(cur);
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = QStringLiteral("Failed to write report template file.");
        return false;
    }
    if (f.write(bytes.data(), static_cast<qint64>(bytes.size())) != static_cast<qint64>(bytes.size())) {
        if (error) *error = QStringLiteral("Incomplete write while saving report template.");
        return false;
    }
    return true;
}

bool ReportsDialog::importTemplateFromPath(const QString &filePath, QString *error) {
    if (!controller_) {
        if (error) *error = QStringLiteral("Controller unavailable.");
        return false;
    }
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open report template file.");
        return false;
    }
    const QByteArray raw = f.readAll();
    ReportUserTemplate imported;
    std::string parseErr;
    if (!io::readReportTemplateJson(std::string(raw.constData(), static_cast<std::size_t>(raw.size())),
                                    &imported, &parseErr)) {
        if (error) *error = QString::fromStdString(parseErr);
        return false;
    }
    auto tmpls = controller_->reportUserTemplates();
    std::string baseName = imported.name.empty() ? "Imported template" : imported.name;
    if (baseName == "Simple template" || baseName == "Detailed template") {
        baseName += " (User)";
    }
    std::string uniqueName = baseName;
    int suffix = 1;
    while (std::any_of(tmpls.begin(), tmpls.end(), [&](const ReportUserTemplate &t) { return t.name == uniqueName; })) {
        uniqueName = baseName + " (" + std::to_string(++suffix) + ")";
    }
    imported.name = uniqueName;
    if (imported.id.empty()) imported.id = "user-tmpl-" + std::to_string(tmpls.size() + 1);
    tmpls.push_back(imported);
    if (!controller_->setReportUserTemplates(tmpls, error)) return false;

    activeUserTemplateIdx_ = static_cast<int>(tmpls.size()) - 1;
    workingTemplate_ = imported;
    editViewMode_ = true;
    syncUserTemplateList();
    loadTemplateIntoInspector(workingTemplate_);
    render();
    arrange();
    return true;
}

bool ReportsDialog::exportExcelToPath(const QString &filePath, QString *error) {
    if (snapshot_.status != ReportStatus::Ready) {
        if (error) *error = s(snapshot_.reason.empty() ? "Report is not ready for Excel export." : snapshot_.reason);
        return false;
    }
    std::string stdErr;
    const SystemUnitMode unitMode = controller_ ? controller_->systemConfig().systemUnit : SystemUnitMode::Metric;
    if (!writeReportExcelFile(std::filesystem::u8path(filePath.toStdString()),
                              snapshot_, activeTemplate(), unitMode, &stdErr)) {
        if (error) *error = s(stdErr);
        return false;
    }
    return true;
}

bool ReportsDialog::exportPdfToPath(const QString &filePath, QString *error) {
    const SystemUnitMode unitMode = controller_ ? controller_->systemConfig().systemUnit : SystemUnitMode::Metric;
    return exportReportToPdfFile(filePath, snapshot_, activeTemplate(), error, nullptr, unitMode);
}

bool ReportsDialog::renderToPrinter(QPrinter &printer, QString *error) {
    const SystemUnitMode unitMode = controller_ ? controller_->systemConfig().systemUnit : SystemUnitMode::Metric;
    return renderReportToPrinter(printer, snapshot_, activeTemplate(), error, nullptr, unitMode);
}

// ============================================================================
// Layout & Rendering
// ============================================================================
void ReportsDialog::arrange() {
    if (!preview_) return;
    title_->setGeometry(0, 0, width(), 32);
    if (controller_) {
        title_->setContentsMargins(10, 4, 10, 4);
    } else {
        title_->setMargin(10);
    }
    close_->setGeometry(width() - 52, 1, 42, 30);
    sidebar_->setGeometry(10, 42, 208, 345);

    const bool showInspector = (controller_ != nullptr && activeUserTemplateIdx_ >= 0 && editViewMode_);
    int x = width() >= 1100 ? 307 : 242;
    int w = std::min(754, width() - x - 10);
    if (showInspector) {
        x = 228;
        const int inspW = 296;
        w = std::max(520, width() - x - inspW - 20);
        if (inspectorPanel_) {
            inspectorPanel_->setGeometry(x + w + 8, 42, inspW, std::max(180, height() - 81));
            inspectorPanel_->show();
        }
    } else if (inspectorPanel_) {
        inspectorPanel_->hide();
    }

    toolbar_->setGeometry(x, 42, w, 42);
    scope_->setGeometry(x + 4, 90, std::max(80, w - 190), 16);
    templateLabel_->setGeometry(x + w - 186, 90, 182, 16);

    if (controller_ && activeUserTemplateIdx_ >= 0 && reportViewTabBtn_ && printPreviewTabBtn_) {
        previewTab_->hide();
        reportViewTabBtn_->setGeometry(x, 111, 88, 26);
        printPreviewTabBtn_->setGeometry(x + 90, 111, 92, 26);
        reportViewTabBtn_->show();
        printPreviewTabBtn_->show();
    } else {
        if (reportViewTabBtn_) reportViewTabBtn_->hide();
        if (printPreviewTabBtn_) printPreviewTabBtn_->hide();
        previewTab_->setGeometry(x, 111, 84, 26);
        previewTab_->show();
    }

    preview_->setGeometry(x, 137, w, std::max(100, height() - 176));
    status_->setGeometry(0, height() - 29, width(), 29);

    if (excelBtn_) excelBtn_->move(w - 238, 8);
    if (pdfBtn_) pdfBtn_->move(w - 142, 8);
    if (printBtn_) printBtn_->move(w - 56, 8);
    if (auto *shade = findChild<QWidget *>("reportNoticeShade")) shade->setGeometry(rect());
}

void ReportsDialog::render() {
    const bool userSelected = (activeUserTemplateIdx_ >= 0);
    simple_->setChecked(!userSelected && !detailed_);
    detailedButton_->setChecked(!userSelected && detailed_);
    if (saveBtn_) {
        saveBtn_->setEnabled(userSelected);
        saveBtn_->setToolTip(userSelected ? QStringLiteral("Save changes to current user template")
                                          : QStringLiteral("Built-in templates are read-only"));
    }
    if (deleteUserTemplateBtn_) {
        deleteUserTemplateBtn_->setEnabled(userSelected);
    }
    if (reportViewTabBtn_ && printPreviewTabBtn_) {
        reportViewTabBtn_->setChecked(userSelected && editViewMode_);
        printPreviewTabBtn_->setChecked(!userSelected || !editViewMode_);
    }

    const ReportUserTemplate curTmpl = activeTemplate();
    templateLabel_->setText(userSelected ? s(curTmpl.name) : (detailed_ ? "Detailed template" : "Simple template"));

    delete preview_->takeWidget();
    auto *canvas = new QWidget;
    canvas->setObjectName("reportCanvas");
    canvas->setStyleSheet("QWidget#reportCanvas {background:#d1d1d1;}");
    auto *box = new QVBoxLayout(canvas);
    box->setContentsMargins(16, 16, 16, 16);
    box->setSpacing(0);

    if (snapshot_.status == ReportStatus::Ready) {
        if (!controller_) {
            auto *page = detachedV1Paper(snapshot_, detailed_, canvas);
            box->addWidget(page);
            canvas->setFixedSize(922, page->height() + 32);
            status_->setText(count(snapshot_.stockCount) + " stocks · " + count(snapshot_.partCount) + " placed parts · All results");
        } else {
            const int paperW = (userSelected && editViewMode_) ? 768 : 890;
            const SystemUnitMode unitMode = controller_->systemConfig().systemUnit;
            auto *page = liveCf03Paper(snapshot_, curTmpl, unitMode, paperW, userSelected && editViewMode_, canvas);
            box->addWidget(page);
            canvas->setFixedSize(paperW + 32, page->height() + 32);
            const QString sym = s(snapshot_.priceSymbol.empty() ? currencySymbolForUnit(snapshot_.priceUnit) : snapshot_.priceSymbol);
            status_->setText(
                QStringLiteral("%1 stocks · %2 placed parts · Currency: %3 (%4) · Grand total: %5 %4 · All results")
                    .arg(count(snapshot_.stockCount))
                    .arg(count(snapshot_.partCount))
                    .arg(s(snapshot_.priceUnit))
                    .arg(sym)
                    .arg(money(snapshot_.grandTotalPrice)));
        }
    } else {
        auto *message = new QWidget(canvas);
        message->setObjectName("reportUnavailable");
        message->setFixedSize(680, 300);
        message->setStyleSheet("QWidget#reportUnavailable {background:white;border:1px solid #aaa;} QLabel {border:0;background:transparent;}");
        auto *heading = label(message, snapshot_.status == ReportStatus::Stale
                                           ? "Report unavailable — stale results"
                                           : snapshot_.status == ReportStatus::Empty
                                                 ? "No nesting report available"
                                                 : "Report data unavailable");
        heading->setStyleSheet("font:bold 20px 'Segoe UI';color:black;");
        heading->setGeometry(30, 50, 620, 35);
        auto *reason = label(message, s(snapshot_.reason));
        reason->setWordWrap(true);
        reason->setGeometry(30, 93, 620, 52);
        auto *hint = label(message, "Close this window to return to the workspace. No data has changed.");
        hint->setGeometry(30, 130, 620, 30);
        box->addWidget(message);
        canvas->setFixedSize(712, 332);
        status_->setText(s(snapshot_.reason));
    }
    preview_->setWidget(canvas);
    preview_->horizontalScrollBar()->setValue(0);
    preview_->verticalScrollBar()->setValue(0);
}

void ReportsDialog::showScopeNotice(const QString &action) {
    static const QMap<QString, QString> reasons{
        {"Quotation config", "Pricing is not available in Reports V1. Currency, unit prices and quotation calculations require a separate scope. No prices were changed."},
        {"Import template", "Custom template import is not available in Reports V1. Built-in Simple and Detailed templates remain available."},
        {"Export template", "Template file export is not available in Reports V1. No file has been created."},
        {"Save as new template", "Custom template editing and saving are not available in Reports V1. Built-in templates are read-only."},
        {"Export excel file", "Excel report output is not available in Reports V1. This preview creates no workbook."},
        {"Export pdf file", "PDF report output is not available in Reports V1. This preview creates no PDF file."},
        {"Printing", "Printing is not available in Reports V1. No print job has been sent."}};
    if (!reasons.contains(action)) return;
    if (!notice_) {
        auto *shade = new QWidget(this);
        shade->setObjectName("reportNoticeShade");
        shade->setStyleSheet("background:rgba(0,0,0,34);");
        notice_ = new QDialog(this, Qt::Dialog | Qt::FramelessWindowHint);
        notice_->setObjectName("reportNotice");
        notice_->setWindowModality(Qt::WindowModal);
        notice_->setFixedSize(470, 178);
        notice_->setStyleSheet("QDialog {background:#f5f5f5;border:1px solid #9aadb9;} QLabel {border:0;color:#222;font:13px 'Segoe UI';}");
        auto *heading = label(notice_, "", "reportNoticeTitle");
        heading->setGeometry(1, 1, 468, 44);
        heading->setStyleSheet("background:#e4e8ed;font:bold 16px 'Segoe UI';padding-left:16px;");
        auto *reason = label(notice_, "", "reportNoticeReason");
        reason->setWordWrap(true);
        reason->setGeometry(18, 55, 434, 68);
        auto *footer = new QWidget(notice_);
        footer->setGeometry(1, 125, 468, 52);
        footer->setStyleSheet("border-top:1px solid #bbb;");
        auto *ok = button(footer, "OK", "reportNoticeOk");
        ok->setGeometry(383, 10, 66, 31);
        ok->setDefault(true);
        connect(ok, &QPushButton::clicked, notice_, &QDialog::accept);
        connect(notice_, &QDialog::finished, shade, &QWidget::hide);
    }
    auto *shade = findChild<QWidget *>("reportNoticeShade");
    shade->setGeometry(rect());
    shade->show();
    shade->raise();
    notice_->setWindowTitle(action);
    notice_->findChild<QLabel *>("reportNoticeTitle")->setText(action);
    notice_->findChild<QLabel *>("reportNoticeReason")->setText(reasons.value(action));
    notice_->move(mapToGlobal(QPoint((width() - 470) / 2, (height() - 178) / 2)));
    notice_->open();
}

void ReportsDialog::scrollToSection(const QString &section, bool right) {
    const QMap<QString, QString> ids{
        {"part", "reportPartSection"},
        {"tube", "reportTubeSection"},
        {"summary", "reportSummarySection"},
        {"list", "reportListSection"},
        {"totals", "reportTotalsSection"}};
    if (section == "top") preview_->verticalScrollBar()->setValue(0);
    else if (ids.contains(section)) {
        if (auto *anchor = preview_->widget()->findChild<QWidget *>(ids.value(section)))
            preview_->verticalScrollBar()->setValue(anchor->mapTo(preview_->widget(), QPoint()).y() - 16);
    }
    if (right) preview_->horizontalScrollBar()->setValue(preview_->horizontalScrollBar()->maximum());
}

void ReportsDialog::resizeEvent(QResizeEvent *event) {
    QDialog::resizeEvent(event);
    arrange();
}

void ReportsDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    if (parentWidget()) {
        const QPoint topLeft = parentWidget()->mapToGlobal(QPoint());
        if (controller_ && qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()) {
            if (QScreen *scr = parentWidget()->screen() ? parentWidget()->screen() : screen()) {
                const QRect avail = scr->availableGeometry();
                const int maxW = std::max(960, avail.right() - topLeft.x() + 1);
                const int maxH = std::max(500, avail.bottom() - topLeft.y() + 1);
                if (width() > maxW || height() > maxH) {
                    resize(std::min(width(), maxW), std::min(height(), maxH));
                }
            }
        }
        move(topLeft);
    }
    arrange();
    simple_->setFocus();
}

} // namespace ltc
