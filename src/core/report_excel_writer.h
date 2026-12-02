#pragma once

#include "report_snapshot.h"
#include "system_config.h"
#include <filesystem>
#include <map>
#include <string>

namespace ltc {

// Builds a genuine ISO/IEC 29500 OpenXML (.xlsx) ZIP workbook in memory.
std::string buildReportXlsxBytes(const ReportSnapshot &snapshot,
                                 const ReportUserTemplate &tmpl,
                                 SystemUnitMode unitMode = SystemUnitMode::Metric);

// Builds an Excel 2003 SpreadsheetML (.xml) workbook in memory.
std::string buildReportSpreadsheetMlXml(const ReportSnapshot &snapshot,
                                        const ReportUserTemplate &tmpl,
                                        SystemUnitMode unitMode = SystemUnitMode::Metric);

// Writes .xlsx (default) or .xml (if path extension is .xml) atomically to disk.
bool writeReportExcelFile(const std::filesystem::path &path,
                          const ReportSnapshot &snapshot,
                          const ReportUserTemplate &tmpl,
                          SystemUnitMode unitMode = SystemUnitMode::Metric,
                          std::string *error = nullptr);

// Validates PKZIP structure & IEEE 802.3 CRC-32 checksums and extracts all stored entries.
bool extractZipEntries(const std::string &zipBytes,
                       std::map<std::string, std::string> *outEntries,
                       std::string *error = nullptr);

} // namespace ltc
