#ifndef MODEL_HXX
#define MODEL_HXX

#include "../../animation/headers/clip.hxx"

#include "mesh.hxx"

#include <filesystem>

struct Node{
    std::string             name{};
    std::vector<uint32_t>   children;
    std::optional<uint32_t> parent    = std::nullopt;
    std::optional<uint32_t> meshIndex = std::nullopt;
    std::optional<uint32_t> skinIndex = std::nullopt;
    deimos::Mat4x4          transform = deimos::Mat4x4::identity();
};

class Model
{
public:
    Model(Core &core);
    // one mesh model
    Model(Core &core, const MeshData &data, MaterialId material = DEFAULT_MATERIAL);
    Model(Core &core, MaterialPool &pool, const std::filesystem::path &path);
    ~Model() = default;

    const std::vector<Mesh>       &getMeshes()        const { return m_meshes; }
    const std::vector<MaterialId> &getMaterials()     const { return m_materials; }
    std::vector<deimos::Clip>     &getAnimationClips()      { return m_animationClips; }

    const AABB& bounds() const { return m_bounds; }

private:
    Core &m_core;
    AABB m_bounds;

    std::vector<Node>         m_nodes;
    std::vector<Mesh>         m_meshes;
    std::vector<MaterialId>   m_materials;
    std::vector<deimos::Clip> m_animationClips;
};

#endif
