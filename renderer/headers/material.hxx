#ifndef MATERIAL_HXX
#define MATERIAL_HXX

#include "../../math/headers/vec3.hxx"
#include "ubo.hxx"
#include "materialpool.hxx"

struct Material
{
    deimos::Vec3f albedo    = {1.0f, 1.0f, 1.0f}; // tint, linear RGB
    float         roughness = 0.5f;
    float         metallic  = 0.0f;
    float         ao        = 1.0f;
    float         uvScale   = 1.0f;          // texture repeats across the UVs
    TextureId     texture   = WHITE_TEXTURE; // base colour

    // ---- Produce the UBO struct for upload ---------------------------------
    MaterialUBO toUBO() const
    {
        MaterialUBO ubo;
        ubo.albedo    = deimos::Vec4f(albedo.x, albedo.y, albedo.z, 1.0f);
        ubo.roughness = roughness;
        ubo.metallic  = metallic;
        ubo.ao        = ao;
        ubo.uvScale   = uvScale;
        return ubo;
    }

    // Plain solid colour with configurable roughness/metallic
    static Material solid(deimos::Vec3f color, float rough = 0.7f, float metal = 0.0f)
    {
        return Material{.albedo = color, .roughness = rough, .metallic = metal};
    }

    // A texture or generated pattern, shown in its own colours
    static Material textured(TextureId texture, float uvScale = 1.0f, float rough = 0.8f)
    {
        return Material{.roughness = rough, .uvScale = uvScale, .texture = texture};
    }

    static Material rubber(deimos::Vec3f color) { return solid(color, 0.85f); }

    static Material metal(deimos::Vec3f color, float rough = 0.2f) { return solid(color, rough, 1.0f); }

    static Material stone(deimos::Vec3f color = {0.5f, 0.5f, 0.5f}) { return solid(color, 0.95f); }

    static Material polishedFloor(deimos::Vec3f color = {0.35f, 0.4f, 0.35f}) { return solid(color, 0.3f); }
};

#endif