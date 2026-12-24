#ifndef SPAWNDESC_HXX
#define SPAWNDESC_HXX


#include <filesystem>
#include <optional>
#include <variant>

#include "../../renderer/headers/material.hxx"
#include "../../math/headers/vec3.hxx"
#include "../../math/headers/quaternion.hxx"

#include "physicstypes.hxx"

struct BoxDesc    { deimos::Vec3f size{1.0f, 1.0f, 1.0f}; };
struct SphereDesc { float radius = 0.5f; int subdivisions = 32; };
struct ModelDesc  { std::filesystem::path path; float size = 1.0f; }; // size = longest side

using ShapeDesc = std::variant<BoxDesc, SphereDesc, ModelDesc>;

struct SpawnDesc
{
    ShapeDesc                      shape;
    Material                       material{};
    std::optional<deimos::Color3f> col = std::nullopt;
    deimos::Vec3f                  position{0, 0, 0};
    deimos::Quat                   rotation{0, 0, 0, 1};
    PhysicsDesc                    physics{};
};

#endif
