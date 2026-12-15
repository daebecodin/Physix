float4 main(float2 local : TEXCOORD0, float4 color : TEXCOORD1) : SV_Target0
{
    clip(1.0 - dot(local, local));
    return color;
}
