Texture2D<float> field : register(t0, space2);
SamplerState fieldSampler : register(s0, space2);

cbuffer Surface : register(b0, space3)
{
    float4 color;
    float4 fieldSettings; // threshold, reciprocal field width, reciprocal field height, padding
};

float4 main(float2 uv : TEXCOORD0) : SV_Target0
{
    float threshold = fieldSettings.x;
    float density = field.Sample(fieldSampler, uv);
    float feather = max(0.65 * fwidth(density), threshold * 0.01);
    float coverage = smoothstep(threshold - feather, threshold + feather, density);
    if (coverage <= 0.0)
        return float4(0, 0, 0, 0);

    float2 dx = float2(fieldSettings.y, 0);
    float2 dy = float2(0, fieldSettings.z);
    float2 gradient = float2(field.Sample(fieldSampler, uv + dx) - field.Sample(fieldSampler, uv - dx),
                             field.Sample(fieldSampler, uv + dy) - field.Sample(fieldSampler, uv - dy));
    float3 normal = normalize(float3(-gradient / threshold * 12.0, 1.0));
    float3 light = normalize(float3(-0.5, -0.65, 0.65));
    float diffuse = saturate(dot(normal, light));
    float specular = pow(saturate(dot(normal, normalize(light + float3(0, 0, 1)))), 24.0);
    float interior = smoothstep(threshold, threshold * 2.6, density);
    float3 shaded = color.rgb * (0.50 + 0.40 * diffuse + 0.19 * interior) + 0.20 * specular;
    return float4(shaded, coverage * color.a);
}
