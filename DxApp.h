#pragma once

#include <Windows.h>
#include <d3d11.h>
#include "Timer.h"
#include "VortexRenderer.h"

class DxApp
{
public:
    DxApp(HINSTANCE hInstance);
    ~DxApp();

    bool Initialize();
    int Run();
    void FlipMovement();

    void OnResize(UINT width, UINT height);

    HWND GetHwnd() const { return m_hWnd; }

private:
    bool InitWindow();
    bool InitD3D();

    void UpdateScene(float dt);
    void DrawScene();

private:
    HINSTANCE               m_hInstance = nullptr;
    HWND                    m_hWnd = nullptr;

    UINT                    m_width = 1280;
    UINT                    m_height = 720;

    Timer                   m_timer;

    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swapChain = nullptr;
    ID3D11RenderTargetView* m_renderTargetView = nullptr;

    D3D_FEATURE_LEVEL       m_featureLevel = D3D_FEATURE_LEVEL_11_0;

    VortexRenderer          m_vortex;
};
