#pragma once

#include <cstdint>

#include <Config/ConfigVariable.h>

// Skin selection is stored as numeric paint-kit IDs. The UI layer will expose
// searchable selection rather than hard-coding the full rotating CS2 catalog.
namespace skin_changer_vars {
    CONFIG_VARIABLE(Enabled, bool, false);
    CONFIG_VARIABLE(StatTrakEnabled, bool, false);
    CONFIG_VARIABLE(StatTrakValue, std::uint16_t, 1337);
    CONFIG_VARIABLE(DefaultWear, std::uint16_t, 10);
    CONFIG_VARIABLE(DefaultSeed, std::uint16_t, 0);
}
