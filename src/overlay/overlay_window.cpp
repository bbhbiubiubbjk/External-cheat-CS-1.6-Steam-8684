#include "overlay_window.h"
#include <dwmapi.h>
#include "../imgui-master/imgui.h"
#include "../imgui-master/backends/imgui_impl_win32.h"

// Добавляем библиотеку линковки прямо здесь (для g++ это просто игнорируется, так как мы линкуем в батнике)
#pragma comment(lib, "dwmapi.lib")

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace overlay {

    static OverlayWindow g_window;
    OverlayWindow& Window() { return g_window; }

    LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam)) return true;
        if (uMsg == WM_DESTROY) { PostQuitMessage(0); return 0; }
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    bool OverlayWindow::Create(HWND gameWindow) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = "CS16Overlay";
        RegisterClassA(&wc);

        RECT rect;
        GetClientRect(gameWindow, &rect);
        POINT pt = { 0, 0 };
        ClientToScreen(gameWindow, &pt);

        m_hwnd = CreateWindowExA(
            WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
            "CS16Overlay", "Overlay", WS_POPUP,
            pt.x, pt.y, rect.right, rect.bottom,
            NULL, NULL, wc.hInstance, NULL);

        if (!m_hwnd) return false;

        SetLayeredWindowAttributes(m_hwnd, RGB(0, 0, 0), 255, LWA_ALPHA);
        MARGINS margins = { -1, -1, -1, -1 };
        DwmExtendFrameIntoClientArea(m_hwnd, &margins);
        ShowWindow(m_hwnd, SW_SHOW);
        return true;
    }

    void OverlayWindow::Destroy() {
        if (m_hwnd) DestroyWindow(m_hwnd);
    }

    void OverlayWindow::UpdatePosition(HWND gameWindow) {
        RECT rect;
        if (GetClientRect(gameWindow, &rect)) {
            POINT pt = { 0, 0 };
            ClientToScreen(gameWindow, &pt);
            SetWindowPos(m_hwnd, HWND_TOPMOST, pt.x, pt.y, rect.right, rect.bottom, SWP_NOACTIVATE);
        }
    }

    void OverlayWindow::SetInteractive(bool interactive) {
        LONG_PTR style = WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW;
        if (!interactive) {
            style |= WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
        }
        SetWindowLongPtr(m_hwnd, GWL_EXSTYLE, style);
        
        // Применяем изменения стиля
        SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);
        
        if (interactive) {
            SetForegroundWindow(m_hwnd);
            SetFocus(m_hwnd);
        }
    }
}