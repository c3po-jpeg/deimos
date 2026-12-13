#ifndef VEC3_HXX
#define VEC3_HXX

#include "utils.hxx"

namespace deimos
{
    struct Vec3f
    {

        union
        {
            struct
            {
                float x; float y; float z;
            };
            struct
            {
                float r; // red
                float g; // green
                float b; // blue
            };
            float v[3];
        };
        /// @brief default constructor with components set to 0.0
        Vec3f() : x(0.0f), y(0.0f), z(0.0f) {}
        /// @brief set all components to a single value
        Vec3f(float _v) : x(_v), y(_v), z(_v) {}
        /// @brief use a simple array to set components
        Vec3f(float *fv) : x(fv[0]), y(fv[1]), z(fv[2]) {}
        /// @brief set each components idividually
        Vec3f(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}

        Vec3f operator+=(const Vec3f &r)
        {
            this->x += r.x;
            this->y += r.y;
            this->z += r.z;
            return *this;
        }
        Vec3f operator-=(const Vec3f &r)
        {
            this->x -= r.x;
            this->y -= r.y;
            this->z -= r.z;
            return *this;
        }
        Vec3f operator*=(float r)
        {
            this->x *= r;
            this->y *= r;
            this->z *= r;
            return *this;
        }
        Vec3f operator/=(float r)
        {
            this->x /= r;
            this->y /= r;
            this->z /= r;
            return *this;
        }

        // get the vectors/points length
        float mag() const;
        float magSqrd() const;
        // normalize vec3 to have unit length
        Vec3f normalize() const;
    };
    // point 3D
    typedef Vec3f Point3f;
    // for difining colors
    typedef Vec3f Color3f;

    // get the dot product between two 3D vectors
    float dot(const Vec3f &p1, const Vec3f &p2);

    // get the cross product between two 3D vectors
    Vec3f cross(const Vec3f &v1, const Vec3f &v2);

    // reflect vector around normal
    Vec3f reflect(const Vec3f &v, const Vec3f &n);
    // limit to min and max value
    Vec3f clamp(const Vec3f &v, const Vec3f &min, const Vec3f &max);

    Vec3f lerp(Vec3f a, Vec3f b, float c);

    // miltiplication
    Vec3f operator*(const Vec3f &l, float r);
    Vec3f operator*(float l, const Vec3f &r);
    Vec3f operator*(const Vec3f &lhs, const Vec3f &rhs);
    // addition
    Vec3f operator+(const Vec3f &l, const Vec3f &r);
    // subtraction
    Vec3f operator-(const Vec3f &l, const Vec3f &r);
    // comparisons
    bool operator==(const Vec3f &l, const Vec3f &r);
    bool operator!=(const Vec3f &l, const Vec3f &r);
}
#endif
