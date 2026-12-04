#pragma once
#include <core/tube_document.h>
#include <optional>
#include <vector>

namespace ltc {
struct ResultOrderPlan {
    std::vector<std::string> order;
    bool changed = false;
};
struct SafeOrderAudit {
    bool isSafe = true;
    int chuckEndBeforeInteriorCount = 0;
    int flangeBeforeWebCount = 0;
    int childAfterParentCount = 0;
    int placementsAffected = 0;
};
enum class StaticOrderStep { MoveFirst, MoveEarlier, MoveLater, MoveLast };
std::optional<ResultOrderPlan> sortResultAlongY(const TubeDocument &,const std::string &resultId,std::string *error=nullptr);
std::optional<ResultOrderPlan> sortResultByFace(const TubeDocument &,const std::string &resultId,double segmentLengthMm,std::string *error=nullptr);
std::optional<ResultOrderPlan> sortResultPhysicallySafe(const TubeDocument &,const std::string &resultId,
                                                        std::optional<double> faceSegmentLengthMm=std::nullopt,
                                                        std::string *error=nullptr);
SafeOrderAudit inspectResultCuttingOrderSafety(const TubeDocument &,const std::string &resultId);
std::vector<int> sortPartFeaturesPhysicallySafe(const LibraryPart &source,const LayerPart &binding,
                                                const std::array<ProjectLayer,8> *layers=nullptr);
ResultOrderPlan stepResultContourOrder(const std::vector<std::string> &,const std::string &selectedKey,StaticOrderStep);
}
