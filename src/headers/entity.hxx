#ifndef ENTITY_HXX
#define ENTITY_HXX

#include <memory>
#include <vector>
#include <optional>

#include "../../math/headers/transform.hxx"
#include "../../renderer/headers/drawable.hxx"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "model.hxx"
#include "animation.hxx"
#include "physicstypes.hxx"

struct Entity
{
    Entity() = default;

    void translate(deimos::Vec3f translation);
    void rotate(   deimos::Quat  rotation);
    void scale(    deimos::Vec3f scaling);

    std::unique_ptr<class Model> model = nullptr;
    deimos::Transform            transform{};
    std::optional<BodyHandle>    body = std::nullopt;
    bool                         dynamic = false;
    AnimationController          anim;

    void collect(std::vector<RenderJob> &out) const;
};
#endif