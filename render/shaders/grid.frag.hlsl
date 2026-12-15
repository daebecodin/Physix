cbuffer Grid : register(b0, space3)
{
    float4 minorGrid; // XY phase in pixels, spacing in pixels, padding
    float4 majorGrid;
};

float lineCoverage(float2 pixel, float4 grid)
{
    float2 cell = abs(frac((pixel - grid.xy) / grid.z + 0.5) - 0.5) * grid.z;
    return 1.0 - smoothstep(0.25, 1.25, min(cell.x, cell.y));
}

float4 main(float4 position : SV_Position) : SV_Target0
{
    float minor = 0.31 * lineCoverage(position.xy, minorGrid);
    float major = 0.53 * lineCoverage(position.xy, majorGrid);
    return float4(0.19, 0.28, 0.40, max(minor, major));
}
