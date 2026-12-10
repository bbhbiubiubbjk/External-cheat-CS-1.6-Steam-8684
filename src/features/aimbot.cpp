#include "aimbot.h"
#include "../common/math_utils.h"
#include "../common/offsets.h"
#include "../core/game_context.h"
#include "../core/memory.h"
#include "../overlay/dx9_renderer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <windows.h>

namespace features {

    static types::AimbotSettings g_cfg;
    static AimDiagnostics currentDiagnostics;
    static AimDiagnostics lastTriggeredDiagnostics;
    struct ViewAngles { float pitch, yaw; };

    types::AimbotSettings& AimbotConfig() { return g_cfg; }
    const AimDiagnostics& CurrentAimDiagnostics() { return currentDiagnostics; }
    const AimDiagnostics& LastTriggeredAimDiagnostics() { return lastTriggeredDiagnostics; }

    static void EvaluateClientAim(bool active, AimDiagnostics& diagnostics) {
        const auto& ctx = core::Context();
        int localTeam = 0;
        game::ClientPlayer players[offsets::MAX_ENTITIES]{};
        const int count = game::ReadClientPlayers(players, offsets::MAX_ENTITIES, localTeam);
        diagnostics.validEntities = count;
        diagnostics.status = "Client team unavailable";
        if (localTeam != 1 && localTeam != 2) return;

        struct ViewMatrix { float values[16]; } matrix{};
        diagnostics.status = "View matrix unavailable";
        if (!core::ReadMemory(ctx.hwBase + offsets::VIEW_MATRIX, matrix)) return;

        const int selected = std::clamp(g_cfg.targetPart, 0, 2);
        const float centerX = ctx.screenW * 0.5f;
        const float centerY = ctx.screenH * 0.5f;
        const float radius = centerX * std::tan(std::clamp(g_cfg.fov, 1.0f, 170.0f) *
                                               0.5f * 0.01745329252f);
        float nearest = radius;
        float dx = 0.0f, dy = 0.0f;
        for (int i = 0; i < count; ++i) {
            const auto& player = players[i];
            if (player.team == 0 || (!g_cfg.dmMode && player.team == localTeam)) {
                ++diagnostics.teamRejected;
                continue;
            }
            bool inside = false;
            const int first = g_cfg.humanizedAim ? 0 : selected;
            const int last = g_cfg.humanizedAim ? 2 : selected;
            for (int part = first; part <= last; ++part) {
                float x, y;
                if (!math_utils::WorldToScreen(player.x, player.y, player.z + g_cfg.TargetHeight(part),
                                               matrix.values, ctx.screenW, ctx.screenH, x, y)) continue;
                const float distance = std::hypot(x - centerX, y - centerY);
                if (!(distance <= radius)) continue;
                inside = true;
                if (!(distance < nearest)) continue;
                nearest = distance;
                dx = x - centerX;
                dy = y - centerY;
                diagnostics.targetSlot = player.slot;
            }
            if (!inside) ++diagnostics.fovRejected;
        }

        diagnostics.status = "No eligible client target";
        if (diagnostics.targetSlot < 0) return;
        diagnostics.status = "Client target selected";
        const float deadzone = centerX * std::tan(g_cfg.deadzoneDegrees * 0.01745329252f);
        if (g_cfg.deadzoneDegrees > 0.0f && nearest <= deadzone) {
            diagnostics.status = "Target inside deadzone";
            return;
        }
        if (!active) return;

        const float smoothing = std::max(g_cfg.smooth, 1.0f);
        const float stepLimit = 40.0f * std::clamp(3.0f / std::max(g_cfg.smooth, 0.1f), 1.0f, 30.0f);
        INPUT input{};
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        input.mi.dx = std::lround(std::clamp(dx / smoothing, -stepLimit, stepLimit));
        input.mi.dy = std::lround(std::clamp(dy / smoothing, -stepLimit, stepLimit));
        if (!input.mi.dx && !input.mi.dy) return;
        diagnostics.status = SendInput(1, &input, sizeof(input)) == 1
            ? "Client mouse movement sent" : "Client mouse movement failed";
    }

