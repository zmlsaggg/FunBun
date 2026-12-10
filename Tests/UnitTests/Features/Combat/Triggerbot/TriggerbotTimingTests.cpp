#include <gtest/gtest.h>

#include <Features/Combat/Triggerbot/TriggerbotTiming.h>

TEST(TriggerbotTiming, ZeroDelayIsImmediatelyReady)
{
    EXPECT_TRUE(triggerbot::delayElapsed(10.0f, 10.0f, 0, 0));
    EXPECT_TRUE(triggerbot::timeDelaySatisfied(false, -1.0f, -1.0f, 0, 0));
}

TEST(TriggerbotTiming, AimAndReactionDelayAreCombined)
{
    EXPECT_FALSE(triggerbot::delayElapsed(10.099f, 10.0f, 60, 40));
    EXPECT_TRUE(triggerbot::delayElapsed(10.101f, 10.0f, 60, 40));
}

TEST(TriggerbotTiming, ValuesAreClamped)
{
    EXPECT_FALSE(triggerbot::delayElapsed(12.9f, 10.0f, 5000, 5000));
    EXPECT_TRUE(triggerbot::delayElapsed(13.001f, 10.0f, 5000, 5000));
}

TEST(TriggerbotTiming, InvalidTimeNeverFires)
{
    EXPECT_FALSE(triggerbot::delayElapsed(NAN, 10.0f, 0, 0));
    EXPECT_FALSE(triggerbot::delayElapsed(10.0f, -1.0f, 0, 0));
}

TEST(TriggerbotTiming, MissingEngineTimeCannotBypassConfiguredDelay)
{
    EXPECT_FALSE(triggerbot::timeDelaySatisfied(false, -1.0f, -1.0f, 1, 0));
    EXPECT_FALSE(triggerbot::timeDelaySatisfied(false, -1.0f, 10.0f, 0, 1));
    EXPECT_TRUE(triggerbot::timeDelaySatisfied(true, 10.0f, 10.0f, 0, 0));
}

TEST(TriggerbotTiming, AvailableEngineTimeHonorsConfiguredDelay)
{
    EXPECT_FALSE(triggerbot::timeDelaySatisfied(true, 10.050f, 10.0f, 60, 40));
    EXPECT_TRUE(triggerbot::timeDelaySatisfied(true, 10.101f, 10.0f, 60, 40));
}
