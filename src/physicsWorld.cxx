#include "headers/physicsWorld.hxx"

#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/RegisterTypes.h>

PhysicsWorld::PhysicsWorld()
    : m_temp_allocator(nullptr),
      m_job_system(nullptr),
      m_bp_layer_interface(nullptr),
      m_object_vs_bp_layer_filter(nullptr),
      m_object_vs_object_layer_filter(nullptr),
      m_physics_system(nullptr),
      m_body_activation_listener(nullptr),
      m_contact_listener(nullptr),
      m_body_interface(nullptr),
      m_maxBodies(1024),
      m_NumBodyMutexes(0),
      m_maxBodyPairs(1024),
      m_maxContactConstraints(1024)
{
    JPH::RegisterDefaultAllocator();

    JPH::Trace = TraceImpl;
    JPH_IF_ENABLE_ASSERTS(AssertFailed = AssertFailedImpl;)

    JPH::Factory::sInstance = new JPH::Factory();

    JPH::RegisterTypes();

    m_temp_allocator = std::make_shared<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
    m_job_system = std::make_shared<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::thread::hardware_concurrency() - 1);

    m_bp_layer_interface = std::make_shared<BPLayerInterfaceImpl>();
    m_object_vs_bp_layer_filter = std::make_shared<ObjectVsBroadPhaseLayerFilterImpl>();
    m_object_vs_object_layer_filter = std::make_shared<ObjectLayerPairFilterImpl>();

    m_physics_system = std::make_shared<JPH::PhysicsSystem>();
    m_physics_system->Init(m_maxBodies, m_NumBodyMutexes, m_maxBodyPairs, m_maxContactConstraints, *m_bp_layer_interface, *m_object_vs_bp_layer_filter, *m_object_vs_object_layer_filter);

    m_body_activation_listener = std::make_shared<MyBodyActivationListener>();
    m_physics_system->SetBodyActivationListener(m_body_activation_listener.get());

    m_contact_listener = std::make_shared<MyContactListener>();
    m_physics_system->SetContactListener(m_contact_listener.get());

    m_body_interface = std::make_shared<JPH::BodyInterface>(m_physics_system->GetBodyInterface());
}

void PhysicsWorld::createBody(const JPH::BodyCreationSettings &settings, bool activate)
{
    JPH::Body *body = m_body_interface->CreateBody(settings); // Note that if we run out of bodies this can return nullptr

    if (body != nullptr)
    {
        m_body_interface->AddBody(body->GetID(), activate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
        m_bodies.push_back(body->GetID());
    }
}

void PhysicsWorld::addStaticBox(float width, float height, float depth)
{
    JPH::BoxShapeSettings box_shape_settings(JPH::Vec3(width, height, depth));
    box_shape_settings.SetEmbedded();
    JPH::ShapeSettings::ShapeResult box_shape_result = box_shape_settings.Create();
    JPH::ShapeRefC box_shape = box_shape_result.Get();

    JPH::BodyCreationSettings box_settings(box_shape, JPH::RVec3(0.0f, 0.0f, 0.0f), JPH::Quat::sIdentity(), JPH::EMotionType::Static, Layers::NON_MOVING);

    this->createBody(box_settings, false);
}

PhysicsWorld::~PhysicsWorld()
{
    for (const auto &bodyID : m_bodies)
    {
        m_body_interface->RemoveBody(bodyID);
        m_body_interface->DestroyBody(bodyID);
    }
    m_bodies.clear();

    JPH::UnregisterTypes();

    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;
}