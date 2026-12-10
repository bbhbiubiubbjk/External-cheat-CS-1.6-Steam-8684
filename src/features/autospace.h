#pragma once

namespace features {

    struct AutoSpaceSettings {
        bool enabled = false;
        bool ddRun = false;
        int bhopIntervalMs = 25;
        int ddRunIntervalMs = 25;
    };

    AutoSpaceSettings& AutoSpaceConfig();
    bool InitializeAutoSpace();
    void ShutdownAutoSpace();
    void UpdateAutoSpace(bool menuVisible);

}
