#pragma once
#include "CamCraftProducer.h"
namespace ltc {
struct LeadCheckItem {
    ContourRef contour;
    bool invalidIn=false,invalidOut=false;
    double suggestedInLengthMm=0,suggestedOutLengthMm=0;
    std::string reason;
};
std::vector<LeadCheckItem> checkPartLeads(const CamPart &,const CamSourcePaths &);
Result<CamPart,CamPathError> autoAdjustPartLeads(const CamPart &,const CamSourcePaths &);
}
