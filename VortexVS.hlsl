struct VSOutput
{
    float4 pos : SV_POSITION;
};

VSOutput main(uint vertexId : SV_VertexID)
{
    float2 verts[3] =
    {
        float2(-1.0, -1.0),
        float2(-1.0, 3.0),
        float2(3.0, -1.0)
    };

    VSOutput o;
    o.pos = float4(verts[vertexId], 0.0, 1.0);
    return o;
}
