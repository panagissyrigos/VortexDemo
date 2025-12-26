#include "DxApp.h"
#include <dxgi.h>
#include <cassert>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);

// Global pointer so WndProc can forward messages
static DxApp* gApp = nullptr;

DxApp::DxApp(HINSTANCE hInstance)
    : m_hInstance(hInstance)
{
    gApp = this;
}

DxApp::~DxApp()
{
    if (m_renderTargetView) m_renderTargetView->Release();
    if (m_swapChain)        m_swapChain->Release();
    if (m_context)          m_context->Release();
    if (m_device)           m_device->Release();
}

bool DxApp::Initialize()
{
    if (!InitWindow())
        return false;

    if (!InitD3D())
        return false;

    if (!m_vortex.Initialize(m_device, m_context))
        return false;

    m_vortex.OnResize(m_width, m_height);
    m_timer.Reset();

    return true;
}

int DxApp::Run()
{
    MSG msg = {};
    m_timer.Start();

    while (msg.message != WM_QUIT)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            m_timer.Tick();
            float dt = static_cast<float>(m_timer.DeltaTime());
            float tt = static_cast<float>(m_timer.TotalTime());
            (void)tt; // tt is passed in UpdateScene internally if you like

            UpdateScene(dt);
            DrawScene();
        }
    }

    return static_cast<int>(msg.wParam);
}

void DxApp::FlipMovement()
{
    m_vortex.FlipMovement();
}

void DxApp::OnResize(UINT width, UINT height)
{
    if (!m_device || !m_context || !m_swapChain)
    {
        m_width = width;
        m_height = height;
        return;
    }

    m_width = (width == 0) ? 1 : width;
    m_height = (height == 0) ? 1 : height;

    m_context->OMSetRenderTargets(0, nullptr, nullptr);

    if (m_renderTargetView)
    {
        m_renderTargetView->Release();
        m_renderTargetView = nullptr;
    }

    HRESULT hr = m_swapChain->ResizeBuffers(
        0,
        m_width,
        m_height,
        DXGI_FORMAT_UNKNOWN,
        0);

    if (FAILED(hr))
    {
        return;
    }

    ID3D11Texture2D* backBuffer = nullptr;
    hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
    if (FAILED(hr))
        return;

    hr = m_device->CreateRenderTargetView(backBuffer, nullptr, &m_renderTargetView);
    backBuffer->Release();

    if (FAILED(hr))
        return;

    D3D11_VIEWPORT vp;
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = static_cast<float>(m_width);
    vp.Height = static_cast<float>(m_height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;

    m_context->RSSetViewports(1, &vp);

    m_vortex.OnResize(m_width, m_height);
}

bool DxApp::InitWindow()
{
    WNDCLASS wc = {};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = m_hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"D3D_Vortex_WindowClass";

    if (!RegisterClass(&wc))
        return false;

    RECT rc = { 0, 0, static_cast<LONG>(m_width), static_cast<LONG>(m_height) };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    m_hWnd = CreateWindow(
        wc.lpszClassName,
        L"Direct3D Vortex (space - toggle movement)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        nullptr,
        nullptr,
        m_hInstance,
        nullptr);

    if (!m_hWnd)
        return false;

    ShowWindow(m_hWnd, SW_SHOW);
    UpdateWindow(m_hWnd);

    return true;
}

bool DxApp::InitD3D()
{
    UINT createDeviceFlags = 0;

#if defined(_DEBUG)
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    // ------------------------------------------------------------
    // 1. Enumerate all adapters and pick the one with most VRAM
    // ------------------------------------------------------------
    IDXGIFactory* factory = nullptr;
    HRESULT hr = CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&factory);
    if (FAILED(hr))
        return false;

    IDXGIAdapter* bestAdapter = nullptr;
    SIZE_T bestVRAM = 0;

    for (UINT i = 0;; ++i)
    {
        IDXGIAdapter* adapter = nullptr;
        if (factory->EnumAdapters(i, &adapter) == DXGI_ERROR_NOT_FOUND)
            break;

        DXGI_ADAPTER_DESC desc;
        adapter->GetDesc(&desc);

        SIZE_T vram = desc.DedicatedVideoMemory;

        if (vram > bestVRAM)
        {
            if (bestAdapter)
                bestAdapter->Release();

            bestAdapter = adapter;
            bestVRAM = vram;
        }
        else
        {
            adapter->Release();
        }
    }

    factory->Release();

    if (!bestAdapter)
        return false;

    // ------------------------------------------------------------
    // 2. Create swap chain + device using the chosen adapter
    // ------------------------------------------------------------
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = m_width;
    sd.BufferDesc.Height = m_height;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = m_hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    sd.Flags = 0;

    D3D_FEATURE_LEVEL featureLevels[] =
    {
        D3D_FEATURE_LEVEL_11_0
    };

    hr = D3D11CreateDeviceAndSwapChain(
        bestAdapter,                 
        D3D_DRIVER_TYPE_UNKNOWN,     
        nullptr,
        createDeviceFlags,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &sd,
        &m_swapChain,
        &m_device,
        &m_featureLevel,
        &m_context);

    bestAdapter->Release();

    if (FAILED(hr))
        return false;

    // ------------------------------------------------------------
    // 3. Create render target view
    // ------------------------------------------------------------
    ID3D11Texture2D* backBuffer = nullptr;
    hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
    if (FAILED(hr))
        return false;

    hr = m_device->CreateRenderTargetView(backBuffer, nullptr, &m_renderTargetView);
    backBuffer->Release();

    if (FAILED(hr))
        return false;

    // ------------------------------------------------------------
    // 4. Set viewport
    // ------------------------------------------------------------
    D3D11_VIEWPORT vp;
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = static_cast<float>(m_width);
    vp.Height = static_cast<float>(m_height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;

    m_context->RSSetViewports(1, &vp);

    return true;
}


void DxApp::UpdateScene(float dt)
{
    float totalTime = static_cast<float>(m_timer.TotalTime());
    m_vortex.Update(dt, totalTime);
}

void DxApp::DrawScene()
{
    float clearColor[4] = { 0, 0, 0, 1 };
    m_context->ClearRenderTargetView(m_renderTargetView, clearColor);

    m_vortex.Render(m_renderTargetView);

    m_swapChain->Present(1, 0);
}
