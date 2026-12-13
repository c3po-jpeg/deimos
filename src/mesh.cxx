#include "headers/mesh.hxx"
#include <array>
#include <math.h>

Mesh::Mesh(Core &core, const MeshData &d, MaterialId material)
    : m_core(core), m_vb(core), m_ib(core)
{
    if (d.vertices.empty())
        throw std::runtime_error("Mesh must have at least one vertex.");

    m_nv = static_cast<uint32_t>(d.vertices.size());
    m_ni = static_cast<uint32_t>(d.indices.size());
    m_material = material;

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

MeshData PrimitiveGenerator::generateBox(
    float                          size,
    std::optional<deimos::Color3f> color)
{
    MeshData out;
    float s = size;

    // Per-face colors (used when m_color == std::nullopt)
    const std::array<deimos::Vec3f, 6> faceColors = {{
        {0.9f, 0.2f, 0.3f}, // +X  red
        {0.2f, 0.3f, 0.8f}, // -X  blue
        {0.3f, 0.8f, 0.1f}, // +Y  green
        {0.9f, 0.8f, 0.1f}, // -Y  yellow
        {0.7f, 0.0f, 0.9f}, // +Z  orange
        {0.2f, 0.8f, 0.9f}, // -Z  purple
    }};

    const bool useUniform = color.has_value();

    // Each face: 4 unique vertices (shared edges would have different normals
    // on adjacent faces, so we can't share vertices across faces without
    // losing per-face normals for lighting).
    struct FaceDesc
    {
        deimos::Vec3f normal;
        // 4 corners in CCW winding order
        std::array<deimos::Vec3f, 4> positions;
        std::array<deimos::Vec2f, 4> uvs;
    };

    const std::array<FaceDesc, 6> faces = {{
        // +X face (right)
        {
            {1, 0, 0},
            {{{s, -s, s}, {s, -s, -s}, {s, s, -s}, {s, s, s}}},
            {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}},
        // -X face (left)
        {
            {-1, 0, 0},
            {{{-s, -s, -s}, {-s, -s, s}, {-s, s, s}, {-s, s, -s}}},
            {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}},
        // +Y face (up)
        {
            {0, 1, 0},
            {{{-s, s, s}, {s, s, s}, {s, s, -s}, {-s, s, -s}}},
            {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}},
        // -Y face (down)
        {
            {0, -1, 0},
            {{{s, -s, s}, {-s, -s, s}, {-s, -s, -s}, {s, -s, -s}}},
            {{{0, 1}, {0, 0}, {1, 0}, {1, 1}}}},
        // +Z face (front)  towards camera by default since we look down -Z
        {
            {0, 0, 1},
            {{{-s, -s, s}, {s, -s, s}, {s, s, s}, {-s, s, s}}},
            {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}},
        // -Z face (back)
        {
            {0, 0, -1},
            {{{s, -s, -s}, {-s, -s, -s}, {-s, s, -s}, {s, s, -s}}},
            {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}},
    }};


    for (uint32_t f = 0; f < 6; ++f)
    {
        const auto &face = faces[f];
        const deimos::Vec3f c = useUniform ? color.value() : faceColors[f];
        const uint32_t base = static_cast<uint32_t>(out.vertices.size());

        for (uint32_t v = 0; v < 4; ++v)
            out.vertices.push_back({face.positions[v], face.normal, face.uvs[v], c});

        // Two triangles per face (CCW winding): 0-1-2 and 0-2-3
        out.indices.insert(
            out.indices.end(),
            {static_cast<uint32_t>(base + 0),
             static_cast<uint32_t>(base + 1),
             static_cast<uint32_t>(base + 2),
             static_cast<uint32_t>(base + 0),
             static_cast<uint32_t>(base + 2),
             static_cast<uint32_t>(base + 3)});
    }

    return out;
}

MeshData PrimitiveGenerator::generateCubeSphere(
        float                          radius,
        int                            subdivisions,
        std::optional<deimos::Color3f> c)
{
    MeshData out;

    std::array<deimos::Vec3f, 3> faceColors = {{
        {0.9f, 0.1f, 0.2f},  //  red
        {0.2f, 0.3f, 0.8f},  //  blue
        {0.9f, 0.8f, 0.1f},  //  yellow
    }};

    if (c.has_value())
    {
        for(auto &color: faceColors)
            color = c.value();
    }

    const float step = 2.0f / (float)subdivisions;
    //  ________
    // |__|__|__|  subdivide a square and project(normalize) points to a sphere
    // |__|__|__|  <- square with three divisions 
    // |__|__|__|
    // ___ params _____________________________________
    // start     : starting point. Has to be the top-left corner of each face because of the the way the uv is calculated
    // latitude  : a direction vector sweeping along the latitude of the surface 
    // longitude : a direction vector sweeping along the longitude of the surface
    // color     : self explanatory
    auto subDivideFace =  [&](deimos::Vec3f start, deimos::Vec3f latitude, deimos::Vec3f longitude, deimos::Vec3f color) -> std::vector<Vertex3D>
    {
        std::vector<Vertex3D> vertices;

        for(int j = 0; j < (subdivisions + 1); ++j)
        { 
            for (int i = 0; i < (subdivisions + 1); ++i) 
            {                                              
                deimos::Vec3f position = start + ((float)i * latitude) + ((float)j * longitude);

                float u = (float)i / (float)(subdivisions + 1);
                float v = 1.0f -  ((float)j / float(subdivisions + 1));

                // Use cube-to-sphere projection: normalize, then adjust by sqrt(1 + x²/2 + y²/2)
                // This reduces area distortion at cube corners compared to simple normalization
                deimos::Vec3f normalized = position.normalize();
                /* float factor = std::sqrt(1.0f + normalized.x * normalized.x * 0.5f + normalized.y * normalized.y * 0.5f);
                deimos::Vec3f adjusted = normalized * (1.0f / factor); */

                vertices.push_back(Vertex3D{
                    .pos    = normalized * radius,
                    .normal = normalized,
                    .uv     = {u, v},
                    .col    = color,
                });
            }                                        
            
        }

        return vertices;
    };

    
    std::vector<Vertex3D> faces[6] = {
        // +Z face
        subDivideFace({-1.0, 1.0, 1.0}, {step , 0.0, 0.0}, {0.0,-step, 0.0}, faceColors[0]),
        // -Z face
        subDivideFace({1.0, 1.0,-1.0},  {-step, 0.0, 0.0}, {0.0,-step, 0.0}, faceColors[0]),
        // +Y face
        subDivideFace({-1.0, 1.0,-1.0}, {step , 0.0, 0.0}, {0.0, 0.0, step}, faceColors[1]),
        // -Y face
        subDivideFace({1.0,-1.0,-1.0},  {-step, 0.0, 0.0}, {0.0, 0.0, step}, faceColors[1]),
        // +X face
        subDivideFace({1.0, 1.0, 1.0},  {0.0, 0.0,-step},  {0.0,-step, 0.0}, faceColors[2]),
        // -X face
        subDivideFace({-1.0, 1.0,-1.0}, {0.0, 0.0, step},  {0.0,-step, 0.0}, faceColors[2])
    };

    // index generation
    for (int i = 0; i < 6; i++)
    {
        size_t base = out.vertices.size();
        for (uint32_t row = 0; row < subdivisions; ++row)
        {
            for(uint32_t col = 0; col < subdivisions; ++col)
            {
                
                uint32_t idx1 = ((uint32_t)subdivisions + 1) * row        + col + 0;
                uint32_t idx2 = ((uint32_t)subdivisions + 1) * (row + 1)  + col + 0;
                uint32_t idx3 = ((uint32_t)subdivisions + 1) * row        + col + 1;

                uint32_t idx4 = ((uint32_t)subdivisions + 1) * row        + col + 1;
                uint32_t idx5 = ((uint32_t)subdivisions + 1) * (row + 1)  + col + 0;
                uint32_t idx6 = ((uint32_t)subdivisions + 1) * (row + 1)  + col + 1;

                out.indices.push_back(static_cast<uint32_t>(base) + idx1);
                out.indices.push_back(static_cast<uint32_t>(base) + idx2);
                out.indices.push_back(static_cast<uint32_t>(base) + idx3);

                out.indices.push_back(static_cast<uint32_t>(base) + idx4);
                out.indices.push_back(static_cast<uint32_t>(base) + idx5);
                out.indices.push_back(static_cast<uint32_t>(base) + idx6);
            }
            
        }

        auto face = faces[i];
        out.vertices.insert(out.vertices.end(), face.begin(), face.end());
    }

    return out;
}

MeshData PrimitiveGenerator::generateIcoSphere(
        float    radius,
        int      subdivisions,
        deimos::Vec3f color)
{
    MeshData out;

    const float v_angle  = std::atan(0.5f);  // ~26.565 degrees -- icosahedron geometry
    const float h_step   = 2.0f * M_PI / 5.0f; // 72 degrees between vertices

    // sin/cos of the vertical angle -- same for all belt vertices
    const float sinV = std::sin(v_angle);   //  0.4472 (y coordinate of upper belt)
    const float cosV = std::cos(v_angle);   //  0.8944 (xz radius of belt vertices)

    std::vector<Vertex3D>  vertices;
    std::vector<uint32_t>  indices;

    // Vertex counts per ring (6 each, not 5, for UV seam)
    // Ring indices:
    //   Ring 0 (top    poles):  0..5
    //   Ring 1 (upper  belt):   6..11
    //   Ring 2 (lower  belt):  12..17
    //   Ring 3 (bottom poles): 18..23

    // ---- Ring 0: top pole duplicates (y=1, all same 3D position) ----------
    // Each triangle that touches the top pole needs its own vertex with the
    // correct U coordinate for that triangle's centroid, otherwise all top
    // triangles share U=0 and the texture collapses to a point.
    for (int i = 0; i < 6; ++i)
    {
        float u = float(i) / 5.0f;
        vertices.push_back(Vertex3D{
            .pos    = {0.0f, radius, 0.0f},  // exactly at north pole
            .normal = {0.0f, 1.0f, 0.0f},
            .uv     = {u + 0.1f, 1.0f},         // offset by half-triangle width so
                                                // the U sits at the triangle centre
            .col    = color,
        });
    }

    // ---- Ring 1: upper belt (y = sin(v_angle)) -----------------------------
    for (int i = 0; i < 6; ++i)
    {
        float theta = i * h_step;
        float x     = std::cos(theta) * cosV;
        float z     = std::sin(theta) * cosV;
        float y     = sinV;

        // Normalize to unit sphere then scale by radius
        deimos::Vec3f p   = deimos::Vec3f(x, y, z); // already unit length for icosahedron
        deimos::Vec3f pos = p * radius;

        vertices.push_back(Vertex3D{
            .pos    = pos,
            .normal = p,                         // unit direction = correct normal on sphere
            .uv     = {float(i) / 5.0f, 0.75f},
            .col    = color,
        });
    }

    // ---- Ring 2: lower belt (y = -sin(v_angle)), rotated 36 degrees --------
    // The lower belt is offset by half a step (36 degrees) relative to the upper
    // belt -- this is the defining geometry of an icosahedron.
    for (int i = 0; i < 6; ++i)
    {
        float theta = (float(i) + 0.5f) * h_step; // 36-degree offset
        float x     = std::cos(theta) * cosV;
        float z     = std::sin(theta) * cosV;
        float y     = -sinV;

        deimos::Vec3f p   = deimos::Vec3f(x, y, z);
        deimos::Vec3f pos = p * radius;

        vertices.push_back(Vertex3D{
            .pos    = pos,
            .normal = p,
            .uv     = {(float(i) + 0.5f) / 5.0f, 0.25f},
            .col    = color,
        });
    }

    // ---- Ring 3: bottom pole duplicates (y=-1, all same 3D position) -------
    for (int i = 0; i < 6; ++i)
    {
        float u = (float(i) + 0.5f) / 5.0f;
        vertices.push_back(Vertex3D{
            .pos    = {0.0f, -radius, 0.0f},
            .normal = {0.0f, -1.0f, 0.0f},
            .uv     = {u, 0.0f},
            .col    = color,
        });
    }

    // =========================================================================
    // Indices -- 20 triangles total for a base icosahedron
    //
    //   5 top    triangles: ring0[i] -- ring1[i+1] -- ring1[i]
    //   10 middle triangles: 2 per column
    //   5 bottom triangles: ring2[i] -- ring2[i+1] -- ring3[i]
    // =========================================================================

    // Top cap: 5 triangles connecting pole to upper belt
    for (uint32_t i = 0; i < 5; ++i)
    {
        indices.push_back(i);           // ring 0 pole vertex i
        indices.push_back(6 + i + 1);  // ring 1 vertex i+1
        indices.push_back(6 + i);      // ring 1 vertex i
    }

    // Middle band: 10 triangles (2 per column)
    for (uint32_t i = 0; i < 5; ++i)
    {
        // Upper triangle of column (pointing down)
        indices.push_back(6  + i);      // ring1[i]
        indices.push_back(6  + i + 1);  // ring1[i+1]
        indices.push_back(12 + i);      // ring2[i]

        // Lower triangle of column (pointing up)
        indices.push_back(6  + i + 1);  // ring1[i+1]
        indices.push_back(12 + i + 1);  // ring2[i+1]
        indices.push_back(12 + i);      // ring2[i]
    }

    // Bottom cap: 5 triangles connecting lower belt to pole
    for (uint32_t i = 0; i < 5; ++i)
    {
        indices.push_back(12 + i);      // ring2[i]
        indices.push_back(12 + i + 1);  // ring2[i+1]
        indices.push_back(18 + i);      // ring3 pole vertex i
    }

    // =========================================================================
    // Subdivision
    //
    // Each triangle is split into 4 by inserting midpoints on each edge.
    // The midpoint is projected back onto the sphere (normalize then scale).
    //
    //        v1
    //       /  \
    //     m1----m3
    //     / \  / \
    //   v2---m2---v3
    //
    // UV midpoints are linearly interpolated -- this is an approximation but
    // works well for small triangles after a few subdivision levels.
    // The seam vertices (u=0 and u=1 at the same 3D position) cause some UV
    // discontinuity at the seam even after subdivision, which is a fundamental
    // limitation of cylindrical UV mapping on a closed surface.
    // =========================================================================

    auto midPoint = [&](const Vertex3D &a, const Vertex3D &b) -> Vertex3D
    {
        // Average positions then project onto sphere
        deimos::Vec3f mid    = ((a.pos + b.pos) * 0.5f).normalize(); // unit direction
        deimos::Vec3f pos    = mid * radius;                   // scaled to radius

        // Linear UV interpolation
        deimos::Vec2f uv     = (a.uv + b.uv) * 0.5f;

        return Vertex3D{
            .pos    = pos,
            .normal = mid,  // unit direction is correct sphere normal
            .uv     = uv,
            .col    = color,
        };
    };

    for (int s = 0; s < subdivisions; ++s)
    {
        std::vector<Vertex3D>  newVerts;
        std::vector<uint32_t>  newIndices;
        newVerts.reserve  (vertices.size() * 4);
        newIndices.reserve(indices.size()  * 4);

        for (size_t j = 0; j < indices.size(); j += 3)
        {
            const Vertex3D &v1 = vertices[indices[j]];
            const Vertex3D &v2 = vertices[indices[j + 1]];
            const Vertex3D &v3 = vertices[indices[j + 2]];

            Vertex3D m1 = midPoint(v1, v2);
            Vertex3D m2 = midPoint(v2, v3);
            Vertex3D m3 = midPoint(v1, v3);

            // Each sub-triangle gets its own 3 vertices (no sharing).
            // Sharing would require a midpoint cache keyed on edge pairs --
            // for a physics engine this simpler approach is fine and avoids
            // the complexity of deduplication across UV seams.
            auto addTri = [&](const Vertex3D &a, const Vertex3D &b, const Vertex3D &c)
            {
                uint32_t base = static_cast<uint32_t>(newVerts.size());
                newVerts.push_back(a);
                newVerts.push_back(b);
                newVerts.push_back(c);
                newIndices.push_back(base);
                newIndices.push_back(base + 1);
                newIndices.push_back(base + 2);
            };

            addTri(v1, m1, m3);
            addTri(m1, v2, m2);
            addTri(m1, m2, m3);
            addTri(m3, m2, v3);
        }

        vertices = std::move(newVerts);
        indices  = std::move(newIndices);
    }

    out.vertices = std::move(vertices);
    out.indices.clear();
    out.indices.reserve(indices.size());
    for (auto idx : indices)
        out.indices.push_back(static_cast<uint32_t>(idx));

    return out;
}

MeshData PrimitiveGenerator::generatePlane(
        float         size,
        deimos::Vec3f color,
        float         tileUV)
{
    MeshData out;
    const float s         = size;
    const float t         = tileUV;
    const deimos::Vec3f normal = {0.0f, 1.0f, 0.0f}; // points up

    // 4 corners of a flat XZ quad, Y = 0
    out.vertices = {
        {{-s, 0.0f,  s}, normal, {0.0f, 0.0f}, color},
        {{-s, 0.0f, -s}, normal, {   t, 0.0f}, color},
        {{ s, 0.0f, -s}, normal, {   t,    t}, color},
        {{ s, 0.0f,  s}, normal, {0.0f,    t}, color},
    };
    out.indices = {0, 2, 1, 0, 3, 2};

    return out;
}