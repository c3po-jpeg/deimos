#include "headers/scene.hxx"
#include "headers/camera.hxx"
#include "headers/physicsWorld.hxx"
#include "headers/model.hxx"

#include "../renderer/headers/core.hxx"
#include "../renderer/headers/drawable.hxx"

Scene::Scene(Core &core, MaterialPool &pool, int windowWidth, int windowHeight)
    : m_core(core), m_material(pool)
{
    initializeCamera(windowWidth, windowHeight);
    initializePhysics();
    initializeLight();
}

Scene::~Scene() = default;

void Scene::initializeCamera(int windowWidth, int windowHeight)
{
    m_camera = std::make_unique<Camera>(
        deimos::Vec3f(-6.0f, 15.0f, 15.0f),
        -60.0f,
        -45.0f,
        deimos::Vec3f(0.0f, 1.0f, 0.0f),
        45.0f,
        static_cast<float>(windowWidth) / static_cast<float>(windowHeight));
}

void Scene::initializePhysics()
{
    m_physicsWorld = std::make_unique<PhysicsWorld>();
}

void Scene::initializeLight()
{
    m_light.direction = {0.6f, -1.0f, -0.4f, 0.0f}; // angled sun
    m_light.color     = {1.0f, 0.95f, 0.85f, 2.0f}; // warm white
    m_light.ambient   = {0.1f,  0.1f, 0.15f, 0.0f}; // cool ambient
}

BuiltShape Scene::build(const BoxDesc &b, std::optional<deimos::Color3f> col, MaterialId mat)
{
    auto box           = PrimitiveGenerator::generateBox(0.5f, col);
    auto model         = std::make_unique<Model>(m_core, box, mat);
    deimos::Vec3f half = b.size * 0.5f;

    return BuiltShape{
        .model    = std::move(model), 
        .collider = BoxCollider{half},
        .scale    = b.size};
}

BuiltShape Scene::build(const SphereDesc &desc, std::optional<deimos::Color3f> col, MaterialId mat)
{
    auto sphere = PrimitiveGenerator::generateCubeSphere(1.0f, desc.subdivisions, col);
    auto model  = std::make_unique<Model>(m_core, sphere, mat);

    return BuiltShape{
        .model    = std::move(model), 
        .collider = SphereCollider{desc.radius},
        .scale    = deimos::Vec3f(desc.radius)};
}

BuiltShape Scene::build(const ModelDesc &m, std::optional<deimos::Color3f>, MaterialId/*unused: glTF brings its own*/)
{
    auto                model = std::make_unique<Model>(m_core, m_material, m.path);
    const deimos::Vec3f half  = model->bounds().normalize().size() *  0.5f * m.size;
    return BuiltShape{
        .model    = std::move(model), 
        .collider = BoxCollider{half},
        .scale    = deimos::Vec3f(m.size)};
}

void Scene::spawn(const SpawnDesc &d)
{
    MaterialId mat = m_material.create(d.material.toUBO(), d.material.texture);

    BuiltShape built = std::visit(
        [&](const auto &shape) { return this->build(shape, d.col, mat); }, d.shape);

    Entity e;
    e.model     = std::move(built.model);
    e.transform = deimos::Transform(
        d.position, 
        d.rotation, 
        built.scale);

    if (d.physics.kind != BodyKind::None)
    {
        // PhysicsWorld turns ColliderDesc into a Jolt shape (std::visit inside it).
        e.body    = m_physicsWorld->createBody(built.collider, d.position, d.rotation, d.physics);
        e.dynamic = (d.physics.kind == BodyKind::Dynamic);
    }

    m_entities.push_back(std::move(e));
}

void Scene::update(float deltaTime, float aspect)
{
    m_camera->setAspect(aspect);

    deimos::Vec3f camPos   = m_camera->getPosition();
    m_light.cameraPos = deimos::Vec4f(camPos.x, camPos.y, camPos.z, 1.0f);
    // Update physics
    m_physicsWorld->update(deltaTime);

    for (auto &e : m_entities)
        if (e.model)
            e.anim.update(*e.model, deltaTime);

    // Sync render state with physics bodies
    syncRenderables();
}

void Scene::handleInput(float deltaTime, const bool *keys, int mouseX, int mouseY)
{
    if (keys)
    {
        if (keys[SDL_SCANCODE_W])
            m_camera->processKeyboard(CameraMovement::Forward,  deltaTime);
        if (keys[SDL_SCANCODE_S])
            m_camera->processKeyboard(CameraMovement::Backward, deltaTime);
        if (keys[SDL_SCANCODE_A])
            m_camera->processKeyboard(CameraMovement::Left,     deltaTime);
        if (keys[SDL_SCANCODE_D])
            m_camera->processKeyboard(CameraMovement::Right,    deltaTime);
        if (keys[SDL_SCANCODE_E])
            m_camera->processKeyboard(CameraMovement::Up,       deltaTime);
        if (keys[SDL_SCANCODE_Q])
            m_camera->processKeyboard(CameraMovement::Down,     deltaTime);
    }

    if (mouseX != 0 || mouseY != 0)
    {
        m_camera->processMouse(static_cast<float>(mouseX), static_cast<float>(mouseY));
    }
}

void Scene::syncRenderables()
{
    for (auto &e : m_entities)
    {
        if (e.body.has_value() && e.dynamic)  // Skip static plane
        {
            const auto &transform = m_physicsWorld->getBodyTransform(e.body.value());
            e.translate(transform.translation);
            e.rotate(transform.orientation);
        }

    }

    m_drawablesDirty = true;
}

const std::vector<RenderJob> &Scene::getDrawables() const
{
    if (m_drawablesDirty)
    {
        rebuildDrawables();
        m_drawablesDirty = false;
    }
    return m_cachedDrawables;
}

void Scene::rebuildDrawables() const
{
    m_cachedDrawables.clear();

    // Add all shapes in order
    for (const auto &e : m_entities)
    {
        e.collect(m_cachedDrawables);
    }
}
