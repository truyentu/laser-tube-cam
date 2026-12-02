#pragma once

#include <QString>
#include <QStringList>
#include <core/report_snapshot.h>
#include <core/system_config.h>

class QPagedPaintDevice;
class QPrinter;

namespace ltc {

struct ReportRenderStats {
    int pageCount = 0;
    int tableRowCount = 0;
    bool clippedAnyCell = false;
    QStringList renderedSubtitles;
};

bool exportReportToPdfFile(const QString &filePath,
                           const ReportSnapshot &snapshot,
                           const ReportUserTemplate &tmpl,
                           QString *error = nullptr,
                           ReportRenderStats *stats = nullptr,
                           SystemUnitMode unitMode = SystemUnitMode::Metric);

bool renderReportToPrinter(QPrinter &printer,
                           const ReportSnapshot &snapshot,
                           const ReportUserTemplate &tmpl,
                           QString *error = nullptr,
                           ReportRenderStats *stats = nullptr,
                           SystemUnitMode unitMode = SystemUnitMode::Metric);

} // namespace ltc
