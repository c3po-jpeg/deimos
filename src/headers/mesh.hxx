#ifndef MESH_HXX
#define MESH_HXX

#include "../../renderer/headers/material.hxx"
#include "../../renderer/headers/buffer.hxx"

#include "../../renderer/headers/vertex.hxx"
#include "../../renderer/headers/materialpool.hxx"

struct MeshData
{
    std::vector<Vertex3D> vertices;
    std::vector<uint32_t> indices;
};

namespace PrimitiveGenerator
{
    MeshData generateBox(
        float size = 1.0f, 
        std::optional<deimos::Color3f> color = std::nullopt);
    MeshData generateCubeSphere(
        float    radius       = 0.5f,
        int      subdivisions = 3,
        std::optional<deimos::Color3f> color   = std::nullopt);
    MeshData generateIcoSphere(
        float    radius       = 0.5f,
        int      subdivisions = 3,
        deimos::Vec3f color   = {0.8f, 0.1f, 0.2f});
    MeshData generatePlane(
        float    size        = 10.0f,
        deimos::Vec3f color  = {0.4f, 0.45f, 0.4f},
        float    tileUV      = 1.0f);
}

class Mesh
{
public:
    Mesh(Core &core, const MeshData &d, MaterialId material = DEFAULT_MATERIAL); // Buffer::create + uploadDeviceLocal
    Mesh(Mesh &&) noexcept            = default;
    Mesh &operator=(Mesh &&) noexcept = default;
    Mesh(const Mesh &)                = delete;
    Mesh &operator=(const Mesh &)     = delete;

    VkBuffer   vertexBuffer() const {return m_vb.get();}
    VkBuffer   indexBuffer()  const {return m_ib.get();}
    uint32_t   vertexCount()  const {return m_nv;}
    uint32_t   indexCount()   const {return m_ni;}
    MaterialId material()     const {return m_material;}

private:
    Core      &m_core;
    Buffer     m_vb, m_ib;
    uint32_t   m_nv = 0, m_ni = 0;
    MaterialId m_material = DEFAULT_MATERIAL;
};

#endif