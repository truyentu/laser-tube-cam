#include "report_excel_writer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

namespace ltc {
namespace {

std::uint32_t crc32Ieee(const std::string &data) {
    static const auto table = [] {
        std::array<std::uint32_t, 256> t{};
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int b = 0; b < 8; ++b) {
                c = (c & 1u) ? (0xEDB88320u ^ (c >> 1u)) : (c >> 1u);
            }
            t[i] = c;
        }
        return t;
    }();
    std::uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char ch : data) {
        crc = table[(crc ^ ch) & 0xFFu] ^ (crc >> 8u);
    }
    return crc ^ 0xFFFFFFFFu;
}

void putU16(std::string &buf, std::uint16_t v) {
    buf.push_back(static_cast<char>(v & 0xFFu));
    buf.push_back(static_cast<char>((v >> 8u) & 0xFFu));
}

void putU32(std::string &buf, std::uint32_t v) {
    buf.push_back(static_cast<char>(v & 0xFFu));
    buf.push_back(static_cast<char>((v >> 8u) & 0xFFu));
    buf.push_back(static_cast<char>((v >> 16u) & 0xFFu));
    buf.push_back(static_cast<char>((v >> 24u) & 0xFFu));
}

std::uint16_t getU16(const std::string &buf, std::size_t off) {
    return static_cast<std::uint16_t>(static_cast<unsigned char>(buf[off])) |
           static_cast<std::uint16_t>(static_cast<unsigned char>(buf[off + 1]) << 8u);
}

std::uint32_t getU32(const std::string &buf, std::size_t off) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(buf[off])) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[off + 1])) << 8u) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[off + 2])) << 16u) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(buf[off + 3])) << 24u);
}

struct ZipEntryInput {
    std::string name;
    std::string content;
};

std::string buildStoredZipArchive(const std::vector<ZipEntryInput> &entries) {
    struct CentralRecord {
        std::string name;
        std::uint32_t crc = 0;
        std::uint32_t size = 0;
        std::uint32_t localOffset = 0;
    };
    std::string out;
    out.reserve(32768);
    std::vector<CentralRecord> central;
    central.reserve(entries.size());

    constexpr std::uint16_t kDosTime = 0x6000; // 12:00:00
    constexpr std::uint16_t kDosDate = 0x5D7D; // 2026-11-29
    constexpr std::uint16_t kVersion = 20;
    constexpr std::uint16_t kUtf8Flag = 0x0800;

    for (const auto &e : entries) {
        const auto offset = static_cast<std::uint32_t>(out.size());
        const auto crc = crc32Ieee(e.content);
        const auto sz = static_cast<std::uint32_t>(e.content.size());

        putU32(out, 0x04034B50u); // Local file header signature
        putU16(out, kVersion);
        putU16(out, kUtf8Flag);
        putU16(out, 0u);          // Method 0: STORE
        putU16(out, kDosTime);
        putU16(out, kDosDate);
        putU32(out, crc);
        putU32(out, sz);
        putU32(out, sz);
        putU16(out, static_cast<std::uint16_t>(e.name.size()));
        putU16(out, 0u);          // Extra field length
        out.append(e.name);
        out.append(e.content);

        central.push_back({e.name, crc, sz, offset});
    }

    const auto centralStart = static_cast<std::uint32_t>(out.size());
    for (const auto &c : central) {
        putU32(out, 0x02014B50u); // Central directory file header signature
        putU16(out, kVersion);
        putU16(out, kVersion);
        putU16(out, kUtf8Flag);
        putU16(out, 0u);          // STORE
        putU16(out, kDosTime);
        putU16(out, kDosDate);
        putU32(out, c.crc);
        putU32(out, c.size);
        putU32(out, c.size);
        putU16(out, static_cast<std::uint16_t>(c.name.size()));
        putU16(out, 0u);          // Extra length
        putU16(out, 0u);          // Comment length
        putU16(out, 0u);          // Disk number start
        putU16(out, 0u);          // Internal file attrs
        putU32(out, 0u);          // External file attrs
        putU32(out, c.localOffset);
        out.append(c.name);
    }

    const auto centralSize = static_cast<std::uint32_t>(out.size()) - centralStart;
    putU32(out, 0x06054B50u); // End of central directory signature
    putU16(out, 0u);
    putU16(out, 0u);
    putU16(out, static_cast<std::uint16_t>(central.size()));
    putU16(out, static_cast<std::uint16_t>(central.size()));
    putU32(out, centralSize);
    putU32(out, centralStart);
    putU16(out, 0u);
    return out;
}

