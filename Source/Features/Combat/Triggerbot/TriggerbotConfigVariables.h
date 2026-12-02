#pragma once
#include <Config/ConfigVariable.h>
namespace triggerbot_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(DelayTicks, int, 0);
    CONFIG_VARIABLE(IgnoreTeammates, bool, true);
}
