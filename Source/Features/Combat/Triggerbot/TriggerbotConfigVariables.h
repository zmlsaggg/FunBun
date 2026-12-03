#pragma once
#include <Config/ConfigVariable.h>
namespace triggerbot_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(DelayTicks, int, 0); // Legacy command-tick delay.
    CONFIG_VARIABLE(AimTimeMs, int, 0); // Target dwell time before firing.
    CONFIG_VARIABLE(DelayMilliseconds, int, 0); // Reaction delay after dwell time.
    CONFIG_VARIABLE(IgnoreTeammates, bool, true);
    CONFIG_VARIABLE(IgnoreFlash, bool, true);
    CONFIG_VARIABLE(OnlyScoped, bool, false);
    CONFIG_VARIABLE(OnlySnipers, bool, false);
}
