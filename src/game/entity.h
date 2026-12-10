#pragma once
#include <cstdint>
#include "local_player.h"

namespace game {

    struct Entity {
        uint32_t address     = 0;
        int      index       = -1;
        float    health      = 0.0f;
        int      team        = 0;
        float    position[3] = {};
        float    distance    = 0.0f;
        bool     valid       = false;
    };

    Entity ReadEntity(uint32_t baseAddress, int index);
    struct ClientPlayer {
        float x, y, z;
        int team, slot;
        uint32_t animationSample;
    };
    int ReadClientPlayers(ClientPlayer* out, int capacity, int& localTeam);
    void   ReadAllEntities(Entity* out, int maxCount, const LocalPlayer& localPlayer);
}
