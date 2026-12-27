#ifndef MESH_HXX
#define MESH_HXX

#include "../../renderer/headers/material.hxx"
#include "../../renderer/headers/buffer.hxx"

#include "../../renderer/headers/vertex.hxx"
#include "../../renderer/headers/materialpool.hxx"

#include "../../math/headers/transform.hxx"

#include <cfloat>
#include <algorithm>

struct MeshData
{
    std::vector<Vertex3D>   vertices;
    std::vector<uint32_t>   indices;
    std::vector<SkinVertex> skin;
};

struct AABB
{
    deimos::Vec3f min{ FLT_MAX,  FLT_MAX,  FLT_MAX};
    deimos::Vec3f max{-FLT_MAX, -FLT_MAX, -FLT_MAX};

    void expand(const deimos::Vec3f &p)
    {
        min = deimos::Vec3f(
            std::min(p.x, min.x),
            std::min(p.y, min.y),
            std::min(p.z, min.z));
        
        max = deimos::Vec3f(
            std::max(p.x, max.x),
            std::max(p.y, max.y),
            std::max(p.z, max.z));
    }

    deimos::Vec3f center() const { return (min + max) * 0.5f;}
    deimos::Vec3f size()   const { return max - min; }

    float scaleFactor() const 
    {
        const auto  ext     = this->size();
        const float longest = std::max({ext.x, ext.y, ext.z});

        return 1.0f / longest;
    }

    AABB normalize() const
    {
        float               s  = this->scaleFactor();
        const deimos::Vec3f c  = this-> center();

        return AABB{
            .min = (this->min - c) * s,
            .max = (this->max - c) * s
        }; 
    }

    deimos::Mat4x4 normalizationMat() const
    {
        float               s  = this->scaleFactor();
        const deimos::Vec3f c  = this-> center();

        return deimos::Transform(
        -1.0 * c * s, 
        deimos::Quat(),
        deimos::Vec3f(s)).toMat4x4();
    }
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
    VkBuffer   skinBuffer()   const {return m_skin.get();} // null if rigid 
    uint32_t   vertexCount()  const {return m_nv;}
    uint32_t   indexCount()   const {return m_ni;}
    MaterialId material()     const {return m_material;}

private:
    Core      &m_core;
    Buffer     m_vb, m_ib, m_skin;
    uint32_t   m_nv = 0, m_ni = 0;
    MaterialId m_material = DEFAULT_MATERIAL;
};

#endif