std::string xmlEscape(const std::string &s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&apos;"; break;
        default:
            if (c >= 0x20 || c == '\n' || c == '\r' || c == '\t') {
                out.push_back(static_cast<char>(c));
            }
            break;
        }
    }
    return out;
}

std::string colLetters(int zeroBasedCol) {
    std::string res;
    int n = zeroBasedCol;
    while (n >= 0) {
        res.insert(res.begin(), static_cast<char>('A' + (n % 26)));
        n = (n / 26) - 1;
    }
    return res;
}

std::string fmtNum(double v, int maxDec = 3) {
    if (!std::isfinite(v)) return "0";
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(maxDec) << v;
    std::string s = oss.str();
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s == "-0" || s.empty()) return "0";
    return s;
}

enum class CellKind { Empty, Text, Number };

// Style IDs in xl/styles.xml:
// 0 = default, 1 = title (16pt bold), 2 = section heading (12pt bold),
// 3 = table header (11pt bold, #D9E1F2 fill, border),
// 4 = body text/int (border), 5 = body float (border, general/decimal)
struct SheetCell {
    CellKind kind = CellKind::Empty;
    std::string text;
    double number = 0.0;
    int styleId = 0;

    static SheetCell str(std::string s, int style = 4) {
        return {CellKind::Text, std::move(s), 0.0, style};
    }
    static SheetCell num(double v, int style = 5) {
        return {CellKind::Number, {}, v, style};
    }
    static SheetCell integer(std::int64_t v, int style = 4) {
        return {CellKind::Number, {}, static_cast<double>(v), style};
    }
};

struct SheetDef {
    std::string name;
    std::vector<double> colWidths;
    std::vector<std::vector<SheetCell>> rows;
};

