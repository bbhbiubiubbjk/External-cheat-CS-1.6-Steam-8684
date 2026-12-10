#pragma once
#include <windows.h>
#include <cstdint>

namespace types {

    struct Vertex {
        float x, y, z, rhw;
        DWORD color;
    };

    struct VisibleBox {
        float x, y, width, height;
        DWORD color;
        float healthPercent;
    };

    struct EspSettings {
        bool  showHealth = true;
        int   staleTimeoutMs = 500;
        bool  enabled       = true;
        bool  showTeammates = false;
        int   boxColorIndex = 0;
        int   thickness     = 1;
    };

    struct AimbotSettings {
        bool  enabled    = false;
        bool  showFov    = true;
        float fov        = 60.0f;
        float smooth     = 3.0f;
        int   targetPart = 1;
        bool  humanizedAim = false;
        bool  dmMode       = false;
        int   localTargetPriority = 0;
        float headOffset = 4.0f;
        float TargetHeight(int part) const {
            if (part == 0) return 17.0f + headOffset;
            return part == 1 ? 0.0f : -12.0f;
        }
        float deadzoneDegrees = 0.0f;
        bool triggerBot = false;
        int firePart = 1;
        int fireBind = 0;
        int   triggerKey = VK_LBUTTON;
    };

    struct Diagnostics {
        uint32_t entityListPtr = 0;
        int      localIndex    = -1;
        int      localTeam     = 0;
        float    myPos[3]      = {};
        float    myAngles[3]   = {};
        char     aimInfo[256]  = {};
    };
}
