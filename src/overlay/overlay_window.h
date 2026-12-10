#pragma once
#include <windows.h>

namespace overlay {

    class OverlayWindow {
    public:
        bool Create(HWND gameWindow);
        void Destroy();
        void UpdatePosition(HWND gameWindow);
        void SetInteractive(bool interactive);
        HWND Handle() const { return m_hwnd; }

    private:
        HWND m_hwnd = nullptr;
    };

    OverlayWindow& Window();
}
