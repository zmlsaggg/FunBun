#pragma once

#include <CS2/Classes/CCSGOInput.h>

using CSGOInputCreateMoveCallback = void(*)(cs2::CCSGOInput*, int, char);

using CSGOInputUserCmdCallback = void(*)(cs2::CCSGOInput*, int, void*);

// Called before the engine serializes/checksums the current command.
using CSGOInputWriteMoveCrcCallback = void(*)(cs2::CCSGOInput*, void*);
