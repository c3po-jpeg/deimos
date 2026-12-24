#include "headers/model.hxx"

#include <iostream>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>

namespace
{
    void generateNormals(MeshData &m)
    {
        for (auto &v : m.vertices)
            v.normal = deimos::Vec3f(0.0f, 0.0f, 0.0f);

        for (size_t i = 0; i + 2 < m.indices.size(); i += 3)
        {
            Vertex3D &a = m.vertices[m.indices[i + 0]];
            Vertex3D &b = m.vertices[m.indices[i + 1]];
            Vertex3D &c = m.vertices[m.indices[i + 2]];

            // not normalised on purpose: bigger triangles weigh more
            deimos::Vec3f n = cross(b.pos - a.pos, c.pos - a.pos);
            a.normal = a.normal + n;
            b.normal = b.normal + n;
            c.normal = c.normal + n;
        }

        for (auto &v : m.vertices)
        {
            const bool zero = v.normal.x == 0.0f && v.normal.y == 0.0f && v.normal.z == 0.0f;
            v.normal = zero ? deimos::Vec3f(0.0f, 1.0f, 0.0f) : v.normal.normalize();
        }
    }

    MeshData readPrimitive(const fastgltf::Asset &asset, fastgltf::Primitive &prim)
    {
        MeshData out;

        auto posIt = prim.findAttribute("POSITION");
        if (posIt == prim.attributes.end())
            throw std::runtime_error("gltf primitive has no POSITION attribute");

        const auto &posAcc = asset.accessors[posIt->accessorIndex];
        if (!posAcc.bufferViewIndex.has_value())
            throw std::runtime_error("POSITION accessor has no buffer view");

        out.vertices.assign(
            posAcc.count,
            Vertex3D{
                .pos    = {0.0f, 0.0f, 0.0f}, 
                .normal = {0.0f, 1.0f, 0.0f}, 
                .uv     = {0.0f, 0.0f}, 
                .col    = {1.0f, 1.0f, 1.0f}});

        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
            asset, posAcc,
            [&](fastgltf::math::fvec3 p, std::size_t i)
            { out.vertices[i].pos = deimos::Vec3f{p.x(), p.y(), p.z()}; });

        bool hasNormals = false;
        if (auto it = prim.findAttribute("NORMAL"); it != prim.attributes.end())
        {
            const auto &acc = asset.accessors[it->accessorIndex];
            if (acc.bufferViewIndex.has_value())
            {
                fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
                    asset, acc,
                    [&](fastgltf::math::fvec3 n, std::size_t i)
                    { out.vertices[i].normal = deimos::Vec3f{n.x(), n.y(), n.z()}; });
                hasNormals = true;
            }
        }

        if (auto it = prim.findAttribute("TEXCOORD_0"); it != prim.attributes.end())
        {
            const auto &acc = asset.accessors[it->accessorIndex];
            if (acc.bufferViewIndex.has_value())
                fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
                    asset, acc,
                    [&](fastgltf::math::fvec2 uv, std::size_t i)
                    { out.vertices[i].uv = deimos::Vec2f{uv.x(), uv.y()}; });
        }

        if (auto it = prim.findAttribute("COLOR_0"); it != prim.attributes.end())
        {
            const auto &acc = asset.accessors[it->accessorIndex];
            if (acc.bufferViewIndex.has_value())
            {
                if (acc.type == fastgltf::AccessorType::Vec4)
                    fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
                        asset, acc,
                        [&](fastgltf::math::fvec4 c, std::size_t i)
                        { out.vertices[i].col = deimos::Vec3f{c.x(), c.y(), c.z()}; });
                else
                    fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
                        asset, acc,
                        [&](fastgltf::math::fvec3 c, std::size_t i)
                        { out.vertices[i].col = deimos::Vec3f{c.x(), c.y(), c.z()}; });
            }
        }

        if (prim.indicesAccessor.has_value())
        {
            const auto &acc = asset.accessors[*prim.indicesAccessor];
            out.indices.resize(acc.count);
            fastgltf::iterateAccessorWithIndex<std::uint32_t>(
                asset, acc,
                [&](std::uint32_t v, std::size_t i)
                { out.indices[i] = v; });
        }

        if (!hasNormals && !out.indices.empty())
            generateNormals(out);

        return out;
    }

    Material readMaterial(const fastgltf::Material &material)
    {
        const auto &pbr = material.pbrData;
        return Material{
            .albedo    = deimos::Vec3f(pbr.baseColorFactor.x(), pbr.baseColorFactor.y(), pbr.baseColorFactor.z()),
            .roughness = pbr.roughnessFactor,
            .metallic  = pbr.metallicFactor,
        };
    }

    Node readNode(const fastgltf::Node &node)
    {
        std::vector<uint32_t> children;
        children.reserve(node.children.size());
        for(size_t child : node.children)
            children.push_back(static_cast<uint32_t>(child));

        auto transform = fastgltf::getTransformMatrix(node);
        deimos::Mat4x4 result{};
        for(size_t r = 0; r < 4; ++r)
        {
            for(size_t c = 0; c < 4; ++c)
            {
                result.rc[r][c] = transform[c][r];
            }
        }

        return Node{
            .name      = node.name,
            .children  = children,
            .parent    = std::nullopt,
            .meshIndex = node.meshIndex.transform([](size_t value){
                return static_cast<uint32_t>(value);
            }),

            .skinIndex = node.skinIndex.transform([](size_t value){
                return static_cast<uint32_t>(value);
            }),

            .transform = result,
        };
    }

    /* deimos::Clip readClip(const fastgltf::Asset asset, const fastgltf::Animation &animation)
    {

    } */
}

