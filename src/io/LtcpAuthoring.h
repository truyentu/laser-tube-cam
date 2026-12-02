#pragma once
#include <core/cam_project.h>
#include <core/cam_job.h>
#include <nlohmann/json.hpp>

namespace ltc {
struct PartDrawSpec;
}

namespace ltc::io {
// Private codec seam. JSON never enters core's public model.
nlohmann::json writeAuthoring(const CamProject &);
CamProject readAuthoring(const nlohmann::json &);
nlohmann::json writeCamJobRecords(const CamJob &);
CamJob readCamJobRecords(const nlohmann::json &);
std::string writeSmartDrawEedf(const PartDrawSpec &);
bool readSmartDrawEedf(const std::string &, PartDrawSpec *, std::string *error = nullptr);
std::string writeCuttingHeadConfigJson(
    const std::vector<CuttingHeadPreset> &presets,
    const std::string &activeName,
    const std::map<std::string, std::string> &builtinAssociated3DFiles = {});
bool readCuttingHeadConfigJson(
    const std::string &bytes,
    std::vector<CuttingHeadPreset> *outPresets,
    std::string *outActiveName,
    std::string *error = nullptr,
    std::map<std::string, std::string> *outBuiltinAssociated3DFiles = nullptr);
std::string writeReportTemplateJson(const ReportUserTemplate &tmpl);
bool readReportTemplateJson(const std::string &bytes,
                            ReportUserTemplate *outTmpl,
                            std::string *error = nullptr);
std::string writeWorkspacePreferencesJson(const SystemConfig &sys,
                                          const ReportQuotationConfig &quote,
                                          const std::vector<ReportUserTemplate> &templates);
bool readWorkspacePreferencesJson(const std::string &bytes,
                                  SystemConfig *sys,
                                  ReportQuotationConfig *quote,
                                  std::vector<ReportUserTemplate> *templates,
                                  std::string *error = nullptr);
}
