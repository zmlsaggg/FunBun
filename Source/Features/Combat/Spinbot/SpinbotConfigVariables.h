#pragma once
#include <Config/ConfigVariable.h>
namespace spinbot_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(Mode, int, 0); // 0=Spin, 1=Jitter, 2=Static
    CONFIG_VARIABLE(Speed, int, 2);
    CONFIG_VARIABLE(PitchMode, int, 0); // 0=Off, 1=Down, 2=Up, 3=Level // 0=slow, 1=medium, 2=fast, 3=very fast, 4=maximum
}
