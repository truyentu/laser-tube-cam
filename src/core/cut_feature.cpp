#include "cut_feature.h"

namespace ltc {

CutFeature* FeatureList::findById(int id) {
    for (auto& f : features) {
        if (f.id == id) return &f;
    }
    return nullptr;
}

const CutFeature* FeatureList::findById(int id) const {
    for (const auto& f : features) {
        if (f.id == id) return &f;
    }
    return nullptr;
}

std::vector<const CutFeature*> FeatureList::throughFeatures() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.isThrough) result.push_back(&f);
    }
    return result;
}

std::vector<const CutFeature*> FeatureList::engraveFeatures() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.type == FeatureType::Engrave) result.push_back(&f);
    }
    return result;
}

std::vector<const CutFeature*> FeatureList::endCuts() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.isEndCut()) result.push_back(&f);
    }
    return result;
}

std::vector<const CutFeature*> FeatureList::innerFeatures() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.isInner()) result.push_back(&f);
    }
    return result;
}

} // namespace ltc
