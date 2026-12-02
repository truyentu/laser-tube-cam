#pragma once

#include <geometry/api/IPartBuilder.h>

#ifdef LTC_HAS_OCCT
#include <TopoDS_Shape.hxx>
#endif

namespace ltc {

class OcctPartBuilder : public IPartBuilder {
public:
    Result<bool, std::string> buildInto(const PartDrawSpec& spec,
                                        ITubeAnalyzer& analyzer) override;
    Result<SmartDrawExtraction, std::string> buildAndExtractSmartDraw(
        const PartDrawSpec& spec, double seamAngleDeg, ITubeAnalyzer& analyzer) override;

#ifdef LTC_HAS_OCCT
    static TopoDS_Shape buildHollowTube(const PartDrawSpec& spec, std::string& err);
    static TopoDS_Shape buildSmartFeatureCutter(const SmartDrawFeature& feature,
                                                const TubeProfile& baseProfile,
                                                std::string& err,
                                                int nestedFilterMode = 0);
    static TopoDS_Shape buildSolidShape(const PartDrawSpec& spec,
                                        std::string& err,
                                        double* outShiftX = nullptr);

private:
    // Khoét 1 lỗ vào tube, trả shape sau cut.
    static TopoDS_Shape cutHole(const TopoDS_Shape& tube, const HoleSpec& hole,
                                const TubeProfile& profile, std::string& err);
#endif
};

} // namespace ltc
