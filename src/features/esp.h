#pragma once
#include <vector>
#include "../common/types.h"
#include "../game/entity.h"
#include "../game/local_player.h"

namespace features {
    types::EspSettings& EspConfig();
    void UpdateEsp(const game::LocalPlayer& localPlayer, const game::Entity* entities, int count);
    void DrawEsp();
    const std::vector<types::VisibleBox>& GetVisibleBoxes();
}
