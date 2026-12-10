#pragma once
#include <windows.h>
#include <d3d9.h>

namespace overlay {

    class Dx9Renderer {
    public:
        bool Init(HWND overlayWindow, int width, int height);
        void Shutdown();

        void BeginFrame();
        void EndFrame();

        void DrawLine(float x1, float y1, float x2, float y2, DWORD color);
        void DrawBox(float x, float y, float w, float h, DWORD color, int thickness);
        void DrawCircle(float cx, float cy, float radius, DWORD color, int segments = 64);
        void DrawFilledRect(float x, float y, float w, float h, DWORD color);

        IDirect3DDevice9* Device() const { return m_device; }

    private:
        IDirect3D9*       m_d3d    = nullptr;
        IDirect3DDevice9* m_device = nullptr;
        D3DPRESENT_PARAMETERS m_pp = {};
    };

    Dx9Renderer& Renderer();
}
