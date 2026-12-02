#pragma once

#include <core/cut_feature.h>
#include <core/part_draw_spec.h>
#include <core/result.h>
#include <string>

namespace ltc {

class ITubeAnalyzer;

struct SmartDrawExtraction {
    TubeProfile effectiveProfile;
    FeatureList features;
};

// Dựng shape ống parametric từ PartDrawSpec, inject thẳng vào analyzer.
// KHÔNG trả TopoDS_Shape ra ngoài (giữ OCCT isolation) — giống IStepReader::transferToAnalyzer.
class IPartBuilder {
public:
    virtual ~IPartBuilder() = default;

    // Dựng ống + khoét lỗ theo spec, set kết quả vào analyzer.
    // Trả ok(true) nếu dựng hợp lệ; err(message) nếu spec sai hoặc boolean fail.
    virtual Result<bool, std::string> buildInto(const PartDrawSpec& spec,
                                                 ITubeAnalyzer& analyzer) = 0;

    virtual Result<SmartDrawExtraction, std::string> buildAndExtractSmartDraw(
        const PartDrawSpec& spec, double seamAngleDeg, ITubeAnalyzer& analyzer) {
        (void)spec;
        (void)seamAngleDeg;
        (void)analyzer;
        return Result<SmartDrawExtraction, std::string>::err("SmartDraw OCCT extraction unavailable");
    }
};

} // namespace ltc
