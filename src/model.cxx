#include "headers/model.hxx"

#include <iostream>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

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

        // skinning attributes come as a pair
        auto joints  = prim.findAttribute("JOINTS_0");
        auto weights = prim.findAttribute("WEIGHTS_0");
        if (joints != prim.attributes.end() && weights != prim.attributes.end())
        {
            out.skin.resize(out.vertices.size());

            fastgltf::iterateAccessorWithIndex<fastgltf::math::u16vec4>(
                asset, asset.accessors[joints->accessorIndex],
                [&](fastgltf::math::u16vec4 j, std::size_t i)
                {
                    for (int k = 0; k < 4; ++k)
                        out.skin[i].joints[k] = static_cast<int16_t>(j[k]);
                });

            fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
                asset, asset.accessors[weights->accessorIndex],
                [&](fastgltf::math::fvec4 w, std::size_t i)
                {
                    for (int k = 0; k < 4; ++k)
                        out.skin[i].weights[k] = w[k];
                });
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

    TextureId loadTexture(const fastgltf::Asset &asset, const fastgltf::Image &image, MaterialPool &pool)
    {
        TextureId id = WHITE_TEXTURE;

        auto decode = [&](const std::byte *data, std::size_t size)
        {
            int w = 0, h =0, channels = 0;
            stbi_uc *pixels = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc *>(data), static_cast<int>(size),
                &w, &h,&channels, STBI_rgb_alpha);

            if(!pixels)
            {
                std::cerr << "Failed to decode image: " << stbi_failure_reason() << '\n';
                return;
            }

            id = pool.addTexture(pixels, static_cast<uint32_t>(w), static_cast<uint32_t>(h));
            stbi_image_free(pixels);
        };

        std::visit(
            [&](const auto &source)
            {
                if constexpr (requires { source.bufferViewIndex; })
                {
                    auto bytes = fastgltf::DefaultBufferDataAdapter{}(asset, source.bufferViewIndex);
                    decode(bytes.data(), bytes.size());
                }
                else if constexpr (requires { source.bytes.data(); })
                {
                    decode(reinterpret_cast<const std::byte *>(source.bytes.data()), source.bytes.size());
                }
            },
            image.data);

        return id;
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

    Skin readSkin(const fastgltf::Asset &asset, const fastgltf::Skin &skin)
    {
        Skin result{};
        result.name = skin.name;

        for(size_t joint: skin.joints)
            result.joints.push_back(static_cast<uint32_t>(joint));

        if (skin.inverseBindMatrices.has_value())
        {
            const auto &acc = asset.accessors[*skin.inverseBindMatrices];
            result.inverseBindMatrices.resize(acc.count, deimos::Mat4x4::identity());
            fastgltf::iterateAccessorWithIndex<fastgltf::math::fmat4x4>(
                asset, acc,
                [&](fastgltf::math::fmat4x4 v, std::size_t i)
                { 
                    for(size_t r = 0; r < 4; ++r)
                    {
                        for(size_t c = 0; c < 4; ++c)
                        {
                            result.inverseBindMatrices[i].rc[r][c] = v[c][r];
                        }
                    }
                });
        } 
        else
        {
            result.inverseBindMatrices.resize(result.joints.size(), deimos::Mat4x4::identity());
        }

        result.skeleton = skin.skeleton.transform([](size_t value){
                return static_cast<uint32_t>(value);
            });

        return result;
    }

    template <size_t N, typename AccessorValue, typename TrackType, typename Convert>
    void readTrack(
        const fastgltf::Asset&    asset,
        const fastgltf::Accessor& inputAcc,
        const fastgltf::Accessor& outputAcc,
        TrackType& track,
        Convert convert)
    {
        const bool cubic =
            track.interpolation == deimos::Interpolation::Cubic;

        // Cubic spline has three output elements per keyframe.
        const size_t expectedOutputCount =
            inputAcc.count * (cubic ? 3 : 1);

        if (outputAcc.count != expectedOutputCount)
            throw std::runtime_error("Invalid animation output accessor count");

        track.frames.resize(inputAcc.count);

        // Read timestamps.
        fastgltf::iterateAccessorWithIndex<float>(
            asset, inputAcc,
            [&](float time, std::size_t i)
            {
                track.frames[i].time = time;
            });

        // Read output values.
        fastgltf::iterateAccessorWithIndex<AccessorValue>(
            asset, outputAcc,
            [&](AccessorValue value, std::size_t i)
            {
                auto components = convert(value);

                float* destination = nullptr;

                if (!cubic)
                {
                    destination = track.frames[i].m_value;
                }
                else
                {
                    const size_t frameIndex = i / 3;
                    const size_t component  = i % 3;

                    auto& frame = track.frames[frameIndex];

                    switch (component)
                    {
                        case 0:
                            destination = frame.m_in;
                            break;

                        case 1:
                            destination = frame.m_value;
                            break;

                        case 2:
                            destination = frame.m_out;
                            break;
                    }
                }

                std::copy(
                    components.begin(),
                    components.end(),
                    destination);
            });
    }


    
    deimos::Clip readClip(
        const fastgltf::Asset& asset,
        const fastgltf::Animation& animation)
    {
        deimos::Clip clip;

        clip.SetName(animation.name);
        clip.resize(asset.nodes.size());

        for (size_t i = 0; i < asset.nodes.size(); ++i)
            clip.setIdAtIndex(static_cast<uint>(i), static_cast<uint>(i));

        for (const auto& channel : animation.channels)
        {
            if (!channel.nodeIndex.has_value())
                continue;
            // Get the node's animation tracks.
            auto& track = clip.getTrack(*channel.nodeIndex);
            

            const auto& sampler =
                animation.samplers[channel.samplerIndex];

            const auto& inputAcc =
                asset.accessors[sampler.inputAccessor];

            const auto& outputAcc =
                asset.accessors[sampler.outputAccessor];

            // Convert glTF interpolation to your enum.
            deimos::Interpolation interpolation;

            switch (sampler.interpolation)
            {
                case fastgltf::AnimationInterpolation::Linear:
                    interpolation = deimos::Interpolation::Linear;
                    break;

                case fastgltf::AnimationInterpolation::Step:
                    interpolation = deimos::Interpolation::Constant;
                    break;

                case fastgltf::AnimationInterpolation::CubicSpline:
                    interpolation = deimos::Interpolation::Cubic;
                    break;

                default:
                    throw std::runtime_error(
                        "Unsupported animation interpolation");
            }

            switch (channel.path)
            {
                case fastgltf::AnimationPath::Translation:
                {
                    auto& posTrack = track.getPosTrack();

                    posTrack.interpolation = interpolation;

                    readTrack<3, fastgltf::math::fvec3>(
                        asset, inputAcc, outputAcc, posTrack,
                        [](const fastgltf::math::fvec3& v)
                        {
                            return std::array<float, 3>{
                                v.x(), v.y(), v.z()
                            };
                        });

                    break;
                }

                case fastgltf::AnimationPath::Rotation:
                {
                    auto& rotTrack = track.getRotationTrack();

                    rotTrack.interpolation = interpolation;

                    readTrack<4, fastgltf::math::fquat>(
                        asset, inputAcc, outputAcc, rotTrack,
                        [](const fastgltf::math::fquat& q)
                        {
                            return std::array<float, 4>{
                                q.x(), q.y(), q.z(), q.w()
                            };
                        });

                    break;
                }

                case fastgltf::AnimationPath::Scale:
                {
                    auto& scalingTrack = track.getScalingTrack();

                    scalingTrack.interpolation = interpolation;

                    readTrack<3, fastgltf::math::fvec3>(
                        asset, inputAcc, outputAcc, scalingTrack,
                        [](const fastgltf::math::fvec3& v)
                        {
                            return std::array<float, 3>{
                                v.x(), v.y(), v.z()
                            };
                        });

                    break;
                }

                default:
                    break;
            }
        }
        clip.ReCalculateDuartion();

        return clip;
    }

}

