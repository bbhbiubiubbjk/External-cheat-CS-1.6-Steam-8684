#include "dx9_renderer.h"
#include "../common/types.h"
#include <vector>
#include <cmath>

namespace overlay {

    static Dx9Renderer g_renderer;
    Dx9Renderer& Renderer() { return g_renderer; }

    #define D3DFVF_CUSTOMVERTEX (D3DFVF_XYZRHW | D3DFVF_DIFFUSE)

    bool Dx9Renderer::Init(HWND overlayWindow, int width, int height) {
        m_d3d = Direct3DCreate9(D3D_SDK_VERSION);
        if (!m_d3d) return false;

        ZeroMemory(&m_pp, sizeof(m_pp));
        m_pp.Windowed = TRUE;
        m_pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        m_pp.BackBufferFormat = D3DFMT_A8R8G8B8;
        m_pp.BackBufferWidth = width;
        m_pp.BackBufferHeight = height;
        m_pp.hDeviceWindow = overlayWindow;
        m_pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

        if (FAILED(m_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, overlayWindow,
            D3DCREATE_HARDWARE_VERTEXPROCESSING, &m_pp, &m_device))) return false;

        m_device->SetRenderState(D3DRS_LIGHTING, FALSE);
        m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
        return true;
    }

    void Dx9Renderer::Shutdown() {
        if (m_device) { m_device->Release(); m_device = nullptr; }
        if (m_d3d) { m_d3d->Release(); m_d3d = nullptr; }
    }

    void Dx9Renderer::BeginFrame() {
        m_device->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
        m_device->BeginScene();
        m_device->SetFVF(D3DFVF_CUSTOMVERTEX);
    }

    void Dx9Renderer::EndFrame() {
        m_device->EndScene();
        m_device->Present(NULL, NULL, NULL, NULL);
    }

    void Dx9Renderer::DrawLine(float x1, float y1, float x2, float y2, DWORD color) {
        types::Vertex v[2] = { {x1,y1,0,1,color}, {x2,y2,0,1,color} };
        m_device->DrawPrimitiveUP(D3DPT_LINELIST, 1, v, sizeof(types::Vertex));
    }

    void Dx9Renderer::DrawBox(float x, float y, float w, float h, DWORD color, int thickness) {
        DWORD outline = D3DCOLOR_ARGB(255, 0, 0, 0);
        for (int i = 0; i < thickness; ++i) {
            DrawLine(x - i,     y - i,     x + w + i, y - i,     outline);
            DrawLine(x + w + i, y - i,     x + w + i, y + h + i, outline);
            DrawLine(x + w + i, y + h + i, x - i,     y + h + i, outline);
            DrawLine(x - i,     y + h + i, x - i,     y - i,     outline);
        }
        DrawLine(x,     y,     x + w, y,     color);
        DrawLine(x + w, y,     x + w, y + h, color);
        DrawLine(x + w, y + h, x,     y + h, color);
        DrawLine(x,     y + h, x,     y,     color);
    }

    void Dx9Renderer::DrawCircle(float cx, float cy, float radius, DWORD color, int segments) {
        std::vector<types::Vertex> v(segments + 1);
        for (int i = 0; i <= segments; ++i) {
            float a = 2.0f * 3.14159265f * (float)i / (float)segments;
            v[i] = { cx + radius * cosf(a), cy + radius * sinf(a), 0, 1, color };
        }
        m_device->DrawPrimitiveUP(D3DPT_LINESTRIP, segments, v.data(), sizeof(types::Vertex));
    }

    void Dx9Renderer::DrawFilledRect(float x, float y, float w, float h, DWORD color) {
        types::Vertex v[4] = {
            {x,     y,     0, 1, color},
            {x + w, y,     0, 1, color},
            {x,     y + h, 0, 1, color},
            {x + w, y + h, 0, 1, color}
        };
        m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(types::Vertex));
    }
}