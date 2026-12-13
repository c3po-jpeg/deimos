#include "headers/vec3.hxx"
#include <algorithm>
#include <math.h>

/*function definitions for vector operations*/

namespace deimos
{
    float dot(const Vec3f &p1, const Vec3f &p2)
    {
        return (p1.x * p2.x) + (p1.y * p2.y) + (p1.z * p2.z);
    }
    float Vec3f::magSqrd() const
    {
        float x2 = std::pow(this->x, 2.0f);
        float y2 = std::pow(this->y, 2.0f);
        float z2 = std::pow(this->z, 2.0f);

        return (x2 + y2 + z2);
    }
    float Vec3f::mag() const { return sqrt(this->magSqrd()); }

    Vec3f cross(const Vec3f &p1, const Vec3f &p2)
    {
        return Vec3f(
            p1.y * p2.z - p1.z * p2.y,
            p1.z * p2.x - p1.x * p2.z,
            p1.x * p2.y - p1.y * p2.x);
    }

    Vec3f Vec3f::normalize() const
    {

        float invMag = 1.0f / this->mag();

        return Vec3f(
            invMag * this->x,
            invMag * this->y,
            invMag * this->z);
    }
    Vec3f reflect(const Vec3f &v, const Vec3f &n)
    {
        Vec3f v_new = -2.0f * n * dot(n, v) + v;
        return v_new;
    }
    Vec3f clamp(const Vec3f &v, const Vec3f &min, const Vec3f &max)
    {
        Vec3f v_new = v;
        v_new.x = std::clamp(v_new.x, min.x, max.x);
        v_new.y = std::clamp(v_new.y, min.y, max.y);
        v_new.z = std::clamp(v_new.z, min.z, max.z);

        return v_new;
    }
    Vec3f lerp(Vec3f a, Vec3f b, float c) { return (1.0 - c) * a + c * b; }

    // miltiplication
    Vec3f operator*(const Vec3f &l, float r) { return Vec3f(l.x * r, l.y * r, l.z * r); }
    Vec3f operator*(float r, const Vec3f &l) { return Vec3f(l.x * r, l.y * r, l.z * r); }
    Vec3f operator*(const Vec3f &lhs, const Vec3f &rhs)
    {
        return Vec3f(lhs.x * rhs.x, lhs.y * rhs.y, lhs.z * rhs.z);
    }
    // addition
    Vec3f operator+(const Vec3f &l, const Vec3f &r)
    {
        return Vec3f(l.x + r.x, l.y + r.y, l.z + r.z);
    }
    // subtraction
    Vec3f operator-(const Vec3f &l, const Vec3f &r)
    {
        return Vec3f(l.x - r.x, l.y - r.y, l.z - r.z);
    }
    // comparisons
    bool operator==(const Vec3f &l, const Vec3f &r)
    {
        return (l.x == r.x) && (l.y == r.y) && (l.z == r.z);
    }
    bool operator!=(const Vec3f &l, const Vec3f &r) { return !(l == r); }
}