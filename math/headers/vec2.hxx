#ifndef VEC2_HXX
#define VEC2_HXX

#include "utils.hxx"

namespace deimos
{
    struct Vec2f
    {
        union
        {
            struct
            {
                float x; float y;
            };

            float v[2];
        };
        // default constructor
        Vec2f()
            : x(0.0), y(0.0) {}
        // set all components to a single value
        Vec2f(float _v)
            : x(_v), y(_v) {}
        // set values individually
        Vec2f(float _x, float _y)
            : x(_x), y(_y) {}
        // set values using array
        Vec2f(float *_v)
            : x(_v[0]), y(_v[1]) {}

        float length() const;
        Vec2f normalize() const;
    };

    typedef Vec2f Point2f;

    float dot(const Vec2f &a, const Vec2f &b);

    Vec2f operator+(const Vec2f &l, const Vec2f &r);
    Vec2f operator-(const Vec2f &l, const Vec2f &r);

    Vec2f operator*(const Vec2f &l, float r);
    Vec2f operator*(float l, const Vec2f &r);

    bool operator==(const Vec2f &l, const Vec2f &r);
}
#endif
