#include <filesystem>
#include <fstream>
#include <type_traits>
#include <cmath>
#include <cfloat>
#include "menu.h"
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include "../features/esp.h"
#include "../features/aimbot.h"
#include "../features/autospace.h"
#include "../overlay/overlay_window.h"
#include "../core/game_context.h"

namespace ui {

    static MenuState g_state;
    static bool capturingAimKey = false;
    MenuState& State() { return g_state; }
    bool IsVisible() { return g_state.visible; }

    static void ApplyMenuTheme() {
        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowPadding = ImVec2(14, 14);
        style.FramePadding = ImVec2(10, 6);
        style.ItemSpacing = ImVec2(10, 8);
        style.ItemInnerSpacing = ImVec2(8, 6);
        style.WindowRounding = 9.0f;
        style.FrameRounding = 6.0f;
        style.PopupRounding = 8.0f;
        style.ChildRounding = 7.0f;
        style.GrabRounding = 4.0f;
        style.ScrollbarRounding = 8.0f;
        style.ScrollbarSize = 10.0f;
        style.WindowBorderSize = 1.0f;
        style.PopupBorderSize = 1.0f;

        const ImVec4 background(0.055f, 0.065f, 0.090f, 1.0f);
        const ImVec4 surface(0.102f, 0.120f, 0.165f, 1.0f);
        const ImVec4 border(0.190f, 0.218f, 0.283f, 1.0f);
        const ImVec4 hover(0.170f, 0.220f, 0.320f, 1.0f);
        const ImVec4 selected(0.220f, 0.295f, 0.455f, 1.0f);
        const ImVec4 accent(0.480f, 0.720f, 1.000f, 1.0f);
        ImVec4* colors = style.Colors;
        colors[ImGuiCol_Text] = ImVec4(0.930f, 0.950f, 0.990f, 1.0f);
        colors[ImGuiCol_TextDisabled] = ImVec4(0.570f, 0.640f, 0.740f, 1.0f);
        colors[ImGuiCol_WindowBg] = background;
        colors[ImGuiCol_ChildBg] = ImVec4(0.078f, 0.091f, 0.124f, 1.0f);
        colors[ImGuiCol_PopupBg] = background;
        colors[ImGuiCol_TitleBg] = surface;
        colors[ImGuiCol_TitleBgActive] = surface;
        colors[ImGuiCol_Border] = border;
        colors[ImGuiCol_Separator] = border;
        colors[ImGuiCol_FrameBg] = surface;
        colors[ImGuiCol_FrameBgHovered] = hover;
        colors[ImGuiCol_FrameBgActive] = selected;
        colors[ImGuiCol_Button] = surface;
        colors[ImGuiCol_ButtonHovered] = hover;
        colors[ImGuiCol_ButtonActive] = selected;
        colors[ImGuiCol_Header] = selected;
        colors[ImGuiCol_HeaderHovered] = hover;
        colors[ImGuiCol_HeaderActive] = selected;
        colors[ImGuiCol_CheckMark] = accent;
        colors[ImGuiCol_SliderGrab] = accent;
        colors[ImGuiCol_SliderGrabActive] = ImVec4(0.68f, 0.83f, 1.0f, 1.0f);
    }

