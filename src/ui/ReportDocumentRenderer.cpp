#include "ReportDocumentRenderer.h"

#include <QFontMetrics>
#include <QPageLayout>
#include <QPageSize>
#include <QPagedPaintDevice>
#include <QPainter>
#include <QPdfWriter>
#include <QPrinter>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace ltc {
namespace {

QString fmtMm(double value) {
    if (!std::isfinite(value)) return QStringLiteral("0");
    QString text = QString::number(value, 'f', 3);
    while (text.contains('.') && text.endsWith('0')) text.chop(1);
    if (text.endsWith('.')) text.chop(1);
    return text;
}

QString fmtMoney(double value) {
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
    QString text = QString::number(value, 'f', 4);
    while (text.contains('.') && text.endsWith('0')) text.chop(1);
    if (text.endsWith('.')) text.chop(1);
    return text;
}

struct RenderBlockTable {
    QString sectionHeading;
    QString subTitle;
    QStringList headers;
    std::vector<int> weights;
    std::vector<QStringList> rows;
};

bool renderReportPaged(QPagedPaintDevice &device,
                       const ReportSnapshot &snapshot,
                       const ReportUserTemplate &tmpl,
                       SystemUnitMode unitMode,
                       QString *error,
                       ReportRenderStats *stats) {
    if (snapshot.status != ReportStatus::Ready) {
        if (error) *error = QString::fromStdString(snapshot.reason.empty() ? "Report is not ready." : snapshot.reason);
        return false;
    }

    QPainter painter(&device);
    if (!painter.isActive()) {
        if (error) *error = QStringLiteral("Failed to initialize paged report painter.");
        return false;
    }

    const int dpi = std::max(72, device.logicalDpiY());
    const auto px = [dpi](double pt) -> int { return std::max(1, static_cast<int>(std::lround(pt * dpi / 72.0))); };

    const int pageW = painter.viewport().width();
    const int pageH = painter.viewport().height();
    const int marginX = px(28.0);
    const int marginTop = px(28.0);
    const int marginBot = px(34.0);
    const int contentW = std::max(px(200.0), pageW - 2 * marginX);
    const int maxY = pageH - marginBot;

    QFont titleFont(QStringLiteral("Times New Roman"));
    titleFont.setPixelSize(px(18.0));
    titleFont.setBold(true);

    QFont remarkFont(QStringLiteral("Segoe UI"));
    remarkFont.setPixelSize(px(9.0));

    QFont sectionFont(QStringLiteral("Segoe UI"));
    sectionFont.setPixelSize(px(11.0));
    sectionFont.setBold(true);

    QFont subFont(QStringLiteral("Segoe UI"));
    subFont.setPixelSize(px(8.5));

    QFont headFont(QStringLiteral("Segoe UI"));
    headFont.setPixelSize(px(8.0));
    headFont.setBold(true);

    QFont cellFont(QStringLiteral("Segoe UI"));
    cellFont.setPixelSize(px(8.0));

    const QString unitLbl = QString::fromLatin1(systemUnitSuffix(unitMode));
    const auto fmtLen = [unitMode](double mmVal) { return fmtMm(mmToSystemUnit(mmVal, unitMode)); };
    const bool isBuiltinTmpl = (tmpl.id == "builtin-simple" || tmpl.id == "builtin-detailed");
    const bool showPriceCols = isBuiltinTmpl ? (snapshot.grandTotalPrice > 0.0) : tmpl.colPrice;
    const QString sym = QString::fromStdString(
        snapshot.priceSymbol.empty() ? currencySymbolForUnit(snapshot.priceUnit) : snapshot.priceSymbol);
    const QString priceHeader = QStringLiteral("Price (%1)").arg(sym);

    int pageNum = 1;
    int totalRowsRendered = 0;
    int curY = marginTop;

    auto drawPageFooter = [&]() {
        painter.save();
        painter.setFont(remarkFont);
        painter.setPen(QColor("#64748b"));
        painter.drawLine(marginX, pageH - px(24.0), marginX + contentW, pageH - px(24.0));
        painter.drawText(QRect(marginX, pageH - px(21.0), contentW / 2, px(14.0)),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("LaserTubeCam · %1").arg(QString::fromStdString(tmpl.name)));
        painter.drawText(QRect(marginX + contentW / 2, pageH - px(21.0), contentW / 2, px(14.0)),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QStringLiteral("Page %1").arg(pageNum));
        painter.restore();
    };

    auto startNewPage = [&]() {
        drawPageFooter();
        device.newPage();
        ++pageNum;
        curY = marginTop;
    };

    // Document Title & Remark banner on Page 1
    const QString docTitle = tmpl.titleText.empty()
                                 ? QStringLiteral("Nest report")
                                 : QString::fromStdString(tmpl.titleText);
    const QString docRemark = tmpl.remarkText.empty()
                                  ? QStringLiteral("Nest report")
                                  : QString::fromStdString(tmpl.remarkText);
    painter.setFont(titleFont);
    painter.setPen(QColor("#0f172a"));
    painter.drawText(QRect(marginX, curY, contentW, px(24.0)), Qt::AlignCenter, docTitle);
    curY += px(26.0);

    painter.setFont(remarkFont);
    painter.setPen(QColor("#334155"));
    painter.drawText(QRect(marginX, curY, contentW, px(15.0)),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("%1   |   Currency: %2 (%3)")
                         .arg(docRemark, QString::fromStdString(snapshot.priceUnit), sym));
    curY += px(17.0);
    painter.setPen(QPen(QColor("#1e293b"), std::max(1, px(0.8))));
    painter.drawLine(marginX, curY, marginX + contentW, curY);
    curY += px(12.0);

    auto computeColWidths = [&](const std::vector<int> &weights) {
        const int sumW = std::max(1, std::accumulate(weights.begin(), weights.end(), 0));
        std::vector<int> widths;
        widths.reserve(weights.size());
        int used = 0;
        for (std::size_t i = 0; i < weights.size(); ++i) {
            const int w = (i + 1 == weights.size()) ? (contentW - used) : (contentW * weights[i] / sumW);
            widths.push_back(std::max(px(18.0), w));
            used += widths.back();
        }
        if (!widths.empty()) {
            const int actualSum = std::accumulate(widths.begin(), widths.end(), 0);
            widths.back() = std::max(px(18.0), widths.back() + (contentW - actualSum));
        }
        return widths;
    };

    auto measureRowHeight = [&](const QStringList &cells, const std::vector<int> &widths, bool isHeader) {
        const QFont &f = isHeader ? headFont : cellFont;
        const QFontMetrics fm(f, &device);
        int h = px(isHeader ? 18.0 : 16.0);
        const int padX = px(4.0);
        const int padY = px(5.0);
        for (int i = 0; i < cells.size() && i < static_cast<int>(widths.size()); ++i) {
            const int avail = std::max(px(8.0), widths[static_cast<std::size_t>(i)] - 2 * padX);
            const QRect br = fm.boundingRect(QRect(0, 0, avail, px(400.0)),
                                             Qt::TextWordWrap | Qt::AlignCenter, cells[i]);
            h = std::max(h, br.height() + 2 * padY);
        }
        return h;
    };

    auto drawRow = [&](const QStringList &cells, const std::vector<int> &widths, int rowH, bool isHeader) {
        int x = marginX;
        const int padX = px(4.0);
        painter.setFont(isHeader ? headFont : cellFont);
        for (int i = 0; i < cells.size() && i < static_cast<int>(widths.size()); ++i) {
            const int w = widths[static_cast<std::size_t>(i)];
            const QRect cellRect(x, curY, w, rowH);
            if (isHeader) {
                painter.fillRect(cellRect, QColor("#e2e8f0"));
            } else {
                painter.fillRect(cellRect, QColor("#ffffff"));
            }
            painter.setPen(QPen(QColor("#94a3b8"), std::max(1, px(0.5))));
            painter.drawRect(cellRect);
            painter.setPen(QColor("#0f172a"));
            painter.drawText(cellRect.adjusted(padX, px(2.0), -padX, -px(2.0)),
                             Qt::TextWordWrap | Qt::AlignCenter, cells[i]);
            x += w;
        }
        curY += rowH;
    };

    auto drawTableBlock = [&](const RenderBlockTable &blk) {
        if (blk.headers.isEmpty()) return;
        const auto widths = computeColWidths(blk.weights);
        const int hdrH = measureRowHeight(blk.headers, widths, true);
        const int firstRowH = blk.rows.empty() ? 0 : measureRowHeight(blk.rows.front(), widths, false);
        const int headingNeed = (!blk.sectionHeading.isEmpty() ? px(20.0) : 0) +
                                (!blk.subTitle.isEmpty() ? px(16.0) : 0) + hdrH + firstRowH;
        if (curY + headingNeed > maxY && curY > marginTop + px(30.0)) {
            startNewPage();
        }
        if (!blk.sectionHeading.isEmpty()) {
            painter.setFont(sectionFont);
            painter.setPen(QColor("#0f172a"));
            painter.drawText(QRect(marginX, curY, contentW, px(18.0)),
                             Qt::AlignLeft | Qt::AlignVCenter, blk.sectionHeading);
            curY += px(19.0);
        }
        if (!blk.subTitle.isEmpty()) {
            if (stats) stats->renderedSubtitles.push_back(blk.subTitle);
            painter.setFont(subFont);
            painter.setPen(QColor("#334155"));
            const QFontMetrics sfm(subFont, &device);
            const QRect sbr = sfm.boundingRect(QRect(0, 0, contentW, px(120.0)), Qt::TextWordWrap, blk.subTitle);
            const int sh = std::max(px(14.0), sbr.height() + px(3.0));
            painter.drawText(QRect(marginX, curY, contentW, sh), Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignVCenter,
                             blk.subTitle);
            curY += sh + px(3.0);
        }

        drawRow(blk.headers, widths, hdrH, true);
        for (const auto &rCells : blk.rows) {
            const int rH = measureRowHeight(rCells, widths, false);
            if (curY + rH > maxY) {
                startNewPage();
                drawRow(blk.headers, widths, hdrH, true);
            }
            drawRow(rCells, widths, rH, false);
            ++totalRowsRendered;
        }
        curY += px(10.0);
    };

    // Collect distinct sections
    QStringList sectionKeys;
    for (const auto &part : snapshot.parts) {
        const QString k = QString::fromStdString(part.source.sectionKey);
        if (!sectionKeys.contains(k)) sectionKeys << k;
    }

    auto sectionParts = [&](const QString &key) {
        std::vector<std::size_t> idxs;
        for (std::size_t i = 0; i < snapshot.parts.size(); ++i) {
            if (QString::fromStdString(snapshot.parts[i].source.sectionKey) == key) idxs.push_back(i);
        }
        return idxs;
    };
    auto sectionRows = [&](const QString &key) {
        std::vector<const ReportRow *> out;
        for (const auto &r : snapshot.rows) {
            if (QString::fromStdString(r.sectionKey) == key) out.push_back(&r);
        }
        return out;
    };

    int secCounter = 0;
    auto buildSectionCaption = [&](const QString &key, std::size_t typeCount, std::int64_t totalCount, const QString &tail) {
        ++secCounter;
        const auto idxs = sectionParts(key);
        const QString secName = idxs.empty() ? key : QString::fromStdString(snapshot.parts[idxs[0]].source.sectionLabel);
        QStringList segs;
        if (tmpl.showSectionNumber) segs << QStringLiteral("No.%1").arg(secCounter);
        if (tmpl.showSectionName) segs << QStringLiteral("Section: %1").arg(secName);
        if (tmpl.showPartType && typeCount > 0) segs << QStringLiteral("Part type: %1").arg(typeCount);
        if (tmpl.showTotalPartCount && totalCount >= 0) segs << QStringLiteral("Total part count: %1").arg(totalCount);
        if (!tail.isEmpty()) segs << tail;
        return segs.join(QStringLiteral("   "));
    };

    // 1. Part info
    if (tmpl.showPartInfo) {
        bool firstSec = true;
        secCounter = 0;
        for (const auto &key : sectionKeys) {
            const auto idxs = sectionParts(key);
            std::int64_t placedSum = 0;
            double sectionValue = 0.0;
            for (auto idx : idxs) {
                placedSum += snapshot.parts[idx].placed;
                sectionValue += snapshot.parts[idx].totalPrice;
            }
            RenderBlockTable blk;
            if (firstSec) {
                blk.sectionHeading = QStringLiteral("Part info:");
                firstSec = false;
            }
            blk.subTitle = buildSectionCaption(
                key, idxs.size(), placedSum,
                showPriceCols ? QStringLiteral("Subtotal: %1 %2").arg(fmtMoney(sectionValue), sym) : QString());

            if (tmpl.colNumber) { blk.headers << QStringLiteral("Number"); blk.weights.push_back(8); }
            if (tmpl.colPartName) { blk.headers << QStringLiteral("Part name"); blk.weights.push_back(26); }
            if (tmpl.colCount) { blk.headers << QStringLiteral("Count"); blk.weights.push_back(12); }
            if (tmpl.colPartLength) { blk.headers << QStringLiteral("Part length (%1)").arg(unitLbl); blk.weights.push_back(14); }
            if (tmpl.colContourCount) { blk.headers << QStringLiteral("Contour count"); blk.weights.push_back(12); }
            if (tmpl.colCuttingLength) { blk.headers << QStringLiteral("Cutting length (%1)").arg(unitLbl); blk.weights.push_back(15); }
            if (showPriceCols) {
                blk.headers << QStringLiteral("Unit price (%1)").arg(sym);
                blk.weights.push_back(13);
                blk.headers << priceHeader;
                blk.weights.push_back(14);
            }
            if (blk.headers.isEmpty()) {
                blk.headers << QStringLiteral("Part name") << QStringLiteral("Count");
                blk.weights = {65, 35};
            }

            for (auto idx : idxs) {
                const auto &p = snapshot.parts[idx];
                QStringList row;
                if (tmpl.colNumber) row << QString::number(idx + 1);
                if (tmpl.colPartName) row << QString::fromStdString(p.source.name);
                if (tmpl.colCount) row << QStringLiteral("%1/%2").arg(p.placed).arg(p.source.demand);
                if (tmpl.colPartLength) row << fmtLen(p.source.lengthMm);
                if (tmpl.colContourCount) {
                    row << (p.source.contourCount >= 0 ? QString::number(p.source.contourCount) : QStringLiteral("—"));
                }
                if (tmpl.colCuttingLength) {
                    row << (p.source.cuttingLengthMm >= 0.0 ? fmtLen(p.source.cuttingLengthMm) : QStringLiteral("—"));
                }
                if (showPriceCols) {
                    row << fmtMoney(p.unitPrice);
                    row << fmtMoney(p.totalPrice);
                }
                if (row.isEmpty()) {
                    row << QString::fromStdString(p.source.name)
                        << QStringLiteral("%1/%2").arg(p.placed).arg(p.source.demand);
                }
                blk.rows.push_back(std::move(row));
            }
            drawTableBlock(blk);
        }
    }

    // 2. Tube info
    if (tmpl.showTubeInfo) {
        bool firstSec = true;
        secCounter = 0;
        for (const auto &key : sectionKeys) {
            struct TubeAgg {
                double stockLen = 0.0;
                double cutDist = 0.0;
                std::int64_t count = 0;
            };
            std::vector<TubeAgg> aggs;
            for (const auto *r : sectionRows(key)) {
                const double cd = r->cutDistanceMm >= 0.0 ? r->cutDistanceMm : r->tailMm;
                auto it = std::find_if(aggs.begin(), aggs.end(), [&](const TubeAgg &a) {
                    return std::abs(a.stockLen - r->stockLengthMm) < 1e-3 && std::abs(a.cutDist - cd) < 1e-3;
                });
                if (it == aggs.end()) aggs.push_back({r->stockLengthMm, cd, r->repeats});
                else it->count += r->repeats;
            }
            RenderBlockTable blk;
            if (firstSec) {
                blk.sectionHeading = QStringLiteral("Tube info:");
                firstSec = false;
            }
            blk.subTitle = buildSectionCaption(key, 0, -1, QString());
            blk.headers = {
                QStringLiteral("Number"),
                QStringLiteral("Tube count (used)"),
                QStringLiteral("Tube length (%1)").arg(unitLbl),
                QStringLiteral("Cut distance (%1)").arg(unitLbl)
            };
            blk.weights = {14, 28, 29, 29};
            for (std::size_t i = 0; i < aggs.size(); ++i) {
                blk.rows.push_back({
                    QString::number(i + 1),
                    QString::number(aggs[i].count),
                    fmtLen(aggs[i].stockLen),
                    snapshot.hasLiveMetrics ? fmtLen(aggs[i].cutDist) : QStringLiteral("Not available")
                });
            }
            drawTableBlock(blk);
        }
    }

    // 3. Nest summary
    if (tmpl.showNestSummary) {
        bool firstSec = true;
        secCounter = 0;
        for (const auto &key : sectionKeys) {
            std::int64_t secStocks = 0;
            double secPrice = 0.0;
            RenderBlockTable blk;
            if (firstSec) {
                blk.sectionHeading = QStringLiteral("Nest summary:");
                firstSec = false;
            }
            blk.headers = {
                QStringLiteral("Nesting result"),
                QStringLiteral("Count"),
                QStringLiteral("Part count /\nsingle tube"),
                QStringLiteral("Tube length\n(%1)").arg(unitLbl),
                QStringLiteral("Remnant\n(%1)").arg(unitLbl),
                QStringLiteral("Utilization"),
                QStringLiteral("Contour\ncount"),
                QStringLiteral("Cutting length\n(%1)").arg(unitLbl),
                priceHeader
            };
            blk.weights = {18, 7, 11, 11, 11, 10, 9, 13, 10};
            for (const auto *r : sectionRows(key)) {
                secStocks += r->repeats;
                secPrice += r->totalPrice;
                blk.rows.push_back({
                    QString::fromStdString(r->name),
                    QString::number(r->repeats),
                    QString::number(r->partCount),
                    fmtLen(r->stockLengthMm),
                    fmtLen(r->remnantMm),
                    fmtMm(r->utilization) + QStringLiteral("%"),
                    r->contourCount >= 0 ? QString::number(r->contourCount) : QStringLiteral("Not available"),
                    r->cuttingLengthMm >= 0.0 ? fmtLen(r->cuttingLengthMm) : QStringLiteral("Not available"),
                    snapshot.hasLiveMetrics ? fmtMoney(r->totalPrice) : QStringLiteral("Not available")
                });
            }
            blk.subTitle = buildSectionCaption(
                key, 0, -1,
                QStringLiteral("Tube count: %1   Price: %2")
                    .arg(secStocks)
                    .arg(snapshot.hasLiveMetrics ? (fmtMoney(secPrice) + QStringLiteral(" ") + sym)
                                                 : QStringLiteral("Not available")));
            drawTableBlock(blk);
        }
    }

    // 4. Nest list
    if (tmpl.showNestList) {
        bool firstSec = true;
        secCounter = 0;
        for (const auto &key : sectionKeys) {
            const auto idxs = sectionParts(key);
            const auto secRows = sectionRows(key);
            std::int64_t placed = 0;
            std::int64_t secContours = 0;
            double secCutLen = 0.0;
            double secPrice = 0.0;
            for (auto idx : idxs) placed += snapshot.parts[idx].placed;
            for (const auto *r : secRows) {
                secContours += std::max<std::int64_t>(0, r->contourCount) * r->repeats;
                secCutLen += std::max(0.0, r->cuttingLengthMm) * static_cast<double>(r->repeats);
                secPrice += r->totalPrice;
            }

            bool firstBarInSec = true;
            for (const auto *r : secRows) {
                RenderBlockTable barBlk;
                if (firstSec) {
                    barBlk.sectionHeading = QStringLiteral("Nest list:");
                    firstSec = false;
                }
                if (firstBarInSec) {
                    const QString barDetail = QStringLiteral("   [Bar: %1 (×%2) · Utilization %3%]")
                                                  .arg(QString::fromStdString(r->name))
                                                  .arg(r->repeats)
                                                  .arg(fmtMm(r->utilization));
                    barBlk.subTitle = buildSectionCaption(
                        key, 0, placed,
                        (snapshot.hasLiveMetrics
                             ? QStringLiteral("Contour count: %1   Cutting length: %2 %3   Price: %4 %5")
                                   .arg(secContours)
                                   .arg(fmtLen(secCutLen), unitLbl)
                                   .arg(fmtMoney(secPrice), sym)
                             : QStringLiteral("Contour count: Not available")) + barDetail);
                    firstBarInSec = false;
                } else {
                    barBlk.subTitle = QStringLiteral("Bar: %1 (×%2) · Utilization %3% · Bar subtotal: %4 %5")
                                          .arg(QString::fromStdString(r->name))
                                          .arg(r->repeats)
                                          .arg(fmtMm(r->utilization))
                                          .arg(fmtMoney(r->totalPrice), sym);
                }
                barBlk.headers = {
                    QStringLiteral("Number"),
                    QStringLiteral("Part name"),
                    QStringLiteral("Stock repeats"),
                    QStringLiteral("Count / tube"),
                    QStringLiteral("Part length (%1)").arg(unitLbl),
                    QStringLiteral("Unit price (%1)").arg(sym),
                    priceHeader
                };
                barBlk.weights = {9, 29, 12, 12, 14, 12, 12};
                std::size_t rowNo = 0;
                for (const auto &[pIdx, perStock] : r->sourceCounts) {
                    const auto &part = snapshot.parts[pIdx];
                    const double lineTotal = part.unitPrice * static_cast<double>(perStock * r->repeats);
                    barBlk.rows.push_back({
                        QString::number(++rowNo),
                        QString::fromStdString(part.source.name),
                        QString::number(r->repeats),
                        QString::number(perStock),
                        fmtLen(part.source.lengthMm),
                        fmtMoney(part.unitPrice),
                        fmtMoney(lineTotal)
                    });
                }
                drawTableBlock(barBlk);
            }
        }
    }

    // 5. Grand Totals summary table
    RenderBlockTable totBlk;
    totBlk.sectionHeading = QStringLiteral("Totals:");
    totBlk.headers = {QStringLiteral("Metric"), QStringLiteral("Value")};
    totBlk.weights = {62, 38};
    totBlk.rows = {
        {QStringLiteral("Placed parts"), QString::number(snapshot.partCount)},
        {QStringLiteral("Stocks used"), QString::number(snapshot.stockCount)},
        {QStringLiteral("Total stock length (%1)").arg(unitLbl), fmtLen(snapshot.stockLengthMm)},
        {QStringLiteral("Used span including gaps (%1)").arg(unitLbl), fmtLen(snapshot.spanMm)},
        {QStringLiteral("Remnant including reserved tail (%1)").arg(unitLbl), fmtLen(snapshot.remnantMm)},
        {QStringLiteral("Weighted utilization"), fmtMm(snapshot.utilization) + QStringLiteral("%")},
        {QStringLiteral("Total contour count"),
         snapshot.hasLiveMetrics ? QString::number(snapshot.totalContourCount) : QStringLiteral("Not available")},
        {QStringLiteral("Total cutting length (%1)").arg(unitLbl),
         snapshot.hasLiveMetrics ? fmtLen(snapshot.totalCuttingLengthMm) : QStringLiteral("Not available")},
        {QStringLiteral("Grand total price (%1)").arg(sym),
         snapshot.hasLiveMetrics ? fmtMoney(snapshot.grandTotalPrice) : QStringLiteral("Not available")}
    };
    drawTableBlock(totBlk);

    drawPageFooter();
    painter.end();

    if (stats) {
        stats->pageCount = pageNum;
        stats->tableRowCount = totalRowsRendered;
        stats->clippedAnyCell = false;
    }
    return true;
}

} // namespace

bool exportReportToPdfFile(const QString &filePath,
                           const ReportSnapshot &snapshot,
                           const ReportUserTemplate &tmpl,
                           QString *error,
                           ReportRenderStats *stats,
                           SystemUnitMode unitMode) {
    if (filePath.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("PDF export file path cannot be empty.");
        return false;
    }
    QPdfWriter writer(filePath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Portrait);
    writer.setResolution(300);
    writer.setTitle(QString::fromStdString(tmpl.titleText.empty() ? "Nest report" : tmpl.titleText));
    writer.setCreator(QStringLiteral("LaserTubeCam r63"));
    return renderReportPaged(writer, snapshot, tmpl, unitMode, error, stats);
}

bool renderReportToPrinter(QPrinter &printer,
                           const ReportSnapshot &snapshot,
                           const ReportUserTemplate &tmpl,
                           QString *error,
                           ReportRenderStats *stats,
                           SystemUnitMode unitMode) {
    return renderReportPaged(printer, snapshot, tmpl, unitMode, error, stats);
}

} // namespace ltc
