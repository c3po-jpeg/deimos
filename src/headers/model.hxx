#ifndef MESH_HXX
#define MESH_HXX

#include "../../renderer/headers/material.hxx"
#include "../../renderer/headers/vertex.hxx"
#include "../../renderer/headers/buffer.hxx"
#include "../../renderer/headers/descriptors.hxx"

#include "../../animation/headers/clip.hxx"

#include "../../external/fastgltf/include/fastgltf/core.hpp"
#include "../../external/fastgltf/include/fastgltf/tools.hpp"
#include "../../external/fastgltf/include/fastgltf/types.hpp"

typedef size_t MaterialHandle;

struct MeshData
{
    std::vector<Vertex3D> vertices;
    std::vector<uint32_t> indices;
};

class Mesh
{
public:
    Mesh(Core &core, const MeshData &d, std::optional<MaterialDescriptor &> mat); // Buffer::create + uploadDeviceLocal
    Mesh(Mesh &&other) noexcept
        : m_core(other.m_core),
          m_vb(std::move(other.m_vb)),
          m_ib(std::move(other.m_ib)),
          m_nv(other.m_nv),
          m_ni(other.m_ni),
          m_material(std::move(other.m_material))
    {
        other.m_nv = 0;
        other.m_ni = 0;
    }
    Mesh &operator=(Mesh &&other) noexcept
    {
        if (this != &other)
        {
            m_vb = std::move(other.m_vb);
            m_ib = std::move(other.m_ib);
            m_nv = other.m_nv;
            m_ni = other.m_ni;
            m_material = other.m_material;

            other.m_nv = 0;
            other.m_ni = 0;
        }
        return *this;
    }

    ~Mesh() = default;

    VkBuffer vertexBuffer() const {return m_vb.get();}
    VkBuffer indexBuffer()  const {return m_ib.get();}
    uint32_t vertexCount()  const {return m_nv;}
    uint32_t indexCount()   const {return m_ni;}
    std::optional<MaterialDescriptor &> getMaterailHandle() const {return m_material;}

private:
    Core &m_core;
    Buffer m_vb, m_ib;
    uint32_t m_nv = 0, m_ni = 0;
    std::optional<MaterialDescriptor &> m_material = std::nullopt;
};

class Model
{
public:
    Model(Core &core);
    Model(Core &core, const std::filesystem::path &path);
    ~Model() = default;

    std::vector<Mesh> &getMeshes() { return m_meshes; }
    std::vector<MaterialDescriptor> &getMaterials() { return m_materials; }
    std::vector<Clip> &getAnimationClips() { return m_animationClips; }

private:
    Mesh loadMesh(Core &core, const fastgltf::Asset &, fastgltf::Primitive &);
    Material loadMaterial(fastgltf::Material &);

    Core &m_core;

    std::vector<Mesh> m_meshes;
    std::vector<MaterialDescriptor> m_materials;
    std::vector<Clip> m_animationClips;
};

#endif
