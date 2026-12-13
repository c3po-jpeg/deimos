#include "headers/vec4.hxx"
#include <math.h>

namespace deimos
{
    float Vec4f::mag() const
    {
        float x2 = this->x * this->x;
        float y2 = this->y * this->y;
        float z2 = this->z * this->z;
        float w2 = this->w * this->w;

        return std::sqrt(x2 + y2 + z2 + w2);
    }

    Vec4f Vec4f::normalize() const
    {
        float invMag = 1.0 / this->mag();

        return Vec4f(
            this->x * invMag,
            this->y * invMag,
            this->z * invMag,
            this->w * invMag);
    }

    float dot(const Vec4f &l, const Vec4f &r)
    {
        return l.x * r.x + l.y * r.y + l.z * r.z + l.w * r.w;
    }

    Vec4f operator+(const Vec4f &l, const Vec4f &r)
    {
        return Vec4f(
            l.x + r.x,
            l.y + r.y,
            l.z + r.z,
            l.w + r.w);
    }
    Vec4f operator-(const Vec4f &l, const Vec4f &r)
    {
        return Vec4f(
            l.x - r.x,
            l.y - r.y,
            l.z - r.z,
            l.w - r.w);
    }

    Vec4f operator*(const Vec4f &l, const Vec4f &r)
    {
        return Vec4f(
            l.x * r.x,
            l.y * r.y,
            l.z * r.z,
            l.w * r.w);
    }
    Vec4f operator*(const Vec4f &l, float r)
    {
        return Vec4f(
            l.x * r,
            l.y * r,
            l.z * r,
            l.w * r);
    }
    Vec4f operator*(float l, const Vec4f &r)
    {
        return Vec4f(
            l * r.x,
            l * r.y,
            l * r.z,
            l * r.w);
    }
}