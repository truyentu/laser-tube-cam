#include "CamJobCodec.h"
#include "CamJobJson.h"
#include "LtcpAuthoring.h"
#include "LtcpPreflight.h"
#include "LtcpJsonPointer.h"
#include <nlohmann/json.hpp>
#include <set>

namespace ltc::io {
namespace {
using json=nlohmann::json;
const std::set<std::string> capabilities{
    "cam-job/chart-path-v1", "cam-job/surface-normal-v1",
    "cam-job/arc-chart-v1", "cam-job/placement-once-v1"};
[[noreturn]] void fail(LtcpErrorCode code,const std::string &path,const char *message) {
    throw LtcpError(code,path,message);
}
void fields(const json &value,const std::string &path,std::initializer_list<const char *> names,
            std::initializer_list<const char *> optional={}) {
    if(!value.is_object())fail(LtcpErrorCode::TypeMismatch,path,"Expected object");
    std::set<std::string> known(names.begin(),names.end());
    known.insert(optional.begin(),optional.end());
    for(const auto &[key,item]:value.items())
        if(!known.contains(key))fail(LtcpErrorCode::InvalidValue,path+"/"+jsonPointerToken(key),"Unknown field; use extensions");
    for(const auto name:names)if(!value.contains(name))
        fail(LtcpErrorCode::MissingField,path+"/"+name,"Required field is missing");
}
std::string text(const json &value,const std::string &path) {
    if(!value.is_string())fail(LtcpErrorCode::TypeMismatch,path,"Expected string");
    return value.get<std::string>();
}
void equals(const json &root,const char *key,const char *expected,LtcpErrorCode code) {
    const auto path=std::string("/")+key;
    if(text(root.at(key),path)!=expected)fail(code,path,"Unsupported envelope semantics");
}
void checkCapabilities(const json &root) {
    const auto &value=root.at("capabilities"); fields(value,"/capabilities",{"required"});
    const auto &required=value.at("required");
    if(!required.is_array())fail(LtcpErrorCode::TypeMismatch,"/capabilities/required","Expected array");
    std::set<std::string> seen;
    for(std::size_t i=0;i<required.size();++i) {
        const auto path="/capabilities/required/"+std::to_string(i),name=text(required[i],path);
        if(!capabilities.contains(name))fail(LtcpErrorCode::UnsupportedCapability,path,"Unknown required capability");
        if(!seen.insert(name).second)fail(LtcpErrorCode::DuplicateId,path,"Duplicate required capability");
    }
    if(seen!=capabilities)fail(LtcpErrorCode::RequiredCapabilityMissing,"/capabilities/required","Incomplete capability set");
}
void checkEnvelope(const json &root) {
    // Extensions are optional; all other envelope fields are mandatory.
    fields(root,"",{"formatVersion","kind","jobSchema","frame","curveSpace","normalLaw",
        "units","generator","capabilities","job"},{"extensions"});
    equals(root,"formatVersion","2.0",LtcpErrorCode::UnsupportedVersion);
    equals(root,"kind","cam-job",LtcpErrorCode::UnsupportedKind);
    equals(root,"jobSchema","1.0",LtcpErrorCode::UnsupportedVersion);
    equals(root,"frame","part-local-x-right-handed-v1",LtcpErrorCode::InvalidValue);
    equals(root,"curveSpace","developed-xs-mm-v1",LtcpErrorCode::InvalidValue);
    equals(root,"normalLaw","stock-outward-v1",LtcpErrorCode::InvalidValue);
    const auto &units=root.at("units");
    fields(units,"/units",{"length","angle","feedrate","power","pierceTime","estimatedTime"});
    const json expected={{"length","mm"},{"angle","deg"},{"feedrate","mm/min"},
                         {"power","W"},{"pierceTime","ms"},{"estimatedTime","s"}};
    for(const auto &[key,value]:expected.items())
        if(text(units.at(key),"/units/"+key)!=value.get<std::string>())
            fail(LtcpErrorCode::InvalidValue,"/units/"+key,"Unsupported unit");
    fields(root.at("generator"),"/generator",{"name","version","engineSignature"});
    for(const auto key:{"name","version","engineSignature"})
        if(text(root.at("generator").at(key),std::string("/generator/")+key).empty())
            fail(LtcpErrorCode::InvalidValue,std::string("/generator/")+key,"Empty generator field");
    checkCapabilities(root);
    if(root.contains("extensions")&&!root.at("extensions").is_object())
        fail(LtcpErrorCode::TypeMismatch,"/extensions","Expected object");
}
json envelope(const CamJobDocument &doc,const LtcpLimits &limits) {
    json root={{"formatVersion","2.0"},{"kind","cam-job"},{"jobSchema","1.0"},
        {"frame","part-local-x-right-handed-v1"},{"curveSpace","developed-xs-mm-v1"},{"normalLaw","stock-outward-v1"},
        {"units",{{"length","mm"},{"angle","deg"},{"feedrate","mm/min"},{"power","W"},{"pierceTime","ms"},{"estimatedTime","s"}}},
        {"generator",{{"name","laser_asking-cam"},{"version","0.1.0"},{"engineSignature",doc.job.producerSignature}}},
        {"capabilities",{{"required",capabilities}}},{"job",writeCamJobRecords(doc.job)}};
    if(!doc.extensions.empty()) {
        auto extensions=json::object();
        for(const auto &[key,value]:doc.extensions) {
            try { preflightJson(value,limits); extensions[key]=json::parse(value); }
            catch(const LtcpError &e) { throw LtcpError(e.code,"/extensions/"+jsonPointerToken(key),e.what()); }
            catch(const json::exception &) { fail(LtcpErrorCode::InvalidValue,"/extensions/"+jsonPointerToken(key),"Invalid extension JSON"); }
        }
        root["extensions"]=std::move(extensions);
    }
    return root;
}
}
CamJobDocument readCamJobEnvelope(const nlohmann::json &root,const LtcpLimits &limits) {
    checkEnvelope(root);
    CamJobDocument doc; doc.job=readCamJobRecords(root.at("job"));
    if(root.at("generator").at("engineSignature")!=doc.job.producerSignature)
        fail(LtcpErrorCode::InvalidValue,"/generator/engineSignature","Producer signature mismatch");
    validateCamJob(doc.job,limits);
    if(root.contains("extensions"))for(const auto &[key,value]:root.at("extensions").items())doc.extensions[key]=value.dump();
    return doc;
}
std::string encodeCamJob(const CamJobDocument &doc,const LtcpLimits &limits) {
    validateCamJob(doc.job,limits);
    std::string bytes;
    try { bytes=envelope(doc,limits).dump(2); }
    catch(const json::exception &) { fail(LtcpErrorCode::InvalidValue,"/","Invalid JSON value or UTF-8"); }
    preflightJson(bytes,limits);
    return bytes;
}
CamJobDocument decodeCamJob(std::string_view bytes,const LtcpLimits &limits) {
    preflightJson(bytes,limits);
    try { return readCamJobEnvelope(json::parse(bytes.begin(),bytes.end()),limits); }
    catch(const json::parse_error &) { fail(LtcpErrorCode::Syntax,"/","Invalid JSON"); }
}
} // namespace ltc::io
