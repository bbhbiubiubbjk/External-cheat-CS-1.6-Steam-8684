#include "local_player.h"
#include "../common/offsets.h"
#include "../core/memory.h"
#include "../core/game_context.h"

namespace game {

    LocalPlayer ReadLocalPlayer() {
        LocalPlayer p{};
        auto& ctx = core::Context();
        ctx.entityListPtr = 0;
        ctx.localPlayerValid = false;
        ctx.localIndex = -1;
        ctx.localTeam = 0;
        for (int i = 0; i < 3; ++i) {
            ctx.myPos[i] = 0.0f;
            ctx.myAngles[i] = 0.0f;
        }

        uint32_t entityList = 0;
        ctx.localPlayerStatus = "Entity list unavailable";
        if (!ctx.hwBase ||
            !core::ReadMemory(ctx.hwBase + offsets::ENTITY_LIST_PTR, entityList) ||
            !entityList) {
            return p;
        }
        ctx.entityListPtr = entityList;

        uint32_t baseAddress = 0;
        uint32_t objectData = 0;
        int32_t team = 0;
        ctx.localPlayerStatus = "Local slot read failed";
        if (!core::ReadMemory(entityList + offsets::LOCAL_INDEX, baseAddress)) return p;
        ctx.localPlayerStatus = "Local slot is empty";
        if (!baseAddress) return p;
        ctx.localPlayerStatus = "Object pointer read failed";
        if (!core::ReadMemory(baseAddress + offsets::ENTITY_OBJECT_DATA, objectData)) return p;
        ctx.localPlayerStatus = "Object pointer is null";
        if (!objectData) return p;
        ctx.localPlayerStatus = "Team read failed";
        if (!core::ReadMemory(baseAddress + offsets::ENTITY_TEAM, team)) return p;
        ctx.localPlayerStatus = "Health read failed";
        if (!core::ReadMemory(objectData + offsets::ENTITY_HEALTH, p.health)) return p;

        struct Position { float values[3]; } position{};
        ctx.localPlayerStatus = "Position read failed";
        if (!core::ReadMemory(objectData + offsets::ENTITY_POSITION, position)) {
            return p;
        }

        struct ViewAngles { float pitch, yaw; } angles{};
        core::ReadMemory(ctx.hwBase + offsets::VIEW_ANGLES, angles);

        p.team = team;
        p.position[0] = position.values[0];
        p.position[1] = position.values[1];
        p.position[2] = position.values[2];
        p.viewAngles[0] = angles.pitch;
        p.viewAngles[1] = angles.yaw;
        p.valid = true;

        ctx.localTeam = p.team;
        ctx.localPlayerValid = true;
        ctx.localPlayerStatus = "Ready";
        for (int i = 0; i < 3; ++i) {
            ctx.myPos[i] = p.position[i];
            ctx.myAngles[i] = p.viewAngles[i];
        }
        return p;
    }
}