    void InitImGui(HWND overlayHwnd, void* d3dDevice) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ApplyMenuTheme();
        ImGui_ImplWin32_Init(overlayHwnd);
        ImGui_ImplDX9_Init((IDirect3DDevice9*)d3dDevice);
    }

    void ShutdownImGui() {
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }

    void BeginImGuiFrame() {
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
    }

    void EndImGuiFrame() {
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    }

    void HandleHotkeys() {
        static bool lastState = false;
        bool currState = (GetAsyncKeyState(VK_DELETE) & 0x8000) != 0;
        
        if (currState && !lastState) {
            g_state.visible = !g_state.visible;
            capturingAimKey = false;
            
            if (g_state.visible) {
                overlay::Window().SetInteractive(true);
            } else {
                overlay::Window().SetInteractive(false);
                SetForegroundWindow(core::Context().gameWindow);
            }
        }
        lastState = currState;
    }

    static void DrawAimKeyBinding(int& key) {
        static bool wasDown[256]{};
        if (capturingAimKey) {
            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
                capturingAimKey = false;
            } else {
                for (int candidate = 1; candidate < 256; ++candidate) {
                    if (candidate == VK_DELETE || candidate == VK_ESCAPE ||
                        candidate == VK_SHIFT || candidate == VK_CONTROL || candidate == VK_MENU) continue;
                    const bool down = (GetAsyncKeyState(candidate) & 0x8000) != 0;
                    const bool pressed = down && !wasDown[candidate];
                    wasDown[candidate] = down;
                    if (!pressed) continue;
                    key = candidate;
                    capturingAimKey = false;
                    break;
                }
            }
        }
        char name[64]{};
        switch (key) {
            case VK_LBUTTON: ImGui::TextUnformatted("Activation Key: Left Mouse"); break;
            case VK_RBUTTON: ImGui::TextUnformatted("Activation Key: Right Mouse"); break;
            case VK_MBUTTON: ImGui::TextUnformatted("Activation Key: Middle Mouse"); break;
            case VK_XBUTTON1: ImGui::TextUnformatted("Activation Key: Mouse 4"); break;
            case VK_XBUTTON2: ImGui::TextUnformatted("Activation Key: Mouse 5"); break;
            default: {
                const UINT scan = MapVirtualKeyW(key, MAPVK_VK_TO_VSC_EX);
                const LONG keyData = static_cast<LONG>((scan & 0xff) << 16) |
                                     ((scan & 0xff00) ? (1L << 24) : 0);
                if (GetKeyNameTextA(keyData, name, sizeof(name))) ImGui::Text("Activation Key: %s", name);
                else ImGui::Text("Activation Key: VK 0x%02X", key);
                break;
            }
        }
        if (capturingAimKey) {
            ImGui::TextUnformatted("Press a key or mouse button (Esc cancels)");
        } else if (ImGui::Button("Change Activation Key")) {
            for (int candidate = 1; candidate < 256; ++candidate) {
                wasDown[candidate] = (GetAsyncKeyState(candidate) & 0x8000) != 0;
            }
            capturingAimKey = true;
        }
    }

    static void DrawAimDiagnostics(const char* label, const features::AimDiagnostics& frame) {
        ImGui::TextUnformatted(label);
        ImGui::Text("Slots read: %d | Valid entities: %d", frame.slotsRead, frame.validEntities);
        ImGui::Text("Rejected by team: %d | Health: %d | FOV: %d",
                    frame.teamRejected, frame.healthRejected, frame.fovRejected);
        if (frame.targetSlot >= 0) ImGui::Text("Target slot: %d", frame.targetSlot);
        else ImGui::TextUnformatted("Target slot: none");
        ImGui::Text("Activation key held: %s", frame.triggerHeld ? "yes" : "no");
        ImGui::TextUnformatted(frame.status);
    }


    static bool TransferConfig(const char* path, bool save) {
        auto a = features::AimbotConfig();
        auto e = features::EspConfig();
        auto m = features::AutoSpaceConfig();
        std::fstream file(std::filesystem::u8path(path), save ? std::ios::out : std::ios::in);
        if (!file) return false;
        auto field = [&](const char* name, auto& value, double low, double high) {
            if (save) return bool(file << name << ' ' << +value << '\n');
            std::string label;
            double number;
            if (!(file >> label >> number) || label != name || !(number >= low && number <= high)) return false;
            using Value = std::decay_t<decltype(value)>;
            if constexpr (std::is_integral_v<Value>) if (std::trunc(number) != number) return false;
            value = static_cast<Value>(number);
            return true;
        };
        if (!field("a.enabled", a.enabled, 0, 1)) return false;
        if (!field("a.showFov", a.showFov, 0, 1)) return false;
        if (!field("a.humanizedAim", a.humanizedAim, 0, 1)) return false;
        if (!field("a.dmMode", a.dmMode, 0, 1)) return false;
        if (!field("a.triggerBot", a.triggerBot, 0, 1)) return false;
        if (!field("a.fov", a.fov, 5, 180)) return false;
        if (!field("a.smooth", a.smooth, 0, 10)) return false;
        if (!field("a.targetPart", a.targetPart, 0, 2)) return false;
        if (!field("a.fireBind", a.fireBind, 0, 2)) return false;
        if (!field("a.firePart", a.firePart, 0, 2)) return false;
        if (!field("a.localTargetPriority", a.localTargetPriority, 0, 1)) return false;
        if (!field("a.deadzoneDegrees", a.deadzoneDegrees, 0, 3)) return false;
        if (!field("a.triggerKey", a.triggerKey, 1, 254)) return false;
        if (!field("e.enabled", e.enabled, 0, 1)) return false;
        if (!field("e.showHealth", e.showHealth, 0, 1)) return false;
        if (!field("e.showTeammates", e.showTeammates, 0, 1)) return false;
        if (!field("e.staleTimeoutMs", e.staleTimeoutMs, 0, 2000)) return false;
        if (!field("e.boxColorIndex", e.boxColorIndex, 0, 2)) return false;
        if (!field("e.thickness", e.thickness, 1, 5)) return false;
        if (!field("m.enabled", m.enabled, 0, 1)) return false;
        if (!field("m.ddRun", m.ddRun, 0, 1)) return false;
        if (!field("m.bhopIntervalMs", m.bhopIntervalMs, 20, 100)) return false;
        if (!field("m.ddRunIntervalMs", m.ddRunIntervalMs, 20, 100)) return false;
        if (save || (file >> std::ws).peek() != std::char_traits<char>::eof()) {
            if (!field("a.headOffset", a.headOffset, -8, 16)) return false;
        } else {
            a.headOffset = 0.0f; // Older profiles used the original fixed height.
        }
        if (save) { file.close(); return !file.fail(); }
        features::AimbotConfig() = a;
        features::EspConfig() = e;
        features::AutoSpaceConfig() = m;
        return true;
    }

    void DrawMenu() {
        if (!g_state.visible) return;
        
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        const ImVec2 available = viewport->WorkSize;
        ImGui::SetNextWindowSize(ImVec2(
            available.x < 740.0f ? available.x : 740.0f,
            available.y < 550.0f ? available.y : 550.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSizeConstraints(ImVec2(460.0f, 300.0f), ImVec2(FLT_MAX, FLT_MAX));
        if (ImGui::Begin("CS 1.6 External", &g_state.visible, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar)) {
            static const char* const sections[] = {"ESP", "Aimbot", "Movement", "Diagnostics", "Config"};
            static int section = 0;
            const float sidebarWidth = 136.0f;
            if (ImGui::BeginChild("Navigation", ImVec2(sidebarWidth, 0),
                                  ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                ImGui::TextDisabled("SETTINGS");
                ImGui::Separator();
                for (int index = 0; index < IM_ARRAYSIZE(sections); ++index) {
                    if (ImGui::Selectable(sections[index], section == index, 0,
                                          ImVec2(0, ImGui::GetFrameHeight()))) {
                        section = index;
                    }
                }
            }
            ImGui::EndChild();
            ImGui::SameLine();

            if (ImGui::BeginChild("Content", ImVec2(0, 0),
                                  ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "%s", sections[section]);
                ImGui::Separator();
                const float footerHeight = ImGui::GetTextLineHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
                if (ImGui::BeginChild(sections[section], ImVec2(0, -footerHeight))) {
                    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.40f);
                    if (section == 0) {
                        auto& esp = features::EspConfig();
                        ImGui::Checkbox("ESP Enabled", &esp.enabled);
                        ImGui::Checkbox("Show Teammates", &esp.showTeammates);
                        ImGui::Combo("Box Color", &esp.boxColorIndex, "Green\0Red\0Blue\0");
                        ImGui::SliderInt("Thickness", &esp.thickness, 1, 5);
                        ImGui::Checkbox("Health Bar", &esp.showHealth);
                        if (esp.showHealth) ImGui::TextDisabled("Shown when player HP is available.");
                        ImGui::SliderInt("Stale Box Timeout", &esp.staleTimeoutMs, 0, 2000, "%d ms");
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Client records only. 0 disables the timeout.");
                    } else if (section == 1) {
                        auto& aim = features::AimbotConfig();
                        ImGui::Checkbox("Aimbot Enabled", &aim.enabled);
                        ImGui::Checkbox("DM Mode (include teammates)", &aim.dmMode);
                        ImGui::Checkbox("Humanized Aim (closest body part)", &aim.humanizedAim);
                        if (!aim.humanizedAim) {
                            ImGui::Combo("Target area", &aim.targetPart, "Head\0Chest\0Pelvis\0");
                        }
                        ImGui::Checkbox("Show FOV Circle", &aim.showFov);
                        ImGui::SliderFloat("FOV (deg)", &aim.fov, 5.0f, 180.0f, "%.0f");
                        ImGui::SliderFloat("Smooth", &aim.smooth, 0.0f, 10.0f, "%.1f");
                        ImGui::SliderFloat("Head height offset", &aim.headOffset, -8.0f, 16.0f, "%.1f");
                        ImGui::SliderFloat("Deadzone (deg)", &aim.deadzoneDegrees, 0.0f, 3.0f, "%.2f");
                        ImGui::Combo("Local target priority", &aim.localTargetPriority,
                                     "Nearest player\0Closest to crosshair\0");
                        DrawAimKeyBinding(aim.triggerKey);
                        ImGui::Separator();
                        ImGui::Checkbox("Trigger Bot", &aim.triggerBot);
                        ImGui::Combo("Fire on", &aim.firePart, "Head\0Chest\0Pelvis\0");
                        ImGui::Combo("Trigger Bot Activation Key", &aim.fireBind, "Left Alt\0Mouse 4\0Mouse 5\0");
                    } else if (section == 2) {
                        auto& movement = features::AutoSpaceConfig();
                        ImGui::Checkbox("Auto Bhop", &movement.enabled);
                        ImGui::Text("Hold SPACE to repeat jump.");
                        if (movement.enabled) {
                            ImGui::SliderInt("Bhop key interval", &movement.bhopIntervalMs, 20, 100, "%d ms");
                        }
                        ImGui::Checkbox("DDRun", &movement.ddRun);
                        ImGui::Text("Hold Left Ctrl to repeat duck.");
                        if (movement.ddRun) {
                            ImGui::SliderInt("DDRun key interval", &movement.ddRunIntervalMs, 20, 100, "%d ms");
                        }
                    } else if (section == 3) {
                        const auto& ctx = core::Context();
                        ImGui::Text("entityListPtr: 0x%08X", ctx.entityListPtr);
                        ImGui::Text("localTeam: %d", ctx.localTeam);
                        ImGui::Text("MyPos: (%.1f, %.1f, %.1f)",
                                    ctx.myPos[0], ctx.myPos[1], ctx.myPos[2]);
                        ImGui::Text("MyAng: (P=%.1f, Y=%.1f)", ctx.myAngles[0], ctx.myAngles[1]);
                        ImGui::TextColored(ctx.localPlayerValid ? ImVec4(0, 1, 0, 1) :
                                           ImVec4(1, 0, 0, 1),
                                           "Local player: %s", ctx.localPlayerStatus);
                        ImGui::Separator();
                        DrawAimDiagnostics("Current frame", features::CurrentAimDiagnostics());
                        ImGui::Separator();
                        DrawAimDiagnostics("Last attempt with menu closed",
                                           features::LastTriggeredAimDiagnostics());
                    } else if (section == 4) {
                        static char path[512] = "settings.cfg";
                        static const char* status = "";
                        ImGui::InputText("Config file", path, sizeof(path));
                        if (ImGui::Button("Save")) status = TransferConfig(path, true) ? "Saved" : "Save failed";
                        ImGui::SameLine();
                        if (ImGui::Button("Load")) status = TransferConfig(path, false) ? "Loaded" : "Invalid or missing config";
                        ImGui::TextUnformatted(status);
                    }
                    ImGui::PopItemWidth();
                }
                ImGui::EndChild();
                ImGui::Separator();
                ImGui::TextDisabled("Delete  /  Toggle menu");
            }
            ImGui::EndChild();
        }

        ImGui::End();
        if (!g_state.visible) {
            capturingAimKey = false;
            overlay::Window().SetInteractive(false);
            SetForegroundWindow(core::Context().gameWindow);
        }
    }
}