    static void EvaluateAim(const game::LocalPlayer& localPlayer, const game::Entity* entities,
                            int count, bool canWrite, AimDiagnostics& diagnostics) {
        const auto& ctx = core::Context();
        if (!localPlayer.valid || !entities || count <= 0) {
            diagnostics.status = "Local player unavailable";
            return;
        }

        ViewAngles currentAngles{};
        if (!core::ReadMemory(ctx.hwBase + offsets::VIEW_ANGLES, currentAngles)) {
            diagnostics.status = "View-angle read failed";
            return;
        }
        if (!std::isfinite(currentAngles.pitch) || !std::isfinite(currentAngles.yaw)) {
            diagnostics.status = "Invalid view angles";
            return;
        }

        const float eye[3] = {localPlayer.position[0], localPlayer.position[1],
                              localPlayer.position[2] + 17.0f};
        const int selectedPart = std::clamp(g_cfg.targetPart, 0, 2);
        const int entityCount = std::min(count, offsets::MAX_ENTITIES);
        
        float bestScore = (std::numeric_limits<float>::max)();
        ViewAngles aimDelta{};
        bool found = false;

        for (int i = 0; i < entityCount; ++i) {
            const auto& entity = entities[i];
            if (!entity.valid) continue;
            ++diagnostics.validEntities;
            if (!g_cfg.dmMode && entity.team == localPlayer.team) {
                ++diagnostics.teamRejected;
                continue;
            }
            if (entity.health <= 1.0f) {
                ++diagnostics.healthRejected;
                continue;
            }

            ViewAngles closestPart{};
            float closestAngle = g_cfg.fov * 0.5f;
            bool partFound = false;
            const int firstPart = g_cfg.humanizedAim ? 0 : selectedPart;
            const int lastPart = g_cfg.humanizedAim ? 2 : selectedPart;
            for (int part = firstPart; part <= lastPart; ++part) {
                const float point[3] = {entity.position[0], entity.position[1],
                                        entity.position[2] + g_cfg.TargetHeight(part)};
                float targetAngles[3]{};
                math_utils::CalcAngle(eye, point, targetAngles);
                const float pitch = std::clamp(targetAngles[0], -89.0f, 89.0f) - currentAngles.pitch;
                const float yaw = std::remainder(targetAngles[1] - currentAngles.yaw, 360.0f);
                const float angle = std::hypot(pitch, yaw);
                if (!(angle <= closestAngle)) continue;
                closestAngle = angle;
                closestPart = {pitch, yaw};
                partFound = true;
            }
            if (!partFound) {
                ++diagnostics.fovRejected;
                continue;
            }
            const float score = g_cfg.localTargetPriority == 1 ? closestAngle : entity.distance;
            if (!(score < bestScore)) continue;
            bestScore = score;
            aimDelta = closestPart;
            found = true;
            diagnostics.targetSlot = i + 1;
        }
        
        if (!found || !canWrite) {
            diagnostics.status = found ? "Write not attempted" : "No eligible target";
            return;
        }
        if (g_cfg.deadzoneDegrees > 0.0f &&
            std::hypot(aimDelta.pitch, aimDelta.yaw) <= g_cfg.deadzoneDegrees) {
            diagnostics.status = "Target inside deadzone";
            return;
        }

        const float smoothing = std::max(g_cfg.smooth, 1.0f);
        ViewAngles nextAngles{
            currentAngles.pitch + aimDelta.pitch / smoothing,
            currentAngles.yaw + aimDelta.yaw / smoothing
        };
        nextAngles.pitch = std::clamp(nextAngles.pitch, -89.0f, 89.0f);
        nextAngles.yaw = std::remainder(nextAngles.yaw, 360.0f);

        static bool writeFailed = false;
        const bool written = core::WriteMemory(ctx.hwBase + offsets::VIEW_ANGLES, nextAngles);
        diagnostics.status = written ? "Angle write succeeded" : "Angle write failed";
        if (!written && !writeFailed) {
            OutputDebugStringA("Aimbot: failed to write view angles.\n");
        }
        writeFailed = !written;
    }

