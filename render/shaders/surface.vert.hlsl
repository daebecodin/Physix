struct Vertex
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

Vertex main(uint vertexId : SV_VertexID)
{
    Vertex vertex;
    vertex.uv = float2((vertexId << 1) & 2, vertexId & 2);
    vertex.position = float4(2.0 * vertex.uv.x - 1.0, 1.0 - 2.0 * vertex.uv.y, 0.0, 1.0);
    return vertex;
}
