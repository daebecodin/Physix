float4 main(float2 local : TEXCOORD0) : SV_Target0
{
    float weight = saturate(1.0 - dot(local, local));
    return float4(weight * weight * weight, 0, 0, 0);
}
