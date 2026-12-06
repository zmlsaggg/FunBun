#include <cmath>
#include <limits>

#include <gtest/gtest.h>

#include <Features/Combat/Aimbot/AimAssist.h>

TEST(AimAssist, SmoothResponseIsIndependentOfTickSubdivision)
{
    aim_assist::Parameters parameters;
    parameters.strength = 100.0f;
    parameters.speed = 720.0f;

    const auto fullStep = aim_assist::step(0.0f, 10.0f, 1.0f / 64.0f, parameters);
    const auto firstHalf = aim_assist::step(0.0f, 10.0f, 1.0f / 128.0f, parameters);
    const auto secondHalf = aim_assist::step(0.0f, 10.0f - firstHalf.yaw, 1.0f / 128.0f, parameters);

    EXPECT_NEAR(fullStep.yaw, firstHalf.yaw + secondHalf.yaw, 0.0001f);
}

TEST(AimAssist, SnapUsesItsRadiusAndSmoothDoesNotOvershoot)
{
    aim_assist::Parameters parameters;
    parameters.mode = aim_assist::Mode::Snap;
    parameters.snapFov = 2.0f;

    EXPECT_FLOAT_EQ(aim_assist::step(0.0f, 1.0f, 1.0f / 64.0f, parameters).yaw, 1.0f);
    EXPECT_LT(aim_assist::step(0.0f, 5.0f, 1.0f / 64.0f, parameters).yaw, 5.0f);

    parameters.mode = aim_assist::Mode::Smooth;
    const auto result = aim_assist::step(10.0f, 20.0f, 1.0f / 64.0f, parameters);
    EXPECT_LT(result.pitch, 10.0f);
    EXPECT_LT(result.yaw, 20.0f);
    EXPECT_LE(std::hypot(result.pitch, result.yaw), parameters.speed / 64.0f + 0.00001f);
}

TEST(AimAssist, MagnetWeakensAtOuterRadiusAndDeadzoneSuppressesNoise)
{
    aim_assist::Parameters parameters;
    parameters.mode = aim_assist::Mode::Magnet;
    parameters.speed = 720.0f;

    const auto nearTarget = aim_assist::step(0.0f, 1.0f, 1.0f / 64.0f, parameters).yaw;
    const auto farTarget = aim_assist::step(0.0f, 3.0f, 1.0f / 64.0f, parameters).yaw;
    EXPECT_GT(nearTarget, farTarget / 3.0f);

    EXPECT_FLOAT_EQ(aim_assist::step(0.0f, 0.01f, 1.0f / 64.0f, parameters).yaw, 0.0f);
    EXPECT_FLOAT_EQ(aim_assist::step(0.0f, std::numeric_limits<float>::quiet_NaN(), 1.0f, parameters).yaw, 0.0f);
}

TEST(AimAssist, AcquisitionWaitsForReactionAndTargetSwitch)
{
    aim_assist::Acquisition acquisition;

    EXPECT_FALSE(acquisition.ready(1, 1.0f, 0.1f, 0.2f));
    EXPECT_TRUE(acquisition.ready(1, 1.11f, 0.1f, 0.2f));

    EXPECT_FALSE(acquisition.ready(2, 2.0f, 0.1f, 0.2f));
    EXPECT_FALSE(acquisition.ready(2, 2.11f, 0.1f, 0.2f));
    EXPECT_TRUE(acquisition.ready(2, 2.21f, 0.1f, 0.2f));
}

TEST(AimAssist, AcquisitionResetsOnClockRollbackOrInvalidInput)
{
    aim_assist::Acquisition acquisition;

    EXPECT_FALSE(acquisition.ready(7, 10.0f, 0.2f, 0.2f));
    EXPECT_FALSE(acquisition.ready(7, 9.0f, 0.2f, 0.2f));
    EXPECT_FALSE(acquisition.ready(0, 9.1f, 0.2f, 0.2f));
    EXPECT_FALSE(acquisition.ready(7, std::numeric_limits<float>::infinity(), 0.2f, 0.2f));
    EXPECT_TRUE(acquisition.ready(7, 1.0f, 0.0f, 0.0f));
}
