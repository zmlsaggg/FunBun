#pragma once

#include <Config/ConfigVariable.h>

namespace anti_aim_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(Pitch, int, 0); // 0=Off, 1=Down, 2=Up, 3=Level
    CONFIG_VARIABLE(Yaw, int, 0); // 0=Off, 1=Backward, 2=Spin, 3=Jitter, 4=At Targets
    CONFIG_VARIABLE(SpinRange, int, 2); // 0=slow, 1=medium, 2=fast, 3=very fast, 4=maximum
    CONFIG_VARIABLE(JitterRange, int, 45);
    CONFIG_VARIABLE(ManualDirection, int, 0); // 0=None, 1=Left, 2=Right, 3=Back
    CONFIG_VARIABLE(AtTargets, bool, false);
    CONFIG_VARIABLE(AvoidBackstab, bool, false);
    CONFIG_VARIABLE(DisableWhileUse, bool, true);
    CONFIG_VARIABLE(DisableWhileGrenade, bool, true);
    CONFIG_VARIABLE(DisableWhileLadder, bool, true);
}