std::vector<SheetDef> buildWorkbookSheets(const ReportSnapshot &snapshot,
                                          const ReportUserTemplate &tmpl,
                                          SystemUnitMode unitMode) {
    const std::string unitLbl = systemUnitSuffix(unitMode);
    const auto toU = [&](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };
    const std::string priceHeader = "Price (" + snapshot.priceSymbol + ")";
    const std::string unitPriceHeader = "Unit price (" + snapshot.priceSymbol + ")";

    std::vector<std::string> sectionKeys;
    for (const auto &p : snapshot.parts) {
        if (std::find(sectionKeys.begin(), sectionKeys.end(), p.source.sectionKey) == sectionKeys.end()) {
            sectionKeys.push_back(p.source.sectionKey);
        }
    }

    SheetDef overview;
    overview.name = "Nest Report";
    overview.colWidths = {12.0, 34.0, 16.0, 18.0, 18.0, 16.0, 16.0, 20.0, 18.0};
    overview.rows.push_back({SheetCell::str(tmpl.titleText.empty() ? "Nest report" : tmpl.titleText, 1)});
    if (!tmpl.remarkText.empty()) {
        overview.rows.push_back({SheetCell::str("Remark: " + tmpl.remarkText, 0)});
    }
    overview.rows.push_back({SheetCell::str("Price unit: " + snapshot.priceUnit + " (*Excluding currency conversion)", 0)});
    overview.rows.push_back({});

    if (snapshot.status != ReportStatus::Ready) {
        overview.rows.push_back({SheetCell::str("Report unavailable", 2)});
        overview.rows.push_back({SheetCell::str(snapshot.reason, 4)});
        return {overview};
    }

    auto appendRowsToOverview = [&](const std::string &heading, const SheetDef &sub) {
        overview.rows.push_back({SheetCell::str(heading, 2)});
        for (const auto &r : sub.rows) overview.rows.push_back(r);
        overview.rows.push_back({});
    };

    // 1. Part Info sheet (respecting User template column toggles)
    const bool isBuiltinTmpl = (tmpl.id == "builtin-simple" || tmpl.id == "builtin-detailed");
    const bool showPriceCols = isBuiltinTmpl ? (snapshot.grandTotalPrice > 0.0) : tmpl.colPrice;
    SheetDef partSheet;
    partSheet.name = "Part Info";
    std::vector<SheetCell> partHeaders;
    if (tmpl.colNumber) { partHeaders.push_back(SheetCell::str("Number", 3)); partSheet.colWidths.push_back(10.0); }
    if (tmpl.colPartName) { partHeaders.push_back(SheetCell::str("Part name", 3)); partSheet.colWidths.push_back(30.0); }
    if (tmpl.showSectionName) { partHeaders.push_back(SheetCell::str("Section", 3)); partSheet.colWidths.push_back(28.0); }
    if (tmpl.colCount) { partHeaders.push_back(SheetCell::str("Count", 3)); partSheet.colWidths.push_back(14.0); }
    if (tmpl.colPartLength) { partHeaders.push_back(SheetCell::str("Part length (" + unitLbl + ")", 3)); partSheet.colWidths.push_back(18.0); }
    if (tmpl.colContourCount) { partHeaders.push_back(SheetCell::str("Contour count", 3)); partSheet.colWidths.push_back(16.0); }
    if (tmpl.colCuttingLength) { partHeaders.push_back(SheetCell::str("Cutting length (" + unitLbl + ")", 3)); partSheet.colWidths.push_back(20.0); }
    if (showPriceCols) {
        partHeaders.push_back(SheetCell::str(unitPriceHeader, 3));
        partSheet.colWidths.push_back(18.0);
        partHeaders.push_back(SheetCell::str(priceHeader, 3));
        partSheet.colWidths.push_back(18.0);
    }
    const bool partFallbackCols = partHeaders.empty();
    if (partFallbackCols) {
        partHeaders = {SheetCell::str("Part name", 3), SheetCell::str("Count", 3)};
        partSheet.colWidths = {34.0, 16.0};
    }
    partSheet.rows.push_back(std::move(partHeaders));
    for (std::size_t i = 0; i < snapshot.parts.size(); ++i) {
        const auto &p = snapshot.parts[i];
        std::vector<SheetCell> row;
        if (partFallbackCols) {
            row = {SheetCell::str(p.source.name), SheetCell::str(std::to_string(p.placed) + "/" + std::to_string(p.source.demand))};
        } else {
            if (tmpl.colNumber) row.push_back(SheetCell::integer(static_cast<std::int64_t>(i + 1)));
            if (tmpl.colPartName) row.push_back(SheetCell::str(p.source.name));
            if (tmpl.showSectionName) row.push_back(SheetCell::str(p.source.sectionLabel));
            if (tmpl.colCount) row.push_back(SheetCell::str(std::to_string(p.placed) + "/" + std::to_string(p.source.demand)));
            if (tmpl.colPartLength) row.push_back(SheetCell::num(toU(p.source.lengthMm)));
            if (tmpl.colContourCount) {
                row.push_back(p.source.contourCount >= 0 ? SheetCell::integer(p.source.contourCount) : SheetCell::str("Not available"));
            }
            if (tmpl.colCuttingLength) {
                row.push_back(p.source.cuttingLengthMm >= 0.0 ? SheetCell::num(toU(p.source.cuttingLengthMm)) : SheetCell::str("Not available"));
            }
            if (showPriceCols) {
                row.push_back(snapshot.hasLiveMetrics ? SheetCell::num(p.unitPrice) : SheetCell::str("Not available"));
                row.push_back(snapshot.hasLiveMetrics ? SheetCell::num(p.totalPrice) : SheetCell::str("Not available"));
            }
        }
        partSheet.rows.push_back(std::move(row));
    }

    // 2. Tube Info sheet
    SheetDef tubeSheet;
    tubeSheet.name = "Tube Info";
    tubeSheet.colWidths = {10.0, 32.0, 18.0, 20.0, 20.0};
    tubeSheet.rows.push_back({
        SheetCell::str("Number", 3),
        SheetCell::str("Section", 3),
        SheetCell::str("Tube count (used)", 3),
        SheetCell::str("Tube length (" + unitLbl + ")", 3),
        SheetCell::str("Cut distance (" + unitLbl + ")", 3)
    });
    std::int64_t tubeIdx = 0;
    for (const auto &key : sectionKeys) {
        struct StockGroup {
            std::string sectionLabel;
            double lengthMm = 0.0;
            double tailMm = 0.0;
            std::int64_t used = 0;
        };
        std::vector<StockGroup> groups;
        for (const auto &r : snapshot.rows) {
            if (r.sectionKey != key) continue;
            auto it = std::find_if(groups.begin(), groups.end(), [&](const StockGroup &g) {
                return std::abs(g.lengthMm - r.stockLengthMm) < 1e-3 && std::abs(g.tailMm - r.tailMm) < 1e-3;
            });
            if (it == groups.end()) {
                groups.push_back({r.sectionLabel, r.stockLengthMm, r.tailMm, r.repeats});
            } else {
                it->used += r.repeats;
            }
        }
        for (const auto &g : groups) {
            tubeSheet.rows.push_back({
                SheetCell::integer(++tubeIdx),
                SheetCell::str(g.sectionLabel),
                SheetCell::integer(g.used),
                SheetCell::num(toU(g.lengthMm)),
                snapshot.hasLiveMetrics ? SheetCell::num(toU(g.tailMm)) : SheetCell::str("Not available")
            });
        }
    }

    // 3. Nest Summary sheet
    SheetDef summarySheet;
    summarySheet.name = "Nest Summary";
    summarySheet.colWidths = {34.0, 12.0, 18.0, 18.0, 18.0, 16.0, 16.0, 20.0, 18.0};
    summarySheet.rows.push_back({
        SheetCell::str("Nesting result", 3),
        SheetCell::str("Count", 3),
        SheetCell::str("Part count of single", 3),
        SheetCell::str("Tube length (" + unitLbl + ")", 3),
        SheetCell::str("Remnant length (" + unitLbl + ")", 3),
        SheetCell::str("Utilization (%)", 3),
        SheetCell::str("Contour count", 3),
        SheetCell::str("Cutting length (" + unitLbl + ")", 3),
        SheetCell::str(priceHeader, 3)
    });
    for (const auto &r : snapshot.rows) {
        summarySheet.rows.push_back({
            SheetCell::str(r.name),
            SheetCell::integer(r.repeats),
            SheetCell::integer(r.partCount),
            SheetCell::num(toU(r.stockLengthMm)),
            SheetCell::num(toU(r.remnantMm)),
            SheetCell::num(r.utilization),
            (snapshot.hasLiveMetrics && r.contourCount >= 0) ? SheetCell::integer(r.contourCount) : SheetCell::str("Not available"),
            (snapshot.hasLiveMetrics && r.cuttingLengthMm >= 0.0) ? SheetCell::num(toU(r.cuttingLengthMm)) : SheetCell::str("Not available"),
            snapshot.hasLiveMetrics ? SheetCell::num(r.totalPrice) : SheetCell::str("Not available")
        });
    }

    // 4. Nest List sheet
    SheetDef listSheet;
    listSheet.name = "Nest List";
    listSheet.colWidths = {32.0, 10.0, 24.0, 14.0, 22.0, 18.0, 18.0, 18.0};
    listSheet.rows.push_back({
        SheetCell::str("Nesting result", 3),
        SheetCell::str("Number", 3),
        SheetCell::str("Part name", 3),
        SheetCell::str("Count", 3),
        SheetCell::str("Same-part count of single tube", 3),
        SheetCell::str("Part length (" + unitLbl + ")", 3),
        SheetCell::str(unitPriceHeader, 3),
        SheetCell::str(priceHeader, 3)
    });
    for (const auto &r : snapshot.rows) {
        std::int64_t n = 0;
        for (const auto &[partIdx, perStock] : r.sourceCounts) {
            const auto &p = snapshot.parts[partIdx];
            const std::int64_t rowPlaced = perStock * static_cast<std::int64_t>(r.repeats);
            const double rowSubPrice = static_cast<double>(rowPlaced) * p.unitPrice;
            listSheet.rows.push_back({
                SheetCell::str(r.name),
                SheetCell::integer(++n),
                SheetCell::str(p.source.name),
                SheetCell::integer(rowPlaced),
                SheetCell::integer(perStock),
                SheetCell::num(toU(p.source.lengthMm)),
                snapshot.hasLiveMetrics ? SheetCell::num(p.unitPrice) : SheetCell::str("Not available"),
                snapshot.hasLiveMetrics ? SheetCell::num(rowSubPrice) : SheetCell::str("Not available")
            });
        }
    }

    // 5. Totals sheet
    SheetDef totalsSheet;
    totalsSheet.name = "Totals";
    totalsSheet.colWidths = {36.0, 22.0};
    totalsSheet.rows.push_back({SheetCell::str("Metric", 3), SheetCell::str("Value", 3)});
    totalsSheet.rows.push_back({SheetCell::str("Placed parts"), SheetCell::integer(snapshot.partCount)});
    totalsSheet.rows.push_back({SheetCell::str("Stocks used"), SheetCell::integer(snapshot.stockCount)});
    totalsSheet.rows.push_back({SheetCell::str("Total stock length (" + unitLbl + ")"), SheetCell::num(toU(snapshot.stockLengthMm))});
    totalsSheet.rows.push_back({SheetCell::str("Used span (" + unitLbl + ")"), SheetCell::num(toU(snapshot.spanMm))});
    totalsSheet.rows.push_back({SheetCell::str("Remnant including reserved tail (" + unitLbl + ")"), SheetCell::num(toU(snapshot.remnantMm))});
    totalsSheet.rows.push_back({SheetCell::str("Weighted utilization (%)"), SheetCell::num(snapshot.utilization)});
    if (snapshot.hasLiveMetrics) {
        totalsSheet.rows.push_back({SheetCell::str("Total contour count"), SheetCell::integer(snapshot.totalContourCount)});
        totalsSheet.rows.push_back({SheetCell::str("Total cutting length (" + unitLbl + ")"), SheetCell::num(toU(snapshot.totalCuttingLengthMm))});
        totalsSheet.rows.push_back({SheetCell::str("Grand total price (" + snapshot.priceSymbol + ")"), SheetCell::num(snapshot.grandTotalPrice)});
    }

    if (tmpl.showPartInfo) appendRowsToOverview("Part info:", partSheet);
    if (tmpl.showTubeInfo) appendRowsToOverview("Tube info:", tubeSheet);
    if (tmpl.showNestSummary) appendRowsToOverview("Nest summary:", summarySheet);
    if (tmpl.showNestList) appendRowsToOverview("Nest list:", listSheet);
    appendRowsToOverview("Totals:", totalsSheet);

    std::vector<SheetDef> sheets{overview};
    if (tmpl.showPartInfo) sheets.push_back(partSheet);
    if (tmpl.showTubeInfo) sheets.push_back(tubeSheet);
    if (tmpl.showNestSummary) sheets.push_back(summarySheet);
    if (tmpl.showNestList) sheets.push_back(listSheet);
    sheets.push_back(totalsSheet);
    return sheets;
}

} // namespace