    static void UpdateTriggerBot() {
        constexpr int keys[] = {VK_LMENU, VK_XBUTTON1, VK_XBUTTON2};
        if (!(GetAsyncKeyState(keys[std::clamp(g_cfg.fireBind, 0, 2)]) & 0x8000) ||
            (GetAsyncKeyState(VK_LBUTTON) & 0x8000)) return;
        static ULONGLONG nextShot = 0;
        const auto now = GetTickCount64();
        if (now < nextShot) return;
        const auto& ctx = core::Context();
        struct Matrix { float v[16]; } matrix{};
        if (!core::ReadMemory(ctx.hwBase + offsets::VIEW_MATRIX, matrix)) return;
        game::ClientPlayer players[offsets::MAX_ENTITIES]{};
        int team = 0;
        const int count = game::ReadClientPlayers(players, offsets::MAX_ENTITIES, team);
        if (team != 1 && team != 2) return;
        for (int i = 0; i < count; ++i) {
            const auto& p = players[i];
            if (!p.team || (!g_cfg.dmMode && p.team == team)) continue;
            const float z = p.z + g_cfg.TargetHeight(g_cfg.firePart);
            float x, y, edgeX, edgeY;
            if (!math_utils::WorldToScreen(p.x,p.y,z,matrix.v,ctx.screenW,ctx.screenH,x,y) ||
                !math_utils::WorldToScreen(p.x,p.y,z+3,matrix.v,ctx.screenW,ctx.screenH,edgeX,edgeY)) continue;
            const float radius = std::clamp(std::hypot(edgeX-x,edgeY-y), 0.5f, 24.0f);
            if (!(std::hypot(x-ctx.screenW*0.5f,y-ctx.screenH*0.5f) <= radius)) continue;
            INPUT click[2]{};
            click[0].type = click[1].type = INPUT_MOUSE;
            click[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
            click[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
            if (SendInput(2, click, sizeof(INPUT)) == 1) SendInput(1, click+1, sizeof(INPUT));
            nextShot = now + 120;
            return;
        }
    }

    void UpdateAimbot(const game::LocalPlayer& localPlayer, const game::Entity* entities,
                      int count, bool menuVisible) {
        const auto& ctx = core::Context();
        if (g_cfg.triggerBot && !menuVisible && ctx.gameWindow && GetForegroundWindow() == ctx.gameWindow) UpdateTriggerBot();
        const bool triggerHeld = (GetAsyncKeyState(g_cfg.triggerKey) & 0x8000) != 0;
        const bool canWrite = g_cfg.enabled && !menuVisible && ctx.gameWindow &&
                              GetForegroundWindow() == ctx.gameWindow && triggerHeld;
        currentDiagnostics = {};
        currentDiagnostics.slotsRead = ctx.slotsRead;
        currentDiagnostics.triggerHeld = triggerHeld;
        if (canWrite || menuVisible) {
            if (!localPlayer.valid || !entities || count <= 0 ||
                std::none_of(entities, entities + count, [](const game::Entity& entity) {
                    return entity.valid;
                })) {
                EvaluateClientAim(canWrite, currentDiagnostics);
            } else {
                EvaluateAim(localPlayer, entities, count, canWrite, currentDiagnostics);
            }
        }
        if (canWrite) lastTriggeredDiagnostics = currentDiagnostics;
    }

    void DrawFovCircle() {
        const auto& ctx = core::Context();
        const float fov = std::clamp(g_cfg.fov, 1.0f, 170.0f);
        const float radius = (ctx.screenW * 0.5f) * std::tan(fov * 0.5f * 0.01745329252f);
        overlay::Renderer().DrawCircle(
            ctx.screenW * 0.5f, ctx.screenH * 0.5f, radius,
            D3DCOLOR_ARGB(180, 0, 255, 255));
    }
}
