#include "headers/physicsWorld.hxx"

#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/RegisterTypes.h>

#include <algorithm>
#include <stdexcept>
#include <string>

PhysicsWorld::PhysicsWorld()
    : m_maxBodies(1024),
      m_NumBodyMutexes(0), // 0 = let Jolt pick
      m_maxBodyPairs(4096),
      m_maxContactConstraints(4096)
{
    JPH::RegisterDefaultAllocator();

    JPH::Trace = TraceImpl;
    JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = AssertFailedImpl;)

    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();

    m_temp_allocator = std::make_shared<JPH::TempAllocatorImpl>(10 * 1024 * 1024);

    // hardware_concurrency() is unsigned and may return 0, so guard BEFORE subtracting.
    const unsigned hc = std::thread::hardware_concurrency();
    const int threads = static_cast<int>(hc > 1 ? hc - 1 : 1);
    m_job_system       = std::make_shared<JPH::JobSystemThreadPool>(
        JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, threads);

    m_bp_layer_interface            = std::make_shared<BPLayerInterfaceImpl>();
    m_object_vs_bp_layer_filter     = std::make_shared<ObjectVsBroadPhaseLayerFilterImpl>();
    m_object_vs_object_layer_filter = std::make_shared<ObjectLayerPairFilterImpl>();

    m_body_activation_listener = std::make_shared<MyBodyActivationListener>();
    m_contact_listener         = std::make_shared<MyContactListener>();

    m_physics_system = std::make_shared<JPH::PhysicsSystem>();
    m_physics_system->Init(
        m_maxBodies, m_NumBodyMutexes, m_maxBodyPairs, m_maxContactConstraints,
        *m_bp_layer_interface, *m_object_vs_bp_layer_filter, *m_object_vs_object_layer_filter);

    m_physics_system->SetBodyActivationListener(m_body_activation_listener.get());
    m_physics_system->SetContactListener(m_contact_listener.get());

    m_body_interface = &m_physics_system->GetBodyInterface();
}

PhysicsWorld::~PhysicsWorld()
{
    for (const auto &bodyID : m_bodies)
    {
        m_body_interface->RemoveBody(bodyID);
        m_body_interface->DestroyBody(bodyID);
    }
    m_bodies.clear();

    m_body_interface = nullptr;
    m_physics_system.reset();

    JPH::UnregisterTypes();

    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;
}

namespace
{
    constexpr float kConvexRadius =  0.05f;

    JPH::ShapeRefC finishShape(const JPH::ShapeSettings &settings)
    {
        JPH::ShapeSettings::ShapeResult result = settings.Create();

        if(result.HasError())
            throw std::runtime_error(std::string("PhysicsWorld: shape creation failed") + result.GetError().c_str());
        
        return result.Get();
    }

    JPH::ShapeRefC buildShape(const BoxCollider &b)
    {
        const float minHalf = std::min({b.halfExtents.x, b.halfExtents.y, b.halfExtents.z});
        if (minHalf <= 0.0f)
            throw std::invalid_argument("PhysicsWorld: box collider needs positive half extents");
        
        JPH::BoxShapeSettings settings(
            JPH::Vec3(b.halfExtents.x, b.halfExtents.y, b.halfExtents.z),
            std::min(kConvexRadius, minHalf));
        settings.SetEmbedded();

        return finishShape(settings);
    }

    JPH::ShapeRefC buildShape(const SphereCollider &s)
    {
        if(s.radius <= 0.0f)
            throw std::invalid_argument("PhysicsWorld: sphere collider needs a positive radius");
        
        JPH::SphereShapeSettings settings(s.radius);
        settings.SetEmbedded();

        return finishShape(settings);
    }

    inline BodyHandle  toHandle(JPH::BodyID id) { return id.GetIndexAndSequenceNumber(); }
    inline JPH::BodyID toBodyID(BodyHandle h)   { return JPH::BodyID(h); }
}

