#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <iostream>
#include "core/process.h"
#include "core/memory.h"
#include "core/game_context.h"
#include "overlay/overlay_window.h"
#include "overlay/dx9_renderer.h"
#include "ui/menu.h"
#include "features/esp.h"
#include "features/aimbot.h"
#include "features/autospace.h"
#include "game/entity.h"
#include "game/local_player.h"
#include "common/offsets.h"

int main() {
    HWND gameHwnd = core::FindGameWindow();
    if (!gameHwnd) { 
        std::cout << "ERROR: Game not found! Make sure CS 1.6 is running.\n"; 
        system("pause"); return 1; 
    }

    DWORD pid = 0;
    GetWindowThreadProcessId(gameHwnd, &pid);
    HANDLE hProcess = core::OpenGameProcess(pid);
    if (!hProcess) { 
        std::cout << "ERROR: Run as admin!\n"; 
        system("pause"); return 1; 
    }
    core::SetHandle(hProcess);

    uint32_t hwBase = core::GetModuleBase(hProcess, "hw.dll");
    if (!hwBase) { 
        std::cout << "ERROR: hw.dll not found!\n"; 
        system("pause"); return 1; 
    }

    auto& ctx = core::Context();
    ctx.processHandle = hProcess;
    ctx.gameWindow    = gameHwnd;
    ctx.hwBase        = hwBase;

    RECT gameRect;
    GetClientRect(gameHwnd, &gameRect);
    ctx.screenW = gameRect.right;
    ctx.screenH = gameRect.bottom;

    if (!overlay::Window().Create(gameHwnd)) {
        std::cout << "ERROR: Failed to create overlay window!\n";
        system("pause"); return 1;
    }
    
    if (!overlay::Renderer().Init(overlay::Window().Handle(), ctx.screenW, ctx.screenH)) {
        std::cout << "ERROR: Failed to init D3D9!\n";
        system("pause"); return 1;
    }
    
    ui::InitImGui(overlay::Window().Handle(), overlay::Renderer().Device());
    if (!features::InitializeAutoSpace()) {
        std::cerr << "WARNING: Auto-space keyboard hook failed (error "
                  << GetLastError() << ").\n";
    }

    MSG msg = {};
    game::Entity entities[offsets::MAX_ENTITIES]{};
    while (msg.message != WM_QUIT) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (msg.message == WM_QUIT) break;
        
        ui::HandleHotkeys();
        features::UpdateAutoSpace(ui::IsVisible());
        overlay::Window().UpdatePosition(gameHwnd);

        const game::LocalPlayer localPlayer = game::ReadLocalPlayer();
        game::ReadAllEntities(entities, offsets::MAX_ENTITIES, localPlayer);
        features::UpdateEsp(localPlayer, entities, offsets::MAX_ENTITIES);
        features::UpdateAimbot(localPlayer, entities, offsets::MAX_ENTITIES, ui::IsVisible());

        overlay::Renderer().BeginFrame();
        
        features::DrawEsp();
        if (features::AimbotConfig().enabled && features::AimbotConfig().showFov)
            features::DrawFovCircle();

        ui::BeginImGuiFrame();
        ui::DrawMenu();
        ui::EndImGuiFrame();
        
        overlay::Renderer().EndFrame();
        Sleep(10);
    }

    features::ShutdownAutoSpace();
    ui::ShutdownImGui();
    overlay::Renderer().Shutdown();
    overlay::Window().Destroy();
    CloseHandle(hProcess);
    return 0;
}
