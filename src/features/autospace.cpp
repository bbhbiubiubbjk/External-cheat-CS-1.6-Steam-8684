#include "autospace.h"
#include "../core/game_context.h"

namespace features {

    static AutoSpaceSettings g_cfg;
    static HHOOK g_keyboardHook = nullptr;
    struct RepeatedKey {
        UINT virtualKey;
        bool held = false;
        bool sentDown = false;
        ULONGLONG lastTransition = 0;
    };
    static RepeatedKey g_jump{VK_SPACE};
    static RepeatedKey g_duck{VK_LCONTROL};

    static void SendKey(RepeatedKey& key, bool down) {
        INPUT input{};
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(key.virtualKey, MAPVK_VK_TO_VSC));
        input.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP);
        if (SendInput(1, &input, sizeof(input)) != 1) {
            OutputDebugStringA("Movement: failed to send keyboard input.\n");
            return;
        }
        key.sentDown = down;
    }

    static void UpdateRepeatedKey(RepeatedKey& key, bool enabled, ULONGLONG now, int intervalMs) {
        if (!enabled || !key.held) {
            if (key.sentDown) SendKey(key, false);
            key.lastTransition = 0;
            return;
        }

        if (key.lastTransition && now - key.lastTransition < static_cast<ULONGLONG>(intervalMs)) return;

        // Release the physical press first, then alternate across game frames.
        const bool nextDown = key.lastTransition != 0 && !key.sentDown;
        key.lastTransition = now;
        SendKey(key, nextDown);
    }

    static LRESULT CALLBACK KeyboardHookProc(int code, WPARAM wParam, LPARAM lParam) {
        if (code == HC_ACTION) {
            const auto* key = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
            if ((key->flags & LLKHF_INJECTED) == 0) {
                const bool down = wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN;
                if (down || wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
                    if (key->vkCode == g_jump.virtualKey) g_jump.held = down;
                    if (key->vkCode == g_duck.virtualKey) g_duck.held = down;
                }
            }
        }
        return CallNextHookEx(g_keyboardHook, code, wParam, lParam);
    }

    AutoSpaceSettings& AutoSpaceConfig() { return g_cfg; }

    bool InitializeAutoSpace() {
        g_keyboardHook = SetWindowsHookExW(
            WH_KEYBOARD_LL, KeyboardHookProc, GetModuleHandleW(nullptr), 0);
        return g_keyboardHook != nullptr;
    }

    void ShutdownAutoSpace() {
        if (g_jump.sentDown) SendKey(g_jump, false);
        if (g_duck.sentDown) SendKey(g_duck, false);
        if (g_keyboardHook) {
            UnhookWindowsHookEx(g_keyboardHook);
            g_keyboardHook = nullptr;
        }
    }

    void UpdateAutoSpace(bool menuVisible) {
        const auto& ctx = core::Context();
        const bool active = !menuVisible && ctx.gameWindow &&
                            GetForegroundWindow() == ctx.gameWindow;
        const ULONGLONG now = GetTickCount64();
        UpdateRepeatedKey(g_jump, active && g_cfg.enabled, now, g_cfg.bhopIntervalMs);
        UpdateRepeatedKey(g_duck, active && g_cfg.ddRun, now, g_cfg.ddRunIntervalMs);
    }

}
