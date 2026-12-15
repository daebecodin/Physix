struct Disc
{
    float4 centerAndRadius;
    float4 color;
};

StructuredBuffer<Disc> discs : register(t0, space0);

cbuffer Projection : register(b0, space1)
{
    float4 clipScale;
};

struct Vertex
{
    float4 position : SV_Position;
    float2 local : TEXCOORD0;
    float4 color : TEXCOORD1;
};

static const float2 corners[6] = {
    float2(-1, -1), float2( 1, -1), float2(-1,  1),
    float2(-1,  1), float2( 1, -1), float2( 1,  1)
};

Vertex main(uint vertexId : SV_VertexID)
{
    Disc disc = discs[vertexId / 6];
    Vertex vertex;
    vertex.local = corners[vertexId % 6];
    float2 position = disc.centerAndRadius.xy + vertex.local * disc.centerAndRadius.z;
    vertex.position = float4(position * clipScale.xy, 0, 1);
    vertex.color = disc.color;
    return vertex;
}