Model::Model(Core &core)
    : m_core(core) {}

Model::Model(Core &core, const MeshData &data, MaterialId material)
    : m_core(core)
{   
    m_meshRanges.push_back({.first = 0, .count = 1});
    m_nodes.push_back(Node{.meshIndex = 0u, .transform = deimos::Mat4x4::identity()});
    m_meshes.emplace_back(core, data, material);
    m_materials.push_back(material);
}

const deimos::Mat4x4 Model::globalTransform(size_t n) const
{
    deimos::Mat4x4 result = m_nodes[n].transform;
    
    while(m_nodes[n].parent.has_value())
    {
        size_t parent = static_cast<size_t>(*m_nodes[n].parent);
        result        = m_nodes[parent].transform * result;
        n             = parent;
    }

    return result;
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
        fastgltf::Options::GenerateMeshIndices |
        fastgltf::Options::DecomposeNodeMatrices;;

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
    
    // several materials can share one image, so upload each image once
    std::vector<std::optional<TextureId>> loaded(asset.images.size());
    for (auto &gm : asset.materials)
    {
        TextureId baseColor = WHITE_TEXTURE;

        // material -> texture -> image
        if (const auto &info = gm.pbrData.baseColorTexture; info.has_value())
        {
            if (const auto &imageIndex = asset.textures[info->textureIndex].imageIndex; imageIndex.has_value())
            {
                auto &slot = loaded[*imageIndex];
                if (!slot)
                    slot = loadTexture(asset, asset.images[*imageIndex], pool);
                baseColor = *slot;
            }
        }
        m_materials.push_back(pool.create(readMaterial(gm).toUBO(), baseColor));
    }

    m_meshRanges.reserve(asset.meshes.size());

    for (auto &gm : asset.meshes)
    {
        MeshRange range{ .first = static_cast<uint32_t>(meshes.size()) };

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

        range.count = static_cast<uint32_t>(meshes.size()) - range.first;
        m_meshRanges.push_back(range);
    }

    m_normalize = Normalization::UnitSize;

    // get nodes from gltf file
    m_nodes.resize(asset.nodes.size(), Node{});
    for (size_t i = 0; i < asset.nodes.size(); ++i)
    {   
        m_nodes[i] = readNode(asset.nodes[i]);

        const auto &t = std::get<fastgltf::TRS>(asset.nodes[i].transform);
        m_nodes[i].rest = deimos::Transform(
            deimos::Vec3f(t.translation.x(), t.translation.y(), t.translation.z()),
            deimos::Quat(t.rotation.x(), t.rotation.y(), t.rotation.z(), t.rotation.w()),
            deimos::Vec3f(t.scale.x(), t.scale.y(), t.scale.z()));
    }

    // set parent node for every child
    for (size_t i = 0; i < asset.nodes.size(); ++i)
        for (auto child : asset.nodes[i].children)
            m_nodes[child].parent = static_cast<uint32_t>(i);

    // read skins from gltf
    for (auto &skin: asset.skins)
        m_skins.push_back(readSkin(asset, skin));

    for (size_t n = 0; n < m_nodes.size(); ++n)
    {
        if (!m_nodes[n].meshIndex) continue;

        const auto global = globalTransform(n);
        const MeshRange r = m_meshRanges[*m_nodes[n].meshIndex];

        std::vector<deimos::Mat4x4> joints;
        if (m_nodes[n].skinIndex)
        {
            const Skin &skin = m_skins[*m_nodes[n].skinIndex];
            for (size_t j = 0; j < skin.joints.size(); ++j)
                joints.push_back(globalTransform(skin.joints[j]) * skin.inverseBindMatrices[j]);
        }

        for (size_t i = r.first; i < r.first + r.count; ++i)
            for (size_t k = 0; k < meshes[i].vertices.size(); ++k)
            {
                const auto &v = meshes[i].vertices[k].pos;
                const deimos::Vec4f pos(v.x, v.y, v.z, 1.0f);

                deimos::Vec4f p;
                if (!joints.empty() && !meshes[i].skin.empty())
                {
                    const SkinVertex &s = meshes[i].skin[k];
                    for (int w = 0; w < 4; ++w)
                        p = p + (joints.at(s.joints[w]) * pos) * s.weights[w];
                }
                else
                    p = global * pos;

                m_bounds.expand(deimos::Vec3f(p.x, p.y, p.z));
            }
    }

    //get animation clips
    for (auto &animation: asset.animations)
        m_animationClips.push_back(readClip(asset, animation));

    for(size_t i = 0; i < meshes.size(); ++i )
        m_meshes.emplace_back(core, meshes[i], materials[i]);

    if (m_meshes.empty())
        std::cerr << "Warning: " << path.string() << " contains no triangle meshes.\n";
}
