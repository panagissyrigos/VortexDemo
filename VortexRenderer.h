#pragma once

#include <d3d11.h>
#include <DirectXMath.h>

class VortexRenderer
{
public:
    VortexRenderer();
    ~VortexRenderer();

    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void OnResize(UINT width, UINT height);
    void Update(float dt, float totalTime);
    void Render(ID3D11RenderTargetView* rtv);
    void FlipMovement();
private:
    struct VortexCB
    {
        DirectX::XMFLOAT2 center;     // in normalized [0,1] space
        DirectX::XMFLOAT2 resolution; // pixel size (width, height)
        float time;
        DirectX::XMFLOAT3 padding;    // padding for 16-byte alignment
    };

    bool m_moving = false;

    bool CreateShadersAndInputLayout(ID3D11Device* device);
    bool CreateConstantBuffer(ID3D11Device* device);

    void UpdateCenter(float dt);

private:
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;

    ID3D11VertexShader* m_vertexShader = nullptr;
    ID3D11PixelShader* m_pixelShader = nullptr;
    ID3D11InputLayout* m_inputLayout = nullptr; // not used, but kept for completeness

    ID3D11Buffer* m_constantBuffer = nullptr;

    UINT                    m_width = 1;
    UINT                    m_height = 1;

    DirectX::XMFLOAT2       m_center;     // normalized
    DirectX::XMFLOAT2       m_velocity;   // normalized units per second
    float                   m_time = 0.0f;
};
