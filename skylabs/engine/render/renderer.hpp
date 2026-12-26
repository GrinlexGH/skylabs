#pragma once
#include <glm/ext/matrix_float4x4.hpp>

namespace sk::render {
class IRenderer {
public:
    virtual ~IRenderer() = default;

    virtual void BeginFrame() = 0;
    virtual void Draw(glm::mat4 view, float fov, float deltaTime) = 0;
    virtual void EndFrame() = 0;

    virtual void OnDeviceReset() = 0;
};
}
