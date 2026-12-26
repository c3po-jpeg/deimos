#ifndef UBO_HXX
#define UBO_HXX

#include "../../math/headers/mat4.hxx"
#include "../../math/headers/vec4.hxx"

struct CameraUBO{
    deimos::Mat4x4 view;
    deimos::Mat4x4 proj;
};

struct LightUBO
{
    deimos::Vec4f  direction        = { 0.5f, -1.0f, 0.5f, 0.0f }; // angled from top-right
    deimos::Vec4f  color            = { 1.0f,  1.0f, 1.0f, 1.0f }; // white, full intensity
    deimos::Vec4f  ambient          = { 0.15f, 0.15f, 0.2f, 0.0f }; // cool blue-tinted ambient
    deimos::Vec4f  cameraPos        = { 0.0f,  0.0f,  0.0f,  0.0f }; // w unused
    deimos::Mat4x4 lightSpaceMatrix = deimos::Mat4x4::identity();
};

struct MaterialUBO
{
    deimos::Vec4f albedo    = {1.0f, 1.0f, 1.0f, 1.0f};
    float         roughness = 0.5f;
    float         metallic  = 0.0f;
    float         ao        = 1.0f;
    float         uvScale   = 1.0f;
};

static_assert(sizeof(MaterialUBO) == 32, "MaterialUBO must be exactly 32 bytes -- check std140 alignment");

#endif