std::string buildReportXlsxBytes(const ReportSnapshot &snapshot,
                                 const ReportUserTemplate &tmpl,
                                 SystemUnitMode unitMode) {
    const auto sheets = buildWorkbookSheets(snapshot, tmpl, unitMode);

    std::vector<std::string> sharedStrings;
    std::map<std::string, int> stringIndex;
    std::size_t totalStringRefs = 0;

    auto internString = [&](const std::string &s) -> int {
        ++totalStringRefs;
        const auto it = stringIndex.find(s);
        if (it != stringIndex.end()) return it->second;
        const int idx = static_cast<int>(sharedStrings.size());
        sharedStrings.push_back(s);
        stringIndex.emplace(s, idx);
        return idx;
    };

    std::vector<std::string> worksheetXmls;
    worksheetXmls.reserve(sheets.size());

    for (const auto &sh : sheets) {
        std::ostringstream ws;
        ws.imbue(std::locale::classic());
        ws << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
           << "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">";
        if (!sh.colWidths.empty()) {
            ws << "<cols>";
            for (std::size_t c = 0; c < sh.colWidths.size(); ++c) {
                ws << "<col min=\"" << (c + 1) << "\" max=\"" << (c + 1)
                   << "\" width=\"" << fmtNum(sh.colWidths[c], 2) << "\" customWidth=\"1\"/>";
            }
            ws << "</cols>";
        }
        ws << "<sheetData>";
        for (std::size_t r = 0; r < sh.rows.size(); ++r) {
            const auto &row = sh.rows[r];
            ws << "<row r=\"" << (r + 1) << "\">";
            for (std::size_t c = 0; c < row.size(); ++c) {
                const auto &cell = row[c];
                if (cell.kind == CellKind::Empty) continue;
                const std::string ref = colLetters(static_cast<int>(c)) + std::to_string(r + 1);
                if (cell.kind == CellKind::Text) {
                    const int sIdx = internString(cell.text);
                    ws << "<c r=\"" << ref << "\" s=\"" << cell.styleId
                       << "\" t=\"s\"><v>" << sIdx << "</v></c>";
                } else if (cell.kind == CellKind::Number) {
                    ws << "<c r=\"" << ref << "\" s=\"" << cell.styleId
                       << "\"><v>" << fmtNum(cell.number, 6) << "</v></c>";
                }
            }
            ws << "</row>";
        }
        ws << "</sheetData></worksheet>";
        worksheetXmls.push_back(ws.str());
    }

    std::ostringstream sst;
    sst << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        << "<sst xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" count=\""
        << totalStringRefs << "\" uniqueCount=\"" << sharedStrings.size() << "\">";
    for (const auto &s : sharedStrings) {
        sst << "<si><t xml:space=\"preserve\">" << xmlEscape(s) << "</t></si>";
    }
    sst << "</sst>";

    std::ostringstream ct;
    ct << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
       << "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
       << "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
       << "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
       << "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
       << "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
       << "<Override PartName=\"/xl/sharedStrings.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sharedStrings+xml\"/>";
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        ct << "<Override PartName=\"/xl/worksheets/sheet" << (i + 1)
           << ".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>";
    }
    ct << "</Types>";

    const std::string rootRels =
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>";

    std::ostringstream wb;
    wb << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
       << "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
       << "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">"
       << "<sheets>";
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        wb << "<sheet name=\"" << xmlEscape(sheets[i].name) << "\" sheetId=\"" << (i + 1)
           << "\" r:id=\"rId" << (i + 1) << "\"/>";
    }
    wb << "</sheets></workbook>";

    std::ostringstream wbRels;
    wbRels << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
           << "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">";
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        wbRels << "<Relationship Id=\"rId" << (i + 1)
               << "\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet"
               << (i + 1) << ".xml\"/>";
    }
    wbRels << "<Relationship Id=\"rId" << (sheets.size() + 1)
           << "\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>"
           << "<Relationship Id=\"rId" << (sheets.size() + 2)
           << "\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/sharedStrings\" Target=\"sharedStrings.xml\"/>"
           << "</Relationships>";

    const std::string stylesXml =
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
        "<fonts count=\"4\">"
        "<font><sz val=\"11\"/><name val=\"Segoe UI\"/></font>"
        "<font><b/><sz val=\"16\"/><name val=\"Segoe UI\"/></font>"
        "<font><b/><sz val=\"12\"/><name val=\"Segoe UI\"/></font>"
        "<font><b/><sz val=\"11\"/><name val=\"Segoe UI\"/></font>"
        "</fonts>"
        "<fills count=\"3\">"
        "<fill><patternFill patternType=\"none\"/></fill>"
        "<fill><patternFill patternType=\"gray125\"/></fill>"
        "<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FFD9E1F2\"/><bgColor indexed=\"64\"/></patternFill></fill>"
        "</fills>"
        "<borders count=\"2\">"
        "<border><left/><right/><top/><bottom/><diagonal/></border>"
        "<border>"
        "<left style=\"thin\"><color rgb=\"FF999999\"/></left>"
        "<right style=\"thin\"><color rgb=\"FF999999\"/></right>"
        "<top style=\"thin\"><color rgb=\"FF999999\"/></top>"
        "<bottom style=\"thin\"><color rgb=\"FF999999\"/></bottom>"
        "<diagonal/>"
        "</border>"
        "</borders>"
        "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>"
        "<cellXfs count=\"6\">"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>"
        "<xf numFmtId=\"0\" fontId=\"1\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyFont=\"1\"/>"
        "<xf numFmtId=\"0\" fontId=\"2\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyFont=\"1\"/>"
        "<xf numFmtId=\"0\" fontId=\"3\" fillId=\"2\" borderId=\"1\" xfId=\"0\" applyFont=\"1\" applyFill=\"1\" applyBorder=\"1\" applyAlignment=\"1\"><alignment horizontal=\"center\" vertical=\"center\" wrapText=\"1\"/></xf>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"1\" xfId=\"0\" applyBorder=\"1\" applyAlignment=\"1\"><alignment vertical=\"center\"/></xf>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"1\" xfId=\"0\" applyBorder=\"1\" applyAlignment=\"1\"><alignment horizontal=\"right\" vertical=\"center\"/></xf>"
        "</cellXfs>"
        "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>"
        "</styleSheet>";

    std::vector<ZipEntryInput> entries{
        {"[Content_Types].xml", ct.str()},
        {"_rels/.rels", rootRels},
        {"xl/workbook.xml", wb.str()},
        {"xl/_rels/workbook.xml.rels", wbRels.str()},
        {"xl/styles.xml", stylesXml},
        {"xl/sharedStrings.xml", sst.str()},
    };
    for (std::size_t i = 0; i < worksheetXmls.size(); ++i) {
        entries.push_back({"xl/worksheets/sheet" + std::to_string(i + 1) + ".xml", worksheetXmls[i]});
    }
    return buildStoredZipArchive(entries);
}

