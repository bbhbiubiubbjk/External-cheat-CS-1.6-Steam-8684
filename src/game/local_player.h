#pragma once

namespace game {

    struct LocalPlayer {
        int   index         = -1;
        int   team          = 0;
        float health        = 0.0f;
        float position[3]   = {};
        float viewAngles[3] = {};
        bool  valid         = false;
    };

    LocalPlayer ReadLocalPlayer();
}
