#pragma once

#include <Config/ConfigVariable.h>

namespace rcs_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(Standalone, bool, false);
    CONFIG_VARIABLE(Scale, int, 100); // Percent; runtime clamps to 0..200.
    CONFIG_VARIABLE(OnlyWhileFiring, bool, true);
    CONFIG_VARIABLE(WeaponGroup, int, 0); // 0=All, 1=Rifles, 2=SMGs, 3=Heavy
}
