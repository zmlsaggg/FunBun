#pragma once

#include <CS2/Classes/CCSGOInput.h>

using CSGOInputCreateMoveCallback = void(*)(cs2::CCSGOInput*, int, char);

using CSGOInputUserCmdCallback = void(*)(cs2::CCSGOInput*, int, void*);
