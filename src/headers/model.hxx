#ifndef MESH_HXX
#define MESH_HXX

#include "../../renderer/headers/material.hxx"
#include "../../renderer/headers/vertex.hxx"

#include "../../animation/headers/clip.hxx"

#include "../../external/fastgltf/include/fastgltf/core.hpp"
#include "../../external/fastgltf/include/fastgltf/tools.hpp"
#include "../../external/fastgltf/include/fastgltf/types.hpp"

struct MeshData
{
    std::vector<Vertex3D> vertices;
    std::vector<uint32_t> indices;
};

class Mesh
{
public:
    Mesh(const MeshData &d) : data(d) {}

    ~Mesh() = default;

private:
    MeshData data;
};
class Model
{
public:
    Model(std::filesystem::path &path);
    ~Model() = default;

private:
    Mesh loadMesh(const fastgltf::Asset &, fastgltf::Primitive &);
    Material loadMaterial(fastgltf::Material &);

    std::vector<Mesh> m_meshes;
    std::vector<Material> m_materials;
    std::vector<Clip> m_animationClips;
};

#endif