Model::Model(Core &core)
    : m_core(core) {}

Model::Model(Core &core, const MeshData &data, MaterialId material)
    : m_core(core)
{
    for (const auto &v : data.vertices)
        m_bounds.expand(v.pos);
    
    m_meshes.emplace_back(core, data, material);
    m_materials.push_back(material);
}

Model::Model(Core &core, MaterialPool &pool, const std::filesystem::path &path)
    : m_core(core)
{
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error("File does not exist: " + path.string());
    }

    if constexpr (std::is_same_v<std::filesystem::path::value_type, wchar_t>)
    {
        std::wcout << "Loading " << path << '\n';
    }
    else
    {
        std::cout << "Loading " << path << '\n';
    }

    static constexpr auto supportedExtensions =
        fastgltf::Extensions::KHR_mesh_quantization |
        fastgltf::Extensions::KHR_texture_transform |
        fastgltf::Extensions::KHR_materials_variants;

    fastgltf::Parser parser(supportedExtensions);

    constexpr auto gltfOptions =
        fastgltf::Options::AllowDouble |
        fastgltf::Options::LoadExternalBuffers |
        fastgltf::Options::LoadExternalImages |
        fastgltf::Options::GenerateMeshIndices;

    auto gltfFile = fastgltf::MappedGltfFile::FromPath(path);
    if (!bool(gltfFile))
        throw std::runtime_error(
            "Failed to open glTF file: " + std::string(fastgltf::getErrorMessage(gltfFile.error())));

    auto expected = parser.loadGltf(gltfFile.get(), path.parent_path(), gltfOptions);
    if (expected.error() != fastgltf::Error::None)
        throw std::runtime_error(
            "Failed to load glTF: " + std::string(fastgltf::getErrorMessage(expected.error())));

    fastgltf::Asset &asset = expected.get();

    std::vector<MeshData>   meshes;
    std::vector<MaterialId> materials;

    m_materials.reserve(asset.materials.size());
    for (auto &gm : asset.materials)
        m_materials.push_back(pool.create(readMaterial(gm).toUBO()));

    for (auto &gm : asset.meshes)
    {
        for (auto &prim : gm.primitives)
        {
            if (prim.type != fastgltf::PrimitiveType::Triangles)
                continue; // lines / points are not supported yet

            MaterialId mat = DEFAULT_MATERIAL;
            if (prim.materialIndex.has_value() && *prim.materialIndex < m_materials.size())
                mat = m_materials[*prim.materialIndex];

            meshes.push_back(readPrimitive(asset, prim));
            materials.push_back(mat);
        }
    }

    AABB box;
    for(const auto &mesh : meshes)
        for( const auto& vert: mesh.vertices)
            box.expand(vert.pos);
    
    const auto ext = box.size();
    const float longest = std::max({ext.x, ext.y, ext.z});
    if(!meshes.empty() && longest >1e-6f)
    {
        const float s  = 1.0f / longest;
        const auto  c  = box.center();

        for(auto &mesh : meshes)
            for(auto& vert: mesh.vertices)
                vert.pos = (vert.pos - c) * s;
                
        m_bounds.min = (box.min - c) * s;
        m_bounds.max = (box.max - c) * s;
    }

    m_nodes.resize(asset.nodes.size(), Node{});
    for(size_t i = 0; asset.nodes.size() > i; ++i)
    {
        m_nodes[i] = readNode(asset.nodes[i]); 
        for(auto  child: asset.nodes[i].children)
            m_nodes[child].parent = std::make_optional<uint32_t>(static_cast<uint32_t>(i));
    }

    for(size_t i = 0; i < meshes.size(); ++i )
        m_meshes.emplace_back(core, meshes[i], materials[i]);

    if (m_meshes.empty())
        std::cerr << "Warning: " << path.string() << " contains no triangle meshes.\n";
}
