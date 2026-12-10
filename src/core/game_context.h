#pragma once
#include <windows.h>
#include <cstdint>

namespace core {

    struct GameContext {
        HANDLE   processHandle = NULL;
        HWND     gameWindow    = NULL;
        uint32_t hwBase        = 0;
        int      screenW       = 1920;
        int      screenH       = 1080;

        uint32_t entityListPtr = 0;
        int      slotsRead = 0;
        int      localIndex    = -1;
        int      localTeam     = 0;
        bool     localPlayerValid = false;
        const char* localPlayerStatus = "Waiting for a frame";
        float    myPos[3]      = {};
        float    myAngles[3]   = {};
    };

    GameContext& Context();
}