BodyHandle PhysicsWorld::createBody(
    const ColliderDesc  &collider,
    const deimos::Vec3f &pos,
    const deimos::Quat  &rot,
    const PhysicsDesc   &desc,
    std::uint64_t        userData)
{
    if (desc.kind == BodyKind::None)
        throw std::invalid_argument("PhysicsWorld::createBody called with BodyKind::None");

    const bool isStatic = (desc.kind == BodyKind::Static);

    JPH::ShapeRefC shape = std::visit([](const auto &c) { return buildShape(c); }, collider);

    const JPH::RVec3 position(pos.x, pos.y, pos.z);
    const JPH::Quat  orientation = JPH::Quat(rot.x, rot.y, rot.z, rot.s).Normalized();

    JPH::BodyCreationSettings bodySettings(
        shape, position, orientation,
        isStatic ? JPH::EMotionType::Static : JPH::EMotionType::Dynamic,
        isStatic ? Layers::NON_MOVING : Layers::MOVING);

    if (!isStatic && desc.mass > 0.0f)
    {
        bodySettings.mOverrideMassProperties       = JPH::EOverrideMassProperties::CalculateInertia;
        bodySettings.mMassPropertiesOverride.mMass = desc.mass;
    }
    bodySettings.mFriction    = desc.friction;
    bodySettings.mRestitution = desc.restitution;
    bodySettings.mUserData    = userData;

    if (!isStatic)
    {
        bodySettings.mLinearVelocity  = JPH::Vec3(desc.linearVelocity.x,  desc.linearVelocity.y,  desc.linearVelocity.z);
        bodySettings.mAngularVelocity = JPH::Vec3(desc.angularVelocity.x, desc.angularVelocity.y, desc.angularVelocity.z);
        bodySettings.mLinearDamping   = desc.linearDamping;
        bodySettings.mAngularDamping  = desc.angularDamping;
    }

    JPH::Body *body = m_body_interface->CreateBody(bodySettings);
    if (body == nullptr)
        throw std::runtime_error("PhysicsWorld: out of bodies (raise m_maxBodies)");

    const JPH::BodyID id = body->GetID();
    m_body_interface->AddBody(id, isStatic ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
    m_bodies.push_back(id);
    m_needsBroadPhaseOptimize = true;
    return toHandle(id);
}

void PhysicsWorld::destroyBody(BodyHandle handle)
{
    const JPH::BodyID id = toBodyID(handle);

    auto it = std::find(m_bodies.begin(), m_bodies.end(), id);
    if (it == m_bodies.end())
        return; 

    m_body_interface->RemoveBody(id);
    m_body_interface->DestroyBody(id);

    *it = m_bodies.back(); // swap-erase: order of m_bodies does not matter any more
    m_bodies.pop_back();
}

void PhysicsWorld::update(float delta)
{
    // Jolt wants the broadphase optimized after sbodies are added in bulk.
    if (m_needsBroadPhaseOptimize)
    {
        m_physics_system->OptimizeBroadPhase();
        m_needsBroadPhaseOptimize = false;
    }

    // A long frame (window drag, breakpoint) would otherwise inject a huge step
    // and tunnel or explode the simulation.
    constexpr float maxStep = 1.0f / 30.0f;
    delta                   = std::clamp(delta, 0.0f, maxStep);

    m_physics_system->Update(delta, 1, m_temp_allocator.get(), m_job_system.get());
}

deimos::Transform PhysicsWorld::getBodyTransform(BodyHandle handle) const
{
    const JPH::BodyID id = toBodyID(handle);
    const JPH::RVec3 p = m_body_interface->GetPosition(id);
    const JPH::Quat q  = m_body_interface->GetRotation(id);

    return deimos::Transform(
        deimos::Vec3f(
            static_cast<float>(p.GetX()), 
            static_cast<float>(p.GetY()), 
            static_cast<float>(p.GetZ())),
        deimos::Quat{q.GetX(), q.GetY(), q.GetZ(), q.GetW()},
        deimos::Vec3f(1.0f));
}