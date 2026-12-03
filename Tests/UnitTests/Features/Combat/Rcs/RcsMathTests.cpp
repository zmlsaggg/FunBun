#include <gtest/gtest.h>

#include <Features/Combat/Rcs/RcsMath.h>

TEST(RcsMath, CorrectionUsesPunchDelta)
{
    const auto delta = rcs::correction({1.0f, 2.0f}, {3.0f, 5.0f}, 1.0f);
    EXPECT_FLOAT_EQ(delta.pitch, -2.0f);
    EXPECT_FLOAT_EQ(delta.yaw, -3.0f);
}

TEST(RcsMath, ScaleIsBounded)
{
    const auto zero = rcs::correction({1.0f, 2.0f}, {3.0f, 5.0f}, -1.0f);
    EXPECT_FLOAT_EQ(zero.pitch, 0.0f);
    const auto maximum = rcs::correction({0.0f, 0.0f}, {60.0f, 30.0f}, 9.0f);
    EXPECT_FLOAT_EQ(maximum.pitch, -120.0f);
    EXPECT_FLOAT_EQ(maximum.yaw, -60.0f);
}

TEST(RcsMath, InvalidPunchDoesNotProduceNan)
{
    const auto delta = rcs::correction({NAN, 0.0f}, {1.0f, 1.0f}, 1.0f);
    EXPECT_FLOAT_EQ(delta.pitch, 0.0f);
    EXPECT_FLOAT_EQ(delta.yaw, 0.0f);
}

TEST(RcsMath, ApplyNormalizesYawAndClampsPitch)
{
    const auto result = rcs::apply({80.0f, 170.0f}, {20.0f, 30.0f});
    EXPECT_FLOAT_EQ(result.pitch, 89.0f);
    EXPECT_FLOAT_EQ(result.yaw, -160.0f);
}
