#ifndef PATTERNS_HXX
#define PATTERNS_HXX

#include <array>
#include <cstdint>
#include <vector>

#include "materialpool.hxx"

// Procedural textures. Colours are sRGB bytes, as a colour picker shows them.
namespace Patterns
{
    using Color = std::array<uint8_t, 4>;

    constexpr uint32_t SIZE = 256;

    // pick(x, y) returns the colour of one pixel
    template <typename Pick>
    TextureId generate(MaterialPool &pool, Pick pick)
    {
        std::vector<uint8_t> pixels;
        pixels.reserve(SIZE * SIZE * 4);

        for (uint32_t y = 0; y < SIZE; ++y)
            for (uint32_t x = 0; x < SIZE; ++x)
            {
                const Color c = pick(x, y);
                pixels.insert(pixels.end(), c.begin(), c.end());
            }

        return pool.addTexture(pixels.data(), SIZE, SIZE);
    }

    // 2x2 cells per repeat
    inline TextureId checker(MaterialPool &pool, Color a, Color b)
    {
        return generate(pool, [=](uint32_t x, uint32_t y)
                        { return ((x / (SIZE / 2) + y / (SIZE / 2)) % 2) ? b : a; });
    }

    // one cell per repeat, outlined on two sides so tiles join into a grid
    inline TextureId grid(MaterialPool &pool, Color background, Color line, uint32_t width = 4)
    {
        return generate(pool, [=](uint32_t x, uint32_t y)
                        { return (x < width || y < width) ? line : background; });
    }
}

#endif