std::string buildReportSpreadsheetMlXml(const ReportSnapshot &snapshot,
                                        const ReportUserTemplate &tmpl,
                                        SystemUnitMode unitMode) {
    const auto sheets = buildWorkbookSheets(snapshot, tmpl, unitMode);
    std::ostringstream xml;
    xml.imbue(std::locale::classic());
    xml << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<?mso-application progid=\"Excel.Sheet\"?>\n"
        << "<Workbook xmlns=\"urn:schemas-microsoft-com:office:spreadsheet\"\n"
        << " xmlns:ss=\"urn:schemas-microsoft-com:office:spreadsheet\">\n"
        << "<Styles>"
        << "<Style ss:ID=\"Default\" ss:Name=\"Normal\"><Font ss:FontName=\"Segoe UI\" ss:Size=\"11\"/></Style>"
        << "<Style ss:ID=\"s1\"><Font ss:FontName=\"Segoe UI\" ss:Size=\"16\" ss:Bold=\"1\"/></Style>"
        << "<Style ss:ID=\"s2\"><Font ss:FontName=\"Segoe UI\" ss:Size=\"12\" ss:Bold=\"1\"/></Style>"
        << "<Style ss:ID=\"s3\"><Font ss:FontName=\"Segoe UI\" ss:Size=\"11\" ss:Bold=\"1\"/><Interior ss:Color=\"#D9E1F2\" ss:Pattern=\"Solid\"/></Style>"
        << "<Style ss:ID=\"s4\"><Font ss:FontName=\"Segoe UI\" ss:Size=\"11\"/></Style>"
        << "<Style ss:ID=\"s5\"><Font ss:FontName=\"Segoe UI\" ss:Size=\"11\"/></Style>"
        << "</Styles>\n";
    for (const auto &sh : sheets) {
        xml << "<Worksheet ss:Name=\"" << xmlEscape(sh.name) << "\"><Table>";
        for (const auto &row : sh.rows) {
            xml << "<Row>";
            for (const auto &cell : row) {
                const std::string sid = cell.styleId > 0 ? (" ss:StyleID=\"s" + std::to_string(cell.styleId) + "\"") : "";
                if (cell.kind == CellKind::Text) {
                    xml << "<Cell" << sid << "><Data ss:Type=\"String\">" << xmlEscape(cell.text) << "</Data></Cell>";
                } else if (cell.kind == CellKind::Number) {
                    xml << "<Cell" << sid << "><Data ss:Type=\"Number\">" << fmtNum(cell.number, 6) << "</Data></Cell>";
                } else {
                    xml << "<Cell/>";
                }
            }
            xml << "</Row>\n";
        }
        xml << "</Table></Worksheet>\n";
    }
    xml << "</Workbook>\n";
    return xml.str();
}

