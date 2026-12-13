#ifndef PHYSICSTYPES_HXX
#define PHYSICSTYPES_HXX

#include <cstdint>
#include <variant>

#include "../../math/headers/vec3.hxx"
#include "../../math/headers/quaternion.hxx"

using BodyHandle = std::uint32_t;
constexpr BodyHandle INVALID_BODY = 0xFFFFFFFFu;

struct BoxCollider
{
    deimos::Vec3f halfExtents{0.5f, 0.5f, 0.5f}; // already scaled, world units
};

struct SphereCollider
{
    float radius = 0.5f;
};

using ColliderDesc = std::variant<BoxCollider, SphereCollider>;

enum class BodyKind
{
    None,    // visual only, no physics body
    Static,  // never moves
    Dynamic, // simulated
};

struct PhysicsDesc
{
    BodyKind kind = BodyKind::Dynamic;

    float mass        = -1.0f; // <= 0: let Jolt derive it from the shape
    float friction    = 0.1f;  // same defaults as the old BodySettings
    float restitution = 0.5f;

    float linearDamping  = 0.01f; // Jolt's defaults
    float angularDamping = 0.01f;

    deimos::Vec3f linearVelocity{0, 0, 0};
    deimos::Vec3f angularVelocity{0, 0, 0};
};

#endif
