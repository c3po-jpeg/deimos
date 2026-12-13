#ifndef VEC4_HXX
#define VEC4_HXX

namespace deimos
{
    struct Vec4f
    {
        union
        {
            struct
            {
                float x; float y; float z; float w;
            };

            struct
            {
                float r; // red
                float g; // green
                float b; // blue
                float a; // alpha
            };

            float v[4];
        };
        // default constuctor
        inline Vec4f()
            : x(0.0), y(0.0), z(0.0), w(0.0) {}
        // set all components to a singular value
        inline Vec4f(float _v)
            : x(_v), y(_v), z(_v), w(_v) {}
        // set each value individialy
        inline Vec4f(float _x, float _y, float _z, float _w)
            : x(_x), y(_y), z(_z), w(_w) {}
        // set the 4d vector using an array
        inline Vec4f(float *_v)
            : x(_v[0]), y(_v[1]), z(_v[2]), w(_v[3]) {}

        Vec4f normalize() const;
        float mag() const;
    };

    typedef Vec4f color4f;

    float dot(const Vec4f &l, const Vec4f &r);

    Vec4f operator+(const Vec4f &l, const Vec4f &r);
    Vec4f operator-(const Vec4f &l, const Vec4f &r);

    Vec4f operator*(const Vec4f &l, const Vec4f &r);
    Vec4f operator*(const Vec4f &l, float r);
    Vec4f operator*(float l, const Vec4f &r);
}
#endif
