#include "headers/vec2.hxx"
#include <math.h>

namespace deimos
{
    float Vec2f::length() const
    {
        float x2 = this->x * this->x;
        float y2 = this->y * this->y;
        return std::sqrt(x2 + y2);
    }

    Vec2f Vec2f::normalize() const
    {
        float invLen = 1.0 / this->length();
        return Vec2f(
            invLen * this->x,
            invLen * this->y);
    }

    float dot(const Vec2f &a, const Vec2f &b)
    {
        return a.x * b.x + a.y * b.y;
    }

    Vec2f operator+(const Vec2f &l, const Vec2f &r)
    {
        return Vec2f(l.x + r.x, l.y + r.y);
    }

    Vec2f operator-(const Vec2f &l, const Vec2f &r)
    {
        return Vec2f(l.x - r.x, l.y - r.y);
    }

    Vec2f operator*(const Vec2f &l, float r)
    {
        return Vec2f(l.x * r, l.y * r);
    }
    Vec2f operator*(float l, const Vec2f &r) { return r * l; }

    bool operator==(const Vec2f &l, const Vec2f &r)
    {
        return (l.x == r.x) && (l.y == r.y);
    }
}