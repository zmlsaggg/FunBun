#pragma once
#include <Config/ConfigVariable.h>
namespace triggerbot_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(DelayTicks, int, 0);
    CONFIG_VARIABLE(IgnoreTeammates, bool, true);
    CONFIG_VARIABLE(IgnoreFlash, bool, true);
    CONFIG_VARIABLE(OnlyScoped, bool, false);
    CONFIG_VARIABLE(OnlySnipers, bool, false);
}
