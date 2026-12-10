#pragma once
#include <windows.h>

namespace ui {

    struct MenuState { bool visible = false; };
    MenuState& State();

    void InitImGui(HWND overlayHwnd, void* d3dDevice);
    void ShutdownImGui();
    void BeginImGuiFrame();
    void EndImGuiFrame();
    void DrawMenu();
    void HandleHotkeys();
    bool IsVisible();
}
