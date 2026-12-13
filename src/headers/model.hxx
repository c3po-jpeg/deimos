#ifndef MODEL_HXX
#define MODEL_HXX

#include "../../animation/headers/clip.hxx"

#include "mesh.hxx"

#include <filesystem>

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

private:
    Core &m_core;

    std::vector<Mesh>         m_meshes;
    std::vector<MaterialId>   m_materials;
    std::vector<deimos::Clip> m_animationClips;
};

#endif
