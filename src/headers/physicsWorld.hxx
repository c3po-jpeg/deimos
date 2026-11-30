#ifndef PHYSICSWORLD_HXX
#define PHYSICSWORLD_HXX

#include <cstdint>
#include <memory>

namespace JPH
{
    class TempAllocatorImpl;
    class JobSystemThreadPool;
    class BPLayerInterfaceImpl;
    class ObjectVsBroadPhaseLayerFilterImpl;
    class ObjectLayerPairFilterImpl;
    class PhysicsSystem;
}

class PhysicsWorld
{

public:
    PhysicsWorld();
    ~PhysicsWorld();

private:
    std::shared_ptr<JPH::TempAllocatorImpl>                 m_temp_allocator;
    std::shared_ptr<JPH::JobSystemThreadPool>               m_job_system;
    std::shared_ptr<JPH::BPLayerInterfaceImpl>              m_bp_layer_interface;
    std::shared_ptr<JPH::ObjectVsBroadPhaseLayerFilterImpl> m_object_vs_bp_layer_filter;
    std::shared_ptr<JPH::ObjectLayerPairFilterImpl>         m_object_vs_object_layer_filter;
    std::shared_ptr<JPH::PhysicsSystem>                     m_physics_system;

    std::uint32_t m_maxBodies;
    std::uint32_t m_NumBodyMutexes;
    std::uint32_t m_maxBodyPairs;
    std::uint32_t m_maxContactConstraints;



};

#endif