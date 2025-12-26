#include "VortexRenderer.h"
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;

VortexRenderer::VortexRenderer()
{
    m_center = XMFLOAT2(0.5f, 0.5f);
    m_velocity = XMFLOAT2(0.22f, 0.17f); // arbitrary but non-axis aligned speed
}

VortexRenderer::~VortexRenderer()
{
    if (m_constantBuffer) m_constantBuffer->Release();
    if (m_vertexShader)   m_vertexShader->Release();
    if (m_pixelShader)    m_pixelShader->Release();
    if (m_inputLayout)    m_inputLayout->Release();
}

bool VortexRenderer::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    m_device = device;
    m_context = context;

    if (!CreateShadersAndInputLayout(device))
        return false;

    if (!CreateConstantBuffer(device))
        return false;

    return true;
}

void VortexRenderer::OnResize(UINT width, UINT height)
{
    m_width = (width == 0) ? 1 : width;
    m_height = (height == 0) ? 1 : height;
}

void VortexRenderer::Update(float dt, float totalTime)
{
    m_time = totalTime;
    UpdateCenter(dt);
}

void VortexRenderer::UpdateCenter(float dt)
{
    if (!m_moving) {
        m_center.x = 0.5;
        m_center.y = 0.5;
        return;
    }
    const float margin = 0.20f;

    const float minX = margin;
    const float maxX = 1.0f - margin;
    const float minY = margin;
    const float maxY = 1.0f - margin;

    m_center.x += m_velocity.x * dt;
    m_center.y += m_velocity.y * dt;

    if (m_center.x < minX)
    {
        m_center.x = minX + (minX - m_center.x);
        m_velocity.x = -m_velocity.x;
    }
    else if (m_center.x > maxX)
    {
        m_center.x = maxX - (m_center.x - maxX);
        m_velocity.x = -m_velocity.x;
    }

    if (m_center.y < minY)
    {
        m_center.y = minY + (minY - m_center.y);
        m_velocity.y = -m_velocity.y;
    }
    else if (m_center.y > maxY)
    {
        m_center.y = maxY - (m_center.y - maxY);
        m_velocity.y = -m_velocity.y;
    }
}


void VortexRenderer::Render(ID3D11RenderTargetView* rtv)
{
    if (!m_context || !rtv) return;

    m_context->OMSetRenderTargets(1, &rtv, nullptr);

    // Update constant buffer
    VortexCB cb;
    cb.center = m_center;
    cb.resolution = XMFLOAT2(static_cast<float>(m_width), static_cast<float>(m_height));
    cb.time = m_time;
    cb.padding = XMFLOAT3(0, 0, 0);

    m_context->UpdateSubresource(m_constantBuffer, 0, nullptr, &cb, 0, 0);

    m_context->VSSetShader(m_vertexShader, nullptr, 0);
    m_context->PSSetShader(m_pixelShader, nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, &m_constantBuffer);
    m_context->PSSetConstantBuffers(0, 1, &m_constantBuffer);

    // Fullscreen triangle: no vertex buffer, use SV_VertexID
    m_context->IASetInputLayout(nullptr);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    m_context->Draw(3, 0);
}

void VortexRenderer::FlipMovement()
{
	m_moving = !m_moving;
}

bool VortexRenderer::CreateShadersAndInputLayout(ID3D11Device* device)
{
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    HRESULT hr = D3DCompileFromFile(
        L"VortexVS.hlsl",
        nullptr,
        nullptr,
        "main",
        "vs_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        &vsBlob,
        &errorBlob);

    if (FAILED(hr))
    {
        if (errorBlob) errorBlob->Release();
        return false;
    }

    hr = D3DCompileFromFile(
        L"VortexPS.hlsl",
        nullptr,
        nullptr,
        "main",
        "ps_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        &psBlob,
        &errorBlob);

    if (FAILED(hr))
    {
        vsBlob->Release();
        if (errorBlob) errorBlob->Release();
        return false;
    }

    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        &m_vertexShader);
    if (FAILED(hr))
    {
        vsBlob->Release();
        psBlob->Release();
        return false;
    }

    hr = device->CreatePixelShader(psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        &m_pixelShader);
    if (FAILED(hr))
    {
        vsBlob->Release();
        psBlob->Release();
        return false;
    }

    // No input layout needed (we use SV_VertexID)
    vsBlob->Release();
    psBlob->Release();

    return true;
}

bool VortexRenderer::CreateConstantBuffer(ID3D11Device* device)
{
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.ByteWidth = sizeof(VortexCB);
    desc.CPUAccessFlags = 0;
    desc.MiscFlags = 0;


    HRESULT hr = device->CreateBuffer(&desc, nullptr, &m_constantBuffer);
    if (FAILED(hr))
        return false;

    return true;
}
