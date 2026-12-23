#ifndef SCENE_HXX
#define SCENE_HXX

#include <vector>
#include <memory>
#include <variant>
#include <filesystem>

#include "../../renderer/headers/ubo.hxx"
#include "../../renderer/headers/material.hxx"
#include "entity.hxx"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>

class  Camera;
class  PhysicsWorld;
class  Core;
class  MetrialPool;
class  Shape;
struct RigidBody;

struct BoxDesc    { deimos::Vec3f size{1.0f, 1.0f, 1.0f}; };
struct SphereDesc { float radius = 0.5f; int subdivisions = 32; };
struct ModelDesc  { std::filesystem::path path; float size = 1.0f; };

using ShapeDesc = std::variant<BoxDesc, SphereDesc, ModelDesc>;

struct BuiltShape
{
    std::unique_ptr<Model> model;
    ColliderDesc           collider;
    deimos::Vec3f          scale{1, 1, 1};
};

struct SpawnDesc
{
    ShapeDesc                      shape;
    Material                       material{};
    std::optional<deimos::Color3f> col = std::nullopt;
    deimos::Vec3f                  position{0, 0, 0};
    deimos::Quat                   rotation{0, 0, 0, 1};
    PhysicsDesc                    physics{};
};

class Scene
{
public:
    Scene(Core &core,MaterialPool &pool, int windowWidth, int windowHeight);

    // Non-copyable, non-movable
    Scene(const Scene &)            = delete;
    Scene &operator=(const Scene &) = delete;

    ~Scene();

    /**
     * Update the scene (physics, objects, etc.) for the given delta time.
     */
    void update(float deltaTime, float aspect);

    /**
     * Handle camera input (mouse and keyboard).
     */
    void handleInput(float deltaTime, const bool *keys, int mouseX, int mouseY);

    // ---- Accessors for rendering ----------------------------------------

    const Camera &getCamera() const { return *m_camera; }
    
    const LightUBO &getLight() const { return m_light; }
    
    // Get all drawable objects
    const std::vector<struct RenderJob> &getDrawables() const;

    PhysicsWorld &getPhysicsWorld() { return *m_physicsWorld; }

    void spawn(const SpawnDesc &d);

private:
    Core         &m_core;
    MaterialPool &m_material;
    
    // Core components
    std::unique_ptr<Camera>       m_camera;
    std::unique_ptr<PhysicsWorld> m_physicsWorld;

    std::vector<Entity>           m_entities;

    // Cached drawables
    mutable std::vector<struct RenderJob> m_cachedDrawables;
    mutable bool                          m_drawablesDirty = true;

    // Lighting
    LightUBO m_light;

    // Helpers
    BuiltShape build(const BoxDesc &b, std::optional<deimos::Color3f> col, MaterialId mat);
    BuiltShape build(const SphereDesc &b, std::optional<deimos::Color3f> col, MaterialId mat);
    BuiltShape build(const ModelDesc &m, std::optional<deimos::Color3f>, MaterialId);

    void initializeCamera(int windowWidth, int windowHeight);
    void initializePhysics();
    void initializeLight();
    void syncRenderables();
    void rebuildDrawables() const;
};

#endif
