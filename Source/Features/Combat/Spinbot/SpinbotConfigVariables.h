#pragma once
#include <Config/ConfigVariable.h>
namespace spinbot_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(Mode, int, 0); // 0=Spin, 1=Jitter, 2=Static
    CONFIG_VARIABLE(Speed, float, 12.0f);
}
