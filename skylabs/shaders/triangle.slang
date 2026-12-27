struct VSOutput {
    float4 pos : SV_Position;
    float2 uv;
};

static const float2 kPositions[3] = {
    float2( 0.0, -0.5),
    float2( 0.5,  0.5),
    float2(-0.5,  0.5)
};

static const float2 kUVs[3] = {
    float2(0.5, 1.0),
    float2(1.0, 0.0),
    float2(0.0, 0.0)
};

[[vk::binding(0, 0)]] Texture2D gTextures[];
[[vk::binding(1, 0)]] SamplerState gSamplers[];

struct ViewProjection {
    float4x4 view;
    float4x4 projection;
};

struct PushConstants {
    ViewProjection* vp;
    uint textureIndex;
    uint samplerIndex;
};

[[vk::push_constant]] PushConstants pc;

[shader("vertex")]
VSOutput vertexMain(uint index : SV_VulkanVertexID) {
    VSOutput output;
    output.pos = mul(pc.vp->projection, mul(pc.vp->view, float4(kPositions[index], 0.0, 1.0)));
    output.uv = (kUVs[index] - float2(0.5, 0.5)) * 4 + float2(0.5, 0.5);
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput input) : SV_Target {
    return gTextures[pc.textureIndex].Sample(gSamplers[pc.samplerIndex], input.uv);
}