bool writeReportExcelFile(const std::filesystem::path &path,
                          const ReportSnapshot &snapshot,
                          const ReportUserTemplate &tmpl,
                          SystemUnitMode unitMode,
                          std::string *error) {
    if (path.empty()) {
        if (error) *error = "Destination path cannot be empty.";
        return false;
    }
    if (snapshot.status != ReportStatus::Ready) {
        if (error) *error = snapshot.reason.empty() ? "Report data is unavailable." : snapshot.reason;
        return false;
    }
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const std::string payload = (ext == ".xml")
                                    ? buildReportSpreadsheetMlXml(snapshot, tmpl, unitMode)
                                    : buildReportXlsxBytes(snapshot, tmpl, unitMode);
    std::error_code ec;
    if (path.has_parent_path() && !path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        if (error) *error = "Cannot open destination file for writing: " + path.string();
        return false;
    }
    ofs.write(payload.data(), static_cast<std::streamsize>(payload.size()));
    ofs.flush();
    if (!ofs.good()) {
        if (error) *error = "Failed while writing workbook bytes to disk.";
        return false;
    }
    return true;
}

bool extractZipEntries(const std::string &zipBytes,
                       std::map<std::string, std::string> *outEntries,
                       std::string *error) {
    if (outEntries) outEntries->clear();
    if (zipBytes.size() < 22) {
        if (error) *error = "Archive is shorter than minimum ZIP EOCD record.";
        return false;
    }
    const auto eocdPos = zipBytes.size() - 22;
    if (getU32(zipBytes, eocdPos) != 0x06054B50u) {
        if (error) *error = "Missing ZIP End-Of-Central-Directory signature.";
        return false;
    }
    const std::uint16_t entryCount = getU16(zipBytes, eocdPos + 10);
    const std::uint32_t centralSize = getU32(zipBytes, eocdPos + 12);
    const std::uint32_t centralOffset = getU32(zipBytes, eocdPos + 16);
    if (static_cast<std::size_t>(centralOffset) + centralSize > eocdPos) {
        if (error) *error = "Central directory bounds exceed archive size.";
        return false;
    }

    std::size_t cursor = centralOffset;
    for (std::uint16_t i = 0; i < entryCount; ++i) {
        if (cursor + 46 > eocdPos || getU32(zipBytes, cursor) != 0x02014B50u) {
            if (error) *error = "Invalid central directory header.";
            return false;
        }
        const std::uint16_t method = getU16(zipBytes, cursor + 10);
        const std::uint32_t expectedCrc = getU32(zipBytes, cursor + 16);
        const std::uint32_t compSize = getU32(zipBytes, cursor + 20);
        const std::uint32_t uncompSize = getU32(zipBytes, cursor + 24);
        const std::uint16_t nameLen = getU16(zipBytes, cursor + 28);
        const std::uint16_t extraLen = getU16(zipBytes, cursor + 30);
        const std::uint16_t commentLen = getU16(zipBytes, cursor + 32);
        const std::uint32_t localOffset = getU32(zipBytes, cursor + 42);
        if (method != 0 || compSize != uncompSize) {
            if (error) *error = "Unsupported compression method in stored .xlsx validator.";
            return false;
        }
        if (cursor + 46 + nameLen + extraLen + commentLen > eocdPos) {
            if (error) *error = "Central directory filename exceeds bounds.";
            return false;
        }
        const std::string name = zipBytes.substr(cursor + 46, nameLen);
        cursor += 46 + nameLen + extraLen + commentLen;

        if (static_cast<std::size_t>(localOffset) + 30 > centralOffset ||
            getU32(zipBytes, localOffset) != 0x04034B50u) {
            if (error) *error = "Invalid local file header for " + name;
            return false;
        }
        const std::uint16_t localNameLen = getU16(zipBytes, localOffset + 26);
        const std::uint16_t localExtraLen = getU16(zipBytes, localOffset + 28);
        const std::size_t dataPos = static_cast<std::size_t>(localOffset) + 30 + localNameLen + localExtraLen;
        if (dataPos + compSize > centralOffset) {
            if (error) *error = "Local entry payload exceeds archive bounds for " + name;
            return false;
        }
        std::string content = zipBytes.substr(dataPos, compSize);
        if (crc32Ieee(content) != expectedCrc) {
            if (error) *error = "CRC-32 mismatch for " + name;
            return false;
        }
        if (outEntries) (*outEntries)[name] = std::move(content);
    }
    return true;
}

} // namespace ltc
