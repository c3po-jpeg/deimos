#ifndef UBO_HXX
#define UBO_HXX

#include "../../math/headers/mat4.hxx"
#include "../../math/headers/vec4.hxx"

struct CameraUBO{
    deimos::Mat4x4 view;
    deimos::Mat4x4 proj;
};

/**
 * LightUBO -- uploaded once per frame, binding 1.
 *
 * vec4 is used throughout instead of vec3 because GLSL std140 layout
 * pads vec3 to 16 bytes anyway. Using vec4 explicitly prevents silent
 * alignment mismatches between C++ and GLSL.
 *
 *   direction.xyz  -- world-space direction the light is pointing
 *   color.xyz      -- light colour (linear RGB)
 *   color.w        -- intensity multiplier
 *   ambient.xyz    -- ambient colour (base light floor, prevents pure black shadows)
 *   ambient.w      -- unused padding
 */
struct LightUBO
{
    deimos::Vec4f direction        = { 0.5f, -1.0f, 0.5f, 0.0f }; // angled from top-right
    deimos::Vec4f color            = { 1.0f,  1.0f, 1.0f, 1.0f }; // white, full intensity
    deimos::Vec4f ambient          = { 0.15f, 0.15f, 0.2f, 0.0f }; // cool blue-tinted ambient
    deimos::Vec4f cameraPos        = { 0.0f,  0.0f,  0.0f,  0.0f }; // w unused
    deimos::Mat4x4   lightSpaceMatrix = deimos::Mat4x4::identity();

};

struct MaterialUBO
{
    deimos::Vec4f albedo       = {1.0f, 1.0f, 1.0f, 1.0f};
    float    roughness    = 0.5f;
    float    metallic     = 0.0f;
    float    ao           = 1.0f;
    float    useChecker   = 0.0f;
    deimos::Vec4f colorA       = {1.0f, 1.0f, 1.0f, 8.0f};
    deimos::Vec4f colorB       = {0.1f, 0.1f, 0.1f, 1.0f};
};

static_assert(sizeof(MaterialUBO) == 64, "MaterialUBO must be exactly 64 bytes -- check std140 alignment");

#endif