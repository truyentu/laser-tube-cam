#include <gtest/gtest.h>
#include <core/result.h>
#include <string>

TEST(Result, OkHoldsValue) {
    auto r = ltc::Result<int, std::string>::ok(42);
    EXPECT_TRUE(r.isOk());
    EXPECT_FALSE(r.isErr());
    EXPECT_EQ(r.value(), 42);
}

TEST(Result, ErrHoldsError) {
    auto r = ltc::Result<int, std::string>::err("failed");
    EXPECT_FALSE(r.isOk());
    EXPECT_TRUE(r.isErr());
    EXPECT_EQ(r.error(), "failed");
}

TEST(Result, TakeValueMoves) {
    auto r = ltc::Result<std::string, int>::ok("hello");
    std::string val = r.takeValue();
    EXPECT_EQ(val, "hello");
}

TEST(Result, OkWithComplexType) {
    struct Data { int x; double y; };
    auto r = ltc::Result<Data, std::string>::ok(Data{10, 3.14});
    EXPECT_TRUE(r.isOk());
    EXPECT_EQ(r.value().x, 10);
    EXPECT_DOUBLE_EQ(r.value().y, 3.14);
}
