#include <gtest/gtest.h>

#include <Features/Combat/AntiAim/AntiAimMath.h>

TEST(AntiAimMath, NormalizeYawWrapsBothDirections)
{
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(190.0f), -170.0f);
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(-190.0f), 170.0f);
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(720.0f), 0.0f);
}

TEST(AntiAimMath, InvalidYawFallsBackToZero)
{
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(INFINITY), 0.0f);
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(NAN), 0.0f);
}

TEST(AntiAimMath, PitchModesStayInsideEngineLimits)
{
    EXPECT_FLOAT_EQ(anti_aim::pitchForMode(anti_aim::PitchMode::Down, 0.0f), 89.0f);
    EXPECT_FLOAT_EQ(anti_aim::pitchForMode(anti_aim::PitchMode::Up, 0.0f), -89.0f);
    EXPECT_FLOAT_EQ(anti_aim::pitchForMode(anti_aim::PitchMode::Level, 25.0f), 0.0f);
    EXPECT_FLOAT_EQ(anti_aim::pitchForMode(anti_aim::PitchMode::Off, 120.0f), 89.0f);
}

TEST(AntiAimMath, YawModesUseNormalizedAngles)
{
    EXPECT_FLOAT_EQ(anti_aim::yawForMode(anti_aim::YawMode::Backward, 170.0f, 0.0f, 0.0f, 0.0f), -10.0f);
    EXPECT_FLOAT_EQ(anti_aim::yawForMode(anti_aim::YawMode::Spin, 170.0f, 0.0f, 30.0f, 0.0f), -160.0f);
    EXPECT_FLOAT_EQ(anti_aim::yawForMode(anti_aim::YawMode::Jitter, 170.0f, 0.0f, 0.0f, -45.0f), 125.0f);
    EXPECT_FLOAT_EQ(anti_aim::yawForMode(anti_aim::YawMode::AtTargets, 0.0f, 170.0f, 0.0f, 0.0f), -10.0f);
}

TEST(AntiAimMath, TargetYawUsesWorldCoordinates)
{
    EXPECT_NEAR(anti_aim::yawToTarget(0.0f, 0.0f, 0.0f, 10.0f), 90.0f, 0.001f);
    EXPECT_NEAR(anti_aim::yawToTarget(0.0f, 0.0f, -10.0f, 0.0f), 180.0f, 0.001f);
    EXPECT_FLOAT_EQ(anti_aim::yawToTarget(2.0f, 3.0f, 2.0f, 3.0f), 0.0f);
}

TEST(AntiAimMath, NormalizeYawHandlesHugeFiniteAnglesInConstantTime)
{
    const auto positive = anti_aim::normalizeYaw(1.0e30f);
    const auto negative = anti_aim::normalizeYaw(-1.0e30f);
    EXPECT_TRUE(anti_aim::isFinite(positive));
    EXPECT_TRUE(anti_aim::isFinite(negative));
    EXPECT_GE(positive, -180.0f);
    EXPECT_LE(positive, 180.0f);
    EXPECT_GE(negative, -180.0f);
    EXPECT_LE(negative, 180.0f);
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(180.0f), 180.0f);
    EXPECT_FLOAT_EQ(anti_aim::normalizeYaw(-180.0f), -180.0f);
}

TEST(AntiAimMath, SpinbotModesActuallyChangeYaw)
{
    using anti_aim::SpinbotMode;
    EXPECT_FLOAT_EQ(anti_aim::spinbotYaw(SpinbotMode::Spin, 10.0f, 7.0f, true), 17.0f);
    EXPECT_FLOAT_EQ(anti_aim::spinbotYaw(SpinbotMode::Jitter, 10.0f, 7.0f, true), 17.0f);
    EXPECT_FLOAT_EQ(anti_aim::spinbotYaw(SpinbotMode::Jitter, 10.0f, 7.0f, false), 3.0f);
    EXPECT_FLOAT_EQ(anti_aim::spinbotYaw(SpinbotMode::Static, 10.0f, 7.0f, true), 180.0f);
    EXPECT_FLOAT_EQ(anti_aim::spinbotYaw(SpinbotMode::Spin, 179.0f, 7.0f, true), -174.0f);
}
