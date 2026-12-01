#pragma once

namespace cs2 {

struct CCSGOInput {
    // Verified current client.dll CreateMove prototype.
    using CreateMove = void(CCSGOInput* thisptr, int slot, char commandType);
};

}
