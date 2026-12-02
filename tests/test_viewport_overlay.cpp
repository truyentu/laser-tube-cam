#include <gtest/gtest.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <core/tube_profile.h>

using namespace ltc;

// Task 1.1: Test logic format tube info text (không cần QWidget/Qt)
// Implementation nằm trong TubeViewerWidget::setTubeInfo()

namespace {

// Helper: format text giống TubeViewerWidget::setTubeInfo()
std::string formatTubeInfo(const TubeProfile& profile) {
    if (profile.length <= 0.0 || profile.wallThickness <= 0.0) {
        return std::string();
    }

    std::ostringstream oss;
    oss << std::fixed;

    if (profile.isRound()) {
        double diameter = profile.outerRadius * 2.0;
        oss << "Circle D" << std::setprecision(1) << diameter
            << " X Thickness" << std::setprecision(1) << profile.wallThickness
            << " X Length" << std::setprecision(0) << profile.length
            << " Unit: mm";
    } else if (profile.type == ProfileType::Square) {
        oss << "Square " << std::setprecision(0) << profile.width
            << " X Thickness" << std::setprecision(1) << profile.wallThickness
            << " X Length" << std::setprecision(0) << profile.length
            << " Unit: mm";
    } else if (profile.isRectangular()) {
        oss << "Rect " << std::setprecision(0) << profile.width
            << "×" << std::setprecision(0) << profile.height
            << " X Thickness" << std::setprecision(1) << profile.wallThickness
            << " X Length" << std::setprecision(0) << profile.length
            << " Unit: mm";
    }
    return oss.str();
}

} // namespace

TEST(TubeInfoFormat, RoundProfile) {
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 25.5;  // D51
    profile.wallThickness = 1.5;
    profile.length = 500.0;

    std::string text = formatTubeInfo(profile);
    EXPECT_EQ(text, "Circle D51.0 X Thickness1.5 X Length500 Unit: mm");
}

TEST(TubeInfoFormat, RectProfile) {
    TubeProfile profile;
    profile.type = ProfileType::Rectangular;
    profile.width = 60.0;
    profile.height = 40.0;
    profile.wallThickness = 2.0;
    profile.length = 1000.0;

    std::string text = formatTubeInfo(profile);
    EXPECT_EQ(text, "Rect 60×40 X Thickness2.0 X Length1000 Unit: mm");
}

TEST(TubeInfoFormat, SquareProfile) {
    TubeProfile profile;
    profile.type = ProfileType::Square;
    profile.width = 50.0;
    profile.height = 50.0;
    profile.wallThickness = 3.0;
    profile.length = 800.0;

    std::string text = formatTubeInfo(profile);
    EXPECT_EQ(text, "Square 50 X Thickness3.0 X Length800 Unit: mm");
}

TEST(TubeInfoFormat, EmptyProfile_Hides) {
    TubeProfile profile;  // all zeros
    std::string text = formatTubeInfo(profile);
    EXPECT_TRUE(text.empty());
}

TEST(TubeInfoFormat, ZeroLength_Hides) {
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 25.0;
    profile.wallThickness = 1.0;
    profile.length = 0.0;  // zero

    std::string text = formatTubeInfo(profile);
    EXPECT_TRUE(text.empty());
}

TEST(TubeInfoFormat, ZeroWall_Hides) {
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 25.0;
    profile.wallThickness = 0.0;  // zero
    profile.length = 500.0;

    std::string text = formatTubeInfo(profile);
    EXPECT_TRUE(text.empty());
}

TEST(TubeInfoFormat, RoundProfile_IntegerDiameter) {
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;  // D60
    profile.wallThickness = 2.0;
    profile.length = 1000.0;

    std::string text = formatTubeInfo(profile);
    EXPECT_EQ(text, "Circle D60.0 X Thickness2.0 X Length1000 Unit: mm");
}

TEST(TubeInfoFormat, RoundProfile_DecimalValues) {
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 25.125;  // D50.25
    profile.wallThickness = 1.75;
    profile.length = 500.5;

    std::string text = formatTubeInfo(profile);
    // Note: setprecision(1) làm tròn 1 decimal
    EXPECT_EQ(text, "Circle D50.2 X Thickness1.8 X Length500 Unit: mm");
}
