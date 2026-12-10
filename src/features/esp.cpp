#include "esp.h"
#include "aimbot.h"
#include "../common/math_utils.h"
#include "../common/offsets.h"
#include "../core/game_context.h"
#include "../core/memory.h"
#include "../overlay/dx9_renderer.h"
#include <algorithm>
#include <cmath>

namespace features {

    static types::EspSettings g_cfg;
    static std::vector<types::VisibleBox> g_boxes;

    types::EspSettings& EspConfig() { return g_cfg; }

    static void ReadClientBoxes(const float* matrix) {
        const auto& ctx = core::Context();
        struct SlotActivity {
            game::ClientPlayer sample{};
            ULONGLONG updatedAt = 0;
        };
        static SlotActivity activity[offsets::MAX_ENTITIES]{};
        bool seen[offsets::MAX_ENTITIES]{};
        const auto now = GetTickCount64();
        const auto staleAfterMs = static_cast<ULONGLONG>(g_cfg.staleTimeoutMs);
        int localTeam = 0;
        game::ClientPlayer players[offsets::MAX_ENTITIES]{};
        const int count = game::ReadClientPlayers(players, offsets::MAX_ENTITIES, localTeam);
        for (int i = 0; i < count; ++i) {
            const auto& player = players[i];
            const auto& [x, y, z, team, slot, animation] = player;
            auto& previous = activity[slot];
            seen[slot] = true;
            // Stale records can retain the final position and animation of a corpse.
            if (!previous.updatedAt || animation != previous.sample.animationSample ||
                x != previous.sample.x || y != previous.sample.y || z != previous.sample.z) {
                previous = {player, now};
            }
            if (staleAfterMs && now - previous.updatedAt >= staleAfterMs) continue;
            const bool teammate = localTeam != 0 && team == localTeam;
            if (teammate && !g_cfg.showTeammates) continue;

            float topX, topY, bottomX, bottomY;
            if (!math_utils::WorldToScreen(x, y, z + AimbotConfig().TargetHeight(0) + 3.0f, matrix, ctx.screenW, ctx.screenH, topX, topY) ||
                !math_utils::WorldToScreen(x, y, z - 18.0f, matrix, ctx.screenW, ctx.screenH, bottomX, bottomY)) {
                continue;
            }
            const float height = bottomY - topY;
            if (!(height >= 2.0f && height <= ctx.screenH * 2.0f)) continue;
            const float width = height * 0.5f;
            DWORD color = D3DCOLOR_ARGB(255, 0, 255, 0);
            if (!teammate && g_cfg.boxColorIndex == 1) color = D3DCOLOR_ARGB(255, 255, 0, 0);
            if (!teammate && g_cfg.boxColorIndex == 2) color = D3DCOLOR_ARGB(255, 0, 128, 255);
            g_boxes.push_back({(topX + bottomX - width) * 0.5f, topY, width, height, color, 0.0f});
        }
        for (int slot = 1; slot < offsets::MAX_ENTITIES; ++slot) {
            if (!seen[slot]) activity[slot] = {};
        }
    }

    void UpdateEsp(const game::LocalPlayer& localPlayer, const game::Entity* entities, int count) {
        g_boxes.clear();
        if (!g_cfg.enabled) return;

        const auto& ctx = core::Context();
        struct ViewMatrix { float values[16]; } matrix{};
        static bool matrixReadFailed = false;
        if (!core::ReadMemory(ctx.hwBase + offsets::VIEW_MATRIX, matrix)) {
            if (!matrixReadFailed) {
                OutputDebugStringA("ESP: failed to read view matrix.\n");
            }
            matrixReadFailed = true;
            return;
        }
        matrixReadFailed = false;

        const int entityCount = std::min(count, offsets::MAX_ENTITIES);
        if (!localPlayer.valid || !entities || entityCount <= 0 ||
            std::none_of(entities, entities + entityCount, [](const game::Entity& entity) {
                return entity.valid;
            })) {
            ReadClientBoxes(matrix.values);
            return;
        }
        for (int i = 0; i < entityCount; ++i) {
            const auto& entity = entities[i];
            if (!entity.valid || entity.health <= 0.0f || entity.distance <= 1.0f) continue;
            if (!g_cfg.showTeammates && entity.team == localPlayer.team) continue;

            float screenX = 0.0f;
            float screenY = 0.0f;
            if (!math_utils::WorldToScreen(
                    entity.position[0], entity.position[1], entity.position[2],
                    matrix.values, ctx.screenW, ctx.screenH, screenX, screenY)) {
                continue;
            }

            const float scale = 500.0f / entity.distance;
            const float width = 40.0f * scale;
            const float height = 80.0f * scale;
            if (!std::isfinite(width) || !std::isfinite(height) ||
                width <= 0.0f || height <= 0.0f || width > ctx.screenW * 2.0f ||
                height > ctx.screenH * 2.0f) {
                continue;
            }

            DWORD color = D3DCOLOR_ARGB(255, 0, 255, 0);
            if (entity.team != localPlayer.team) {
                switch (g_cfg.boxColorIndex) {
                case 1: color = D3DCOLOR_ARGB(255, 255, 0, 0); break;
                case 2: color = D3DCOLOR_ARGB(255, 0, 128, 255); break;
                default: color = D3DCOLOR_ARGB(255, 0, 255, 0); break;
                }
            }

            types::VisibleBox box{};
            box.x = screenX - width * 0.5f;
            box.y = screenY - height / 3.0f;
            box.width = width;
            box.height = height;
            box.color = color;
            box.healthPercent = std::clamp(entity.health / 100.0f, 0.0f, 1.0f);
            g_boxes.push_back(box);
        }
    }

    void DrawEsp() {
        auto& renderer = overlay::Renderer();
        for (const auto& box : g_boxes) {
            renderer.DrawBox(box.x, box.y, box.width, box.height, box.color, g_cfg.thickness);
            if (!g_cfg.showHealth || box.healthPercent <= 0.0f) continue;
            const float barHeight = box.height * box.healthPercent;
            renderer.DrawFilledRect(
                box.x - 6.0f, box.y, 4.0f, box.height, D3DCOLOR_ARGB(220, 32, 32, 32));
            renderer.DrawFilledRect(
                box.x - 6.0f, box.y + box.height - barHeight, 4.0f, barHeight,
                D3DCOLOR_ARGB(255, 0, 255, 0));
        }
    }

    const std::vector<types::VisibleBox>& GetVisibleBoxes() {
        return g_boxes;
    }
}
