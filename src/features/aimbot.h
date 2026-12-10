#pragma once
#include "../common/types.h"
#include "../game/entity.h"
#include "../game/local_player.h"

namespace features {
    types::AimbotSettings& AimbotConfig();
    struct AimDiagnostics {
        int slotsRead = 0;
        int validEntities = 0;
        int teamRejected = 0;
        int healthRejected = 0;
        int fovRejected = 0;
        int targetSlot = -1;
        bool triggerHeld = false;
        const char* status = "Waiting for a frame";
    };
    const AimDiagnostics& CurrentAimDiagnostics();
    const AimDiagnostics& LastTriggeredAimDiagnostics();
    void UpdateAimbot(const game::LocalPlayer& localPlayer, const game::Entity* entities,
                      int count, bool menuVisible);
    void DrawFovCircle();
}
