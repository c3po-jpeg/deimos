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
    const unsigned hc      = std::thread::hardware_concurrency();
    const int      threads = static_cast<int>(hc > 1 ? hc - 1 : 1);
    m_job_system = std::make_shared<JPH::JobSystemThreadPool>(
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

    // The system must die before the Factory is deleted and types unregistered.
    // (Members are otherwise destroyed *after* this body runs.)
    m_body_interface = nullptr;
    m_physics_system.reset();

    JPH::UnregisterTypes();

    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;
}

// =============================================================================
// Body creation
// =============================================================================

JPH::BodyID PhysicsWorld::createBody(
    const JPH::ShapeSettings &shapeSettings,
    const BodySettings       &settings,
    bool                      isStatic)
{
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    if (shapeResult.HasError())
    {
        throw std::runtime_error(std::string("PhysicsWorld: shape creation failed: ") + shapeResult.GetError().c_str());
    }
    JPH::ShapeRefC shape = shapeResult.Get();

    const JPH::RVec3 position(settings.pos.x, settings.pos.y, settings.pos.z);
    const JPH::Quat  orientation = JPH::Quat(
        settings.orientation.x,
        settings.orientation.y,
        settings.orientation.z,
        settings.orientation.s).Normalized();

    JPH::BodyCreationSettings bodySettings(
        shape, position, orientation,
        isStatic ? JPH::EMotionType::Static : JPH::EMotionType::Dynamic,
        isStatic ? Layers::NON_MOVING       : Layers::MOVING);

    bodySettings.mFriction    = settings.friction;
    bodySettings.mRestitution = settings.restitution;

    if (!isStatic)
    {
        bodySettings.mLinearVelocity  = JPH::Vec3(settings.linear_velocity.x, settings.linear_velocity.y, settings.linear_velocity.z);
        bodySettings.mAngularVelocity = JPH::Vec3(settings.angular_velocity.x, settings.angular_velocity.y, settings.angular_velocity.z);
        bodySettings.mLinearDamping   = settings.linear_damping;
        bodySettings.mAngularDamping  = settings.angular_damping;
    }

    JPH::Body *body = m_body_interface->CreateBody(bodySettings);
    if (body == nullptr)
    {
        throw std::runtime_error("PhysicsWorld: out of bodies (raise m_maxBodies)");
    }

    const JPH::BodyID id = body->GetID();
    m_body_interface->AddBody(id, isStatic ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
    m_bodies.push_back(id);
    m_needsBroadPhaseOptimize = true;
    return id;
}

JPH::BodyID PhysicsWorld::addStaticBox(float width, float height, float depth, const BodySettings &settings)
{
    JPH::BoxShapeSettings shapeSettings(JPH::Vec3(width * 0.5f, height * 0.5f, depth * 0.5f));
    shapeSettings.SetEmbedded(); // lives on the stack
    return createBody(shapeSettings, settings, true);
}

JPH::BodyID PhysicsWorld::addMovingBox(float width, float height, float depth, const BodySettings &settings)
{
    JPH::BoxShapeSettings shapeSettings(JPH::Vec3(width * 0.5f, height * 0.5f, depth * 0.5f));
    shapeSettings.SetEmbedded();
    return createBody(shapeSettings, settings, false);
}

JPH::BodyID PhysicsWorld::addStaticSphere(float radius, const BodySettings &settings)
{
    JPH::SphereShapeSettings shapeSettings(radius);
    shapeSettings.SetEmbedded();
    return createBody(shapeSettings, settings, true);
}

JPH::BodyID PhysicsWorld::addMovingSphere(float radius, const BodySettings &settings)
{
    JPH::SphereShapeSettings shapeSettings(radius);
    shapeSettings.SetEmbedded();
    return createBody(shapeSettings, settings, false);
}

// =============================================================================
// Simulation
// =============================================================================

void PhysicsWorld::update(float delta)
{
    // Jolt wants the broadphase optimized after bodies are added in bulk.
    if (m_needsBroadPhaseOptimize)
    {
        m_physics_system->OptimizeBroadPhase();
        m_needsBroadPhaseOptimize = false;
    }

    // A long frame (window drag, breakpoint) would otherwise inject a huge step
    // and tunnel or explode the simulation.
    constexpr float maxStep = 1.0f / 30.0f;
    delta = std::clamp(delta, 0.0f, maxStep);

    m_physics_system->Update(delta, 1, m_temp_allocator.get(), m_job_system.get());
}

BodyTransform PhysicsWorld::getBodyTransform(JPH::BodyID id) const
{
    const JPH::RVec3 p = m_body_interface->GetPosition(id);
    const JPH::Quat  q = m_body_interface->GetRotation(id);

    return BodyTransform{
        Vector3f(static_cast<float>(p.GetX()), static_cast<float>(p.GetY()), static_cast<float>(p.GetZ())),
        Quat{q.GetX(), q.GetY(), q.GetZ(), q.GetW()}};
}