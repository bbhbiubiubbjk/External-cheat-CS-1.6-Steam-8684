#include "entity.h"
#include "../common/offsets.h"
#include "../core/memory.h"
#include "../common/math_utils.h"
#include "../core/game_context.h"
#include <algorithm>
#include <cmath>
#include <string_view>
#include "../core/process.h"

namespace game {

    Entity ReadEntity(uint32_t baseAddress, int index) {
        Entity e{};
        e.index = index;
        e.address = baseAddress;
        if (!baseAddress) return e;

        uint32_t objectData = 0;
        float health = 0.0f;
        int32_t team = 0;
        struct Position { float values[3]; } position{};
        if (!core::ReadMemory(baseAddress + offsets::ENTITY_OBJECT_DATA, objectData) ||
            !objectData ||
            !core::ReadMemory(baseAddress + offsets::ENTITY_TEAM, team) ||
            !core::ReadMemory(objectData + offsets::ENTITY_HEALTH, health) ||
            !core::ReadMemory(objectData + offsets::ENTITY_POSITION, position)) {
            return e;
        }

        e.health = health;
        e.team = team;
        e.position[0] = position.values[0];
        e.position[1] = position.values[1];
        e.position[2] = position.values[2];
        e.valid = true;
        return e;
    }

    void ReadAllEntities(Entity* out, int maxCount, const LocalPlayer& localPlayer) {
        auto& ctx = core::Context();
        ctx.slotsRead = 0;
        if (!out || maxCount <= 0) return;
        std::fill_n(out, maxCount, Entity{});
        if (!localPlayer.valid) return;

        if (!ctx.entityListPtr) return;

        const int count = std::min(maxCount, offsets::MAX_ENTITIES);
        for (int i = 0; i < count; ++i) {
            const uint32_t entryOffset =
                offsets::LOCAL_INDEX + offsets::ENTITY_SIZE * static_cast<uint32_t>(i + 1);
            uint32_t baseAddress = 0;
            if (!core::ReadMemory(ctx.entityListPtr + entryOffset, baseAddress)) continue;
            ++ctx.slotsRead;
            if (!baseAddress) continue;

            Entity entity = ReadEntity(baseAddress, i);
            if (!entity.valid) continue;
            entity.distance = math_utils::Distance3D(localPlayer.position, entity.position);
            out[i] = entity;
        }
    }
    int ReadClientPlayers(ClientPlayer* out, int capacity, int& localTeam) {
        const auto& ctx = core::Context();
        // Client records used by Evelion on Steam Legacy 8684.
        constexpr uint32_t firstRecord = 0x120461C;
        constexpr uint32_t stride = 0x250;
        constexpr uint32_t positionOffset = 0x184;
        constexpr uint32_t animationOffset = 0x17D;
        constexpr uint32_t modelOffset = 0x12C;
        constexpr uint32_t teamOffset = 0x100DF4;
        struct Position { float x, y, z; };
        struct Model { char name[32]; };

        static uint32_t clientBase = 0;
        static ULONGLONG nextLookup = 0;
        const auto now = GetTickCount64();
        if (!clientBase && now >= nextLookup) {
            clientBase = core::GetModuleBase(ctx.processHandle, "client.dll");
            nextLookup = now + 1000;
        }
        localTeam = 0;
        if (clientBase) core::ReadMemory(clientBase + teamOffset, localTeam);

        int count = 0;
        for (int i = 0; i < offsets::MAX_ENTITIES - 1 && count < capacity; ++i) {
            const uint32_t record = ctx.hwBase + firstRecord + stride * i;
            Position pos{};
            if (!core::ReadMemory(record + positionOffset, pos)) continue;
            const auto [x, y, z] = pos;
            if ((!x && !y && !z) ||
                !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) continue;

            Model model{};
            if (!core::ReadMemory(record + modelOffset, model) || !model.name[0]) continue;
            const auto end = std::find(model.name, model.name + sizeof(model.name), '\0');
            const std::string_view name(model.name, end - model.name);
            const bool ct = name == "urban" || name == "gign" || name == "gsg9" || name == "sas";
            const bool terrorist = name == "terror" || name == "leet" ||
                                   name == "arctic" || name == "guerilla";
            uint32_t animationSample = 0;
            if (!core::ReadMemory(record + animationOffset, animationSample)) continue;
            out[count++] = {x, y, z, ct ? 2 : terrorist ? 1 : 0, i + 1, animationSample};
        }
        return count;
    }

}
