#pragma once
#include <core/tube_document.h>
#include <optional>

namespace ltc {
struct ResultOrderPlan {
    std::vector<std::string> order;
    bool changed = false;
};
enum class StaticOrderStep { MoveFirst, MoveEarlier, MoveLater, MoveLast };
std::optional<ResultOrderPlan> sortResultAlongY(const TubeDocument &,const std::string &resultId,std::string *error=nullptr);
std::optional<ResultOrderPlan> sortResultByFace(const TubeDocument &,const std::string &resultId,double segmentLengthMm,std::string *error=nullptr);
ResultOrderPlan stepResultContourOrder(const std::vector<std::string> &,const std::string &selectedKey,StaticOrderStep);
}
