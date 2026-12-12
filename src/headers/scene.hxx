#ifndef SCENE_HXX
#define SCENE_HXX

#include <vector>
#include <memory>

#include "../../renderer/headers/ubo.hxx"
#include "../../renderer/headers/material.hxx"
#include "entity.hxx"

class  Camera;
class  PhysicsWorld;
class  Core;
class  Shape;
struct RigidBody;

class Scene
{
public:
    Scene(Core &core, int windowWidth, int windowHeight);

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
    const std::vector<struct Drawable> &getDrawables() const;

    // ---- Physics --------------------------------------------------------
    PhysicsWorld &getPhysicsWorld() { return *m_physicsWorld; }

    Entity spawn(class std::shared_ptr<class Model>, Vector3f pos);

    // ---- Scene setup (called before run()) --------- -----
    void addBox(float x, float y,  float z, float width, float height, float depth,const Material &material, float mass = 1.0f, bool isStatic = false);
    void addCubeSphere(float x, float y, float z, float radius = 0.6f, int subDivisions = 3,const Material &material = Material::rubber({1.0f, 1.0f, 1.0f}), float mass = 1.0f, bool isStatic = false);
    void addIcoSphere(float x, float y, float z, float radius = 0.6f, int subDivisions = 3, const Material &material = Material::stone({1.0f, 0.2f, 0.1f}), float mass = 1.0f, bool isStatic = false);

private:
    Core &m_core;

    // Core components
    std::unique_ptr<Camera>       m_camera;
    std::unique_ptr<PhysicsWorld> m_physicsWorld;

    std::vector<Entity>    m_models;
    //std::vector<bool>      m_shapeIsStatic; // parallel to m_shapes, true if shape is static

    // Cached drawables
    mutable std::vector<struct RenderJob> m_cachedDrawables;
    mutable bool                          m_drawablesDirty = true;

    // Lighting
    LightUBO m_light;

    // Helpers
    void initializeCamera(int windowWidth, int windowHeight);
    void initializePhysics();
    void initializeLight();
    void syncRenderables();
    void rebuildDrawables() const;
};

#endif
