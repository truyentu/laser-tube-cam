#include "g4_craft_fixtures.h"
#include <compensation/CamCraftCheckLead.h>
using namespace ltc;
using namespace ltc::g4crafttest;
TEST(CamCraftWave2A, CheckLeadInspectsInvalidDraftAndAdjustsOnlyInterference) {
    auto f=fixture({SourceLine2D{{20,20},{32,20}},SourceLine2D{{32,20},{32,40}},
                    SourceLine2D{{32,40},{20,40}},SourceLine2D{{20,40},{20,20}}});
    intent(f).start=sideStart();auto l=lead();l.in.length=25;intent(f).lead=l;
    EXPECT_TRUE(applyCamCraft(f.part,f.raw).isErr());
    const auto issues=checkPartLeads(f.part,f.raw);ASSERT_EQ(issues.size(),1u);EXPECT_TRUE(issues[0].invalidIn);EXPECT_FALSE(issues[0].invalidOut);
    EXPECT_GT(issues[0].suggestedInLengthMm,0);EXPECT_LT(issues[0].suggestedInLengthMm,20);
    auto adjusted=autoAdjustPartLeads(f.part,f.raw);ASSERT_TRUE(adjusted.isOk());
    EXPECT_TRUE(checkPartLeads(adjusted.value(),f.raw).empty());
    EXPECT_TRUE(applyCamCraft(adjusted.value(),f.raw).isOk());
    auto good=f;intent(good).lead->in.length=3;EXPECT_TRUE(checkPartLeads(good.part,good.raw).empty());
}
