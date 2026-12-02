#pragma once

#include "CSGOInputHook.h"
#include "PeepEventsHook.h"
#include "ViewRenderHook.h"

#include <CS2/Classes/CViewRender.h>
#include <CS2/Classes/CCSGOInput.h>
#include <Vmt/VmtLengthCalculator.h>

struct Hooks {
    Hooks(PeepEventsHook peepEventsHook, cs2::CViewRender** viewRender, cs2::CCSGOInput** csgoInput,
        cs2::CCSGOInput::CreateMove* expectedCreateMove, CSGOInputHook::CreateMoveUserCmd* expectedCreateMoveUserCmd,
        CSGOInputHook::SetViewAngles* setViewAngles,
        CSGOInputHook::GetViewAngles* getViewAngles, ConfigVariables* configVariables,
        CSGOInputCreateMoveCallback createMoveCallback, CSGOInputUserCmdCallback userCmdCallback,
        const VmtLengthCalculator& clientVmtLengthCalculator) noexcept
        : clientVmtLengthCalculator{clientVmtLengthCalculator}
        , peepEventsHook{peepEventsHook}
        , viewRenderHook{viewRender, clientVmtLengthCalculator}
        , csgoInputHook{csgoInput, expectedCreateMove, expectedCreateMoveUserCmd, setViewAngles, getViewAngles,
            configVariables, createMoveCallback, userCmdCallback, clientVmtLengthCalculator}
    {
    }

    VmtLengthCalculator clientVmtLengthCalculator;
    VmtSwapper clientModeVmtSwapper;
    cs2::ClientModeCSNormal::GetViewmodelFov* originalGetViewmodelFov{nullptr};
    PeepEventsHook peepEventsHook;
    ViewRenderHook viewRenderHook;
    CSGOInputHook csgoInputHook;
};
