// Single-pass FXAA 3.11 Quality over the opaque 8-bit 1280x720 scene composite before 2D UI draws.
// g_Push.textureIndex = source scene texture (fxaa_src)
// g_Push.samplerIndex = linear clamp sampler
// g_Push.param0 / param1 = 1.0 / width, 1.0 / height
#include "utility.hlsli"

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

static const float FXAA_EDGE_THRESHOLD = 0.0833333;   // 1/12: sensitive enough for night buildings & dark cockpit pillar
static const float FXAA_EDGE_THRESHOLD_MIN = 0.03125; // 1/32: early exit on flat asphalt/sky
static const float FXAA_SUBPIX_TRIM = 0.25;
static const float FXAA_SUBPIX_TRIM_SCALE = 1.0 / (1.0 - FXAA_SUBPIX_TRIM);
static const float FXAA_SUBPIX_CAP = 0.50;            // Keep road/car textures crisp while softening 1px glint

float4 SampleFxaa(float2 uv)
{
    return g_Textures[g_Push.textureIndex].SampleLevel(g_Samplers[g_Push.samplerIndex], uv, 0.0);
}

float FxaaLuma(float3 rgb)
{
    return dot(saturate(rgb), float3(0.299, 0.587, 0.114));
}

float4 main(PSInput input) : SV_Target0
{
    const float2 rcp = float2(g_Push.param0, g_Push.param1);
    float2 posM = input.uv;

    float4 rgbyM = SampleFxaa(posM);
    float lumaM = FxaaLuma(rgbyM.rgb);
    float lumaS = FxaaLuma(SampleFxaa(posM + float2(0.0, rcp.y)).rgb);
    float lumaE = FxaaLuma(SampleFxaa(posM + float2(rcp.x, 0.0)).rgb);
    float lumaN = FxaaLuma(SampleFxaa(posM + float2(0.0, -rcp.y)).rgb);
    float lumaW = FxaaLuma(SampleFxaa(posM + float2(-rcp.x, 0.0)).rgb);

    float maxSM = max(lumaS, lumaM);
    float minSM = min(lumaS, lumaM);
    float maxESM = max(lumaE, maxSM);
    float minESM = min(lumaE, minSM);
    float maxWN = max(lumaN, lumaW);
    float minWN = min(lumaN, lumaW);
    float rangeMax = max(maxWN, maxESM);
    float rangeMin = min(minWN, minESM);
    float rangeMaxScaled = rangeMax * FXAA_EDGE_THRESHOLD;
    float range = rangeMax - rangeMin;
    float rangeMaxClamped = max(FXAA_EDGE_THRESHOLD_MIN, rangeMaxScaled);
    if (range < rangeMaxClamped)
        return rgbyM;

    float lumaNW = FxaaLuma(SampleFxaa(posM + float2(-rcp.x, -rcp.y)).rgb);
    float lumaSE = FxaaLuma(SampleFxaa(posM + float2(rcp.x, rcp.y)).rgb);
    float lumaNE = FxaaLuma(SampleFxaa(posM + float2(rcp.x, -rcp.y)).rgb);
    float lumaSW = FxaaLuma(SampleFxaa(posM + float2(-rcp.x, rcp.y)).rgb);

    float lumaNS = lumaN + lumaS;
    float lumaWE = lumaW + lumaE;
    float subpixRcpRange = 1.0 / range;
    float subpixNSWE = lumaNS + lumaWE;
    float edgeHorz1 = (-2.0 * lumaM) + lumaNS;
    float edgeVert1 = (-2.0 * lumaM) + lumaWE;

    float lumaNESE = lumaNE + lumaSE;
    float lumaNWNE = lumaNW + lumaNE;
    float edgeHorz2 = (-2.0 * lumaE) + lumaNESE;
    float edgeVert2 = (-2.0 * lumaN) + lumaNWNE;

    float lumaNWSW = lumaNW + lumaSW;
    float lumaSWSE = lumaSW + lumaSE;
    float edgeHorz4 = (abs(edgeHorz1) * 2.0) + abs(edgeHorz2);
    float edgeVert4 = (abs(edgeVert1) * 2.0) + abs(edgeVert2);
    float edgeHorz3 = (-2.0 * lumaW) + lumaNWSW;
    float edgeVert3 = (-2.0 * lumaS) + lumaSWSE;
    float edgeHorz = abs(edgeHorz3) + edgeHorz4;
    float edgeVert = abs(edgeVert3) + edgeVert4;

    float subpixNWSWNESE = lumaNWSW + lumaNESE;
    float lengthSign = rcp.x;
    bool horzSpan = edgeHorz >= edgeVert;
    float subpixA = subpixNSWE * 2.0 + subpixNWSWNESE;

    if (!horzSpan) lumaN = lumaW;
    if (!horzSpan) lumaS = lumaE;
    if (horzSpan) lengthSign = rcp.y;
    float subpixB = (subpixA * (1.0 / 12.0)) - lumaM;

    float gradientN = lumaN - lumaM;
    float gradientS = lumaS - lumaM;
    float lumaNN = lumaN + lumaM;
    float lumaSS = lumaS + lumaM;
    bool pairN = abs(gradientN) >= abs(gradientS);
    float gradient = max(abs(gradientN), abs(gradientS));
    if (pairN) lengthSign = -lengthSign;
    float subpixC = saturate(abs(subpixB) * subpixRcpRange);

    float2 posB = posM;
    float2 offNP = horzSpan ? float2(rcp.x, 0.0) : float2(0.0, rcp.y);
    if (!horzSpan) posB.x += lengthSign * 0.5;
    if (horzSpan)  posB.y += lengthSign * 0.5;

    float2 posN = posB - offNP;
    float2 posP = posB + offNP;
    float subpixD = ((-2.0 * subpixC) + 3.0) * (subpixC * subpixC);
    float lumaEndN = FxaaLuma(SampleFxaa(posN).rgb);
    float subpixE = saturate(subpixD - FXAA_SUBPIX_TRIM) * FXAA_SUBPIX_TRIM_SCALE;
    float lumaEndP = FxaaLuma(SampleFxaa(posP).rgb);

    if (!pairN) lumaNN = lumaSS;
    float gradientScaled = gradient * 0.25;
    float lumaMM = lumaM - lumaNN * 0.5;
    bool lumaMLTZero = lumaMM < 0.0;

    lumaEndN -= lumaNN * 0.5;
    lumaEndP -= lumaNN * 0.5;
    bool doneN = abs(lumaEndN) >= gradientScaled;
    bool doneP = abs(lumaEndP) >= gradientScaled;
    if (!doneN) posN -= offNP * 1.5;
    bool doneNP = (!doneN) || (!doneP);
    if (!doneP) posP += offNP * 1.5;

    static const float kSteps[6] = { 2.0, 2.0, 2.0, 2.0, 4.0, 8.0 };
    [unroll]
    for (int i = 0; i < 6; ++i)
    {
        if (!doneNP)
            break;
        if (!doneN) lumaEndN = FxaaLuma(SampleFxaa(posN).rgb) - lumaNN * 0.5;
        if (!doneP) lumaEndP = FxaaLuma(SampleFxaa(posP).rgb) - lumaNN * 0.5;
        doneN = abs(lumaEndN) >= gradientScaled;
        doneP = abs(lumaEndP) >= gradientScaled;
        doneNP = (!doneN) || (!doneP);
        if (!doneN) posN -= offNP * kSteps[i];
        if (!doneP) posP += offNP * kSteps[i];
    }

    float dstN = horzSpan ? (posM.x - posN.x) : (posM.y - posN.y);
    float dstP = horzSpan ? (posP.x - posM.x) : (posP.y - posM.y);
    bool goodSpanN = (lumaEndN < 0.0) != lumaMLTZero;
    float spanLength = dstP + dstN;
    bool goodSpanP = (lumaEndP < 0.0) != lumaMLTZero;
    float spanLengthRcp = 1.0 / spanLength;

    bool directionN = dstN < dstP;
    float dst = min(dstN, dstP);
    bool goodSpan = directionN ? goodSpanN : goodSpanP;
    float subpixG = subpixE * subpixE;
    float pixelOffset = (dst * (-spanLengthRcp)) + 0.5;
    float subpixF = subpixG * FXAA_SUBPIX_CAP;

    float pixelOffsetGood = goodSpan ? pixelOffset : 0.0;
    float pixelOffsetSubpix = max(pixelOffsetGood, subpixF);
    if (!horzSpan) posM.x += pixelOffsetSubpix * lengthSign;
    if (horzSpan)  posM.y += pixelOffsetSubpix * lengthSign;
    return float4(SampleFxaa(posM).rgb, rgbyM.a);
}
