#ifndef MESH_HXX
#define MESH_HXX

#include "../../renderer/headers/vertex.hxx"
#include "../../renderer/headers/material.hxx"

#include "../../external/fastgltf/include/fastgltf/core.hpp"
#include "../../external/fastgltf/include/fastgltf/types.hpp"
#include "../../external/fastgltf/include/fastgltf/tools.hpp"

struct Primitive
{
    std::vector<Vertex3D> vertices;
    std::vector<uint32_t> indices;
};

class Mesh
{
public:
    Mesh(const std::vector<Primitive> &primitives)
        : data(primitives) {}

    ~Mesh() = default;

private:
    std::vector<Primitive> data;
};
class Model
{
public:
    Model(std::filesystem::path &path);
    ~Model() = default;

private:
    Primitive loadPrimitive(const fastgltf::Asset &, fastgltf::Primitive &);
    Mesh loadMesh(const fastgltf::Asset &, fastgltf::Mesh &);
    Material loadMaterial(const fastgltf::Asset &, fastgltf::Material &);

    std::vector<Mesh> meshes;
};

#endif