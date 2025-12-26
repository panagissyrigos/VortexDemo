cbuffer VortexCB : register(b0)
{
    float2 gCenter;
    float2 gResolution;
    float gTime;
    float3 gPadding;
};

struct PSInput
{
    float4 pos : SV_POSITION;
};

float hash(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float3 lerp3(float3 a, float3 b, float t)
{
    return a + (b - a) * t;
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = (input.pos.xy / gResolution) * 2.0 - 1.0;
    uv.x *= gResolution.x / gResolution.y;

    float2 centerNDC = gCenter * 2.0 - 1.0;
    centerNDC.x *= gResolution.x / gResolution.y;

    float2 rel = uv - centerNDC;

    float r = length(rel);
    float a = atan2(rel.y, rel.x);

    float tunnelRadius = 1.2;
    if (r > tunnelRadius)
        return float4(0, 0, 0, 1);

    float z = gTime * 1.0 + 0.9 / (r + 0.05) + 0.2;

    float twist = a + z * 9.0;

    float tubeU = frac(twist / (2.0 * 3.14159265));
    float tubeV = z * 0.4;

    float stripes = 0.5 + 0.5 * sin(twist * 4.0 + z * 3.0);
    float stars = step(0.985, hash(float2(tubeU * 25.0, tubeV * 15.0)));

    float depthFactor = saturate(z * 0.12);
    float brightness = depthFactor * (stripes * 0.7 + stars * 1.8);

    float3 warmColor = float3(1.0, 0.6, 0.2); // orange-peach
    float3 coolColor = float3(0.2, 0.9, 1.0); // turquoise-cyan

    float3 baseColor = lerp3(warmColor, coolColor, tubeU);
    baseColor *= brightness;

    float edgeFade = smoothstep(tunnelRadius, tunnelRadius * 0.6, r);
    baseColor *= edgeFade;

    float centerGlow = exp(-r * 9.0);
    float3 glowColor = float3(0.8, 0.9, 1.0) * centerGlow * 3.0;

    float3 finalColor = baseColor + glowColor;

    return float4(finalColor, 1.0);
}
