// Workaround for Mali driver crash (Samsung A54 / Mali-G68, libGLES_mali.so):
// Putting T* directly in PushConstants makes slangc/glslang emit OpTypeForwardPointer
// before the push constant struct, which crashes Mali's SPIR-V parser (SIGSEGV in
// spir2lir::SPIR_MBS2Helper::apply_decorations) during vkCreateGraphicsPipelines.
// Passing the BDA as uint2 and casting inside the entry point avoids it.
struct DevicePtr<T> {
    uint2 raw;
    T* get() { return reinterpret<T*>(raw); }
};

struct VSOutput {
    float4 pos : SV_Position;
    float2 uv;
};

static const float3 kPositions[6] = {
    float3( 0.0, -0.5, 0.0),
    float3( 0.5,  0.5, 0.0),
    float3(-0.5,  0.5, 0.0),

    float3(0.5, -0.5, -0.5),
    float3(1.0,  0.5, -0.5),
    float3(0.0,  0.5, -0.5)
};

static const float2 kUVs[6] = {
    float2(0.5, 1.0),
    float2(1.0, 0.0),
    float2(0.0, 0.0),
};

[[vk::binding(0, 0)]] Texture2D gTextures[];
[[vk::binding(1, 0)]] SamplerState gSamplers[];

struct ViewProjection {
    float4x4 view;
    float4x4 projection;
};

struct PushConstants {
    DevicePtr<ViewProjection> vp;
    uint textureIndex;
    uint samplerIndex;
};

[[vk::push_constant]] PushConstants pc;

[shader("vertex")]
VSOutput vertexMain(uint index : SV_VulkanVertexID) {
    let vp = pc.vp.get();
    VSOutput output;
    output.pos = mul(vp->projection, mul(vp->view, float4(kPositions[index], 1.0)));
    output.uv = (kUVs[index % 3] - float2(0.5, 0.5)) * 4 + float2(0.5, 0.5);
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput input) : SV_Target {
    return gTextures[pc.textureIndex]
        .Sample(gSamplers[pc.samplerIndex], input.uv);
}
