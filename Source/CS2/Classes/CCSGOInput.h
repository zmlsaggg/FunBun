#pragma once

namespace cs2 {

struct CUserCmd;

struct CCSGOInput {
    // Current CS2 client.dll CreateMove entry point.
    using CreateMove = bool(CCSGOInput* thisptr, int slot, CUserCmd* cmd);

    // Confirmed against the current published CS2 pattern database.
    static constexpr int kCreateMoveVtableSlot = 5;
};

}
