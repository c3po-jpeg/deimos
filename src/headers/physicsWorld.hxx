#ifndef PHYSICSWORLD_HXX
#define PHYSICSWORLD_HXX

#include <Jolt/Jolt.h>

// Jolt includes
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <memory>
#include <thread>
#include <vector>

#include "../../math/headers/vec3.hxx"
#include "../../math/headers/quaternion.hxx"
#include "../../math/headers/transform.hxx"

#include "physicstypes.hxx"

inline void TraceImpl(const char *inFMT, ...)
{
    va_list list;
    va_start(list, inFMT);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), inFMT, list);
    va_end(list);

    std::cout << buffer << std::endl;
}

#ifdef JPH_ENABLE_ASSERTS
// Signature must match JPH::AssertFailedFunction exactly (JPH::uint for the line).
inline bool AssertFailedImpl(const char *inExpression, const char *inMessage, const char *inFile, JPH::uint inLine)
{
    std::cerr << "Assertion failed: " << inFile << ":" << inLine << ": ("
              << inExpression << ") " << (inMessage ? inMessage : "") << std::endl;
    return true; // true = break into the debugger
}
#endif


namespace Layers
{
    static constexpr JPH::ObjectLayer NON_MOVING = 0;
    static constexpr JPH::ObjectLayer MOVING     = 1;
    static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
}

class ObjectLayerPairFilterImpl : public JPH::ObjectLayerPairFilter
{
public:
    bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override
    {
        switch (inObject1)
        {
        case Layers::NON_MOVING:
            return inObject2 == Layers::MOVING; // Non moving only collides with moving
        case Layers::MOVING:
            return true; // Moving collides with everything
        default:
            JPH_ASSERT(false);
            return false;
        }
    }
};

namespace BroadPhaseLayers
{
    static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
    static constexpr JPH::BroadPhaseLayer MOVING(1);
    static constexpr JPH::uint            NUM_LAYERS(2);
}

class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface
{
public:
    BPLayerInterfaceImpl()
    {
        // Mapping table from object layer to broad phase layer
        mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
        mObjectToBroadPhase[Layers::MOVING]     = BroadPhaseLayers::MOVING;
    }

    JPH::uint GetNumBroadPhaseLayers() const override
    {
        return BroadPhaseLayers::NUM_LAYERS;
    }

    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override
    {
        JPH_ASSERT(inLayer < Layers::NUM_LAYERS);
        return mObjectToBroadPhase[inLayer];
    }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char *GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override
    {
        switch ((JPH::BroadPhaseLayer::Type)inLayer)
        {
        case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::NON_MOVING:
            return "NON_MOVING";
        case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::MOVING:
            return "MOVING";
        default:
            JPH_ASSERT(false);
            return "INVALID";
        }
    }
#endif

private:
    JPH::BroadPhaseLayer mObjectToBroadPhase[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseLayerFilterImpl : public JPH::ObjectVsBroadPhaseLayerFilter
{
public:
    bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override
    {
        switch (inLayer1)
        {
        case Layers::NON_MOVING:
            return inLayer2 == BroadPhaseLayers::MOVING; // Non moving only collides with moving
        case Layers::MOVING:
            return true; // Moving collides with everything
        default:
            JPH_ASSERT(false);
            return false;
        }
    }
};


class MyContactListener : public JPH::ContactListener
{
public:
    JPH::ValidateResult OnContactValidate(const JPH::Body &, const JPH::Body &, JPH::RVec3Arg, const JPH::CollideShapeResult &) override
    {
        return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
    }

    void OnContactAdded(const JPH::Body &, const JPH::Body &, const JPH::ContactManifold &, JPH::ContactSettings &) override {}
    void OnContactPersisted(const JPH::Body &, const JPH::Body &, const JPH::ContactManifold &, JPH::ContactSettings &) override {}
    void OnContactRemoved(const JPH::SubShapeIDPair &) override {}
};

class MyBodyActivationListener : public JPH::BodyActivationListener
{
public:
    void OnBodyActivated(const JPH::BodyID &, uint64_t) override {}
    void OnBodyDeactivated(const JPH::BodyID &, uint64_t) override {}
};

struct BodySettings
{
    deimos::Vec3f pos{0, 0, 0};
    deimos::Quat  orientation{0, 0, 0, 1}; // x, y, z, w
    deimos::Vec3f linear_velocity{0, 0, 0};
    deimos::Vec3f angular_velocity{0, 0, 0};

    float         mass{-1.0f};
    float         linear_damping{0.01f};   // Jolt's default;
    float         angular_damping{0.01f};
    float         friction{0.5f};
    float         restitution{0.5f};
};

class PhysicsWorld
{
public:
    PhysicsWorld();
    ~PhysicsWorld();

    PhysicsWorld(const PhysicsWorld &)            = delete;
    PhysicsWorld &operator=(const PhysicsWorld &) = delete;

    // width/height/depth are FULL extents (halved internally for Jolt).
    //JPH::BodyID addBox(float width, float height, float depth,bool isStatic, const BodySettings &settings);
    //JPH::BodyID addSphere(float radius, bool isStatic, const BodySettings &settings);

    BodyHandle createBody(
        const ColliderDesc  &collider,
        const deimos::Vec3f &pos,
        const deimos::Quat  &rot,
        const PhysicsDesc   &desc,
        std::uint64_t        userData = 0);

    void destroyBody(BodyHandle handle);

    void update(float delta);

    deimos::Transform getBodyTransform(BodyHandle id) const;
    JPH::BodyInterface *getBodyInterface() const { return m_body_interface; }

    // Bodies in creation order, so callers can match them with their shapes.
    const std::vector<JPH::BodyID> &getBodies() const { return m_bodies; }

private:
    std::shared_ptr<JPH::TempAllocatorImpl>            m_temp_allocator;
    std::shared_ptr<JPH::JobSystemThreadPool>          m_job_system;
    std::shared_ptr<BPLayerInterfaceImpl>              m_bp_layer_interface;
    std::shared_ptr<ObjectVsBroadPhaseLayerFilterImpl> m_object_vs_bp_layer_filter;
    std::shared_ptr<ObjectLayerPairFilterImpl>         m_object_vs_object_layer_filter;
    std::shared_ptr<MyBodyActivationListener>          m_body_activation_listener;
    std::shared_ptr<MyContactListener>                 m_contact_listener;
    std::shared_ptr<JPH::PhysicsSystem>                m_physics_system;

    JPH::BodyInterface *m_body_interface = nullptr; // owned by m_physics_system

    std::uint32_t m_maxBodies;
    std::uint32_t m_NumBodyMutexes;
    std::uint32_t m_maxBodyPairs;
    std::uint32_t m_maxContactConstraints;

    std::vector<JPH::BodyID> m_bodies;
    bool                     m_needsBroadPhaseOptimize = false;

};

#endif