#include "headers/model.hxx"

#include <iostream>

Mesh::Mesh(Core &core, const MeshData &d, std::optional<MaterialHandle> mat)
    : m_core(core), m_vb(core), m_ib(core)
{
    if (d.vertices.empty())
        throw std::runtime_error("Mesh must have at least one vertex.");

    m_nv = static_cast<uint32_t>(d.vertices.size());
    m_ni = static_cast<uint32_t>(d.indices.size());
    m_material = mat;

    m_vb.create(
        sizeof(Vertex3D) * m_nv,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    m_vb.uploadDeviceLocal(d.vertices);

    if (!d.indices.empty())
    {
        m_ib.create(
            sizeof(uint32_t) * m_ni,
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        m_ib.uploadDeviceLocal(d.indices);
    }
}

Model::Model(Core &core)
    : m_core(core) {}

Model::Model(Core &core, const std::filesystem::path &path)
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
    {
        std::cerr << "Failed to open glTF file: " << fastgltf::getErrorMessage(gltfFile.error()) << '\n';
    }

    auto asset = parser.loadGltf(gltfFile.get(), path.parent_path(), gltfOptions);
    if (asset.error() != fastgltf::Error::None)
    {
        std::cerr << "Failed to load glTF: " << fastgltf::getErrorMessage(asset.error()) << '\n';
    }

    for (auto &mesh : asset.get().meshes)
    {

        for (auto &primitive : mesh.primitives)
            m_meshes.push_back(loadMesh(core, asset.get(), primitive));
    }

    for (auto &material : asset.get().materials)
    {
        Material mat = loadMaterial(material);
        MaterialDescriptor descriptor = MaterialDescriptor(m_core);
        descriptor.update(mat.toUBO());
        m_materials.push_back(descriptor);
    }
}

Mesh Model::loadMesh(Core &core, const fastgltf::Asset &asset, fastgltf::Primitive &primitive)
{
    MeshData outMeshData;
    primitive.materialIndex;
    // position
    {
        auto positionAttrib = primitive.findAttribute("POSITION");
        assert(positionAttrib != primitive.attributes.end());

        auto &positionAccessor = asset.accessors[positionAttrib->accessorIndex];
        if (!positionAccessor.bufferViewIndex.has_value())
            throw std::runtime_error("Position accessor has no buffer view index.");
        outMeshData.vertices.resize(positionAccessor.count);
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
            asset, positionAccessor,
            [&](fastgltf::math::fvec3 pos, std::size_t idx)
            {
                outMeshData.vertices[idx] =
                    Vertex3D{.pos = Vector3f{pos.x(), pos.y(), pos.z()}};
            });
    }
    // normal
    {
        auto &normalAccessor =
            asset.accessors[primitive.findAttribute("NORMAL")->accessorIndex];
        if (!normalAccessor.bufferViewIndex.has_value())
            throw std::runtime_error("Normal accessor has no buffer view index.");
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
            asset, normalAccessor,
            [&](fastgltf::math::fvec3 norm, std::size_t idx)
            {
                outMeshData.vertices[idx].normal =
                    Vector3f{norm.x(), norm.y(), norm.z()};
            });
    }
    // uv
    {
        auto &uvAccessor =
            asset.accessors[primitive.findAttribute("TEXCOORD_0")->accessorIndex];
        if (!uvAccessor.bufferViewIndex.has_value())
            throw std::runtime_error("UV accessor has no buffer view index.");
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
            asset, uvAccessor, [&](fastgltf::math::fvec2 uv, std::size_t idx)
            { outMeshData.vertices[idx].uv = Vector2f{uv.x(), uv.y()}; });
    }
    // color
    {
        auto &colorAccessor =
            asset.accessors[primitive.findAttribute("COLOR_0")->accessorIndex];
        if (!colorAccessor.bufferViewIndex.has_value())
            throw std::runtime_error("Color accessor has no buffer view index.");
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
            asset, colorAccessor, [&](fastgltf::math::fvec4 col, std::size_t idx)
            { outMeshData.vertices[idx].col = Vector3f{col.x(), col.y(), col.z()}; });
    }
    // index
    {
        auto &indexAccessor = asset.accessors[primitive.indicesAccessor.value()];
        if (!indexAccessor.bufferViewIndex.has_value())
            throw std::runtime_error("Index accessor has no buffer view index.");
        outMeshData.indices.resize(indexAccessor.count);
        fastgltf::iterateAccessorWithIndex<std::uint32_t>(
            asset, indexAccessor, [&](std::uint32_t idxValue, std::size_t idx)
            { outMeshData.indices[idx] = idxValue; });
    }

    return Mesh(core, outMeshData, primitive.materialIndex);
}

Material Model::loadMaterial(fastgltf::Material &material)
{

    auto pbrData = material.pbrData;
    Vector3f albedo =
        Vector3f(
            pbrData.baseColorFactor.x(),
            pbrData.baseColorFactor.y(),
            pbrData.baseColorFactor.z());

    return Material{
        .albedo = albedo,
        .roughness = pbrData.roughnessFactor,
        .metallic = pbrData.metallicFactor,
    };
}
