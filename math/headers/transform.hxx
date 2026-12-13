#ifndef TRANSFORM_HXX
#define TRANSFORM_HXX

#include "mat4.hxx"
#include "quaternion.hxx"
#include "vec3.hxx"

namespace deimos
{
    class Transform
    {
    public:
        Transform() = default;

        Transform(const Mat4x4 &mat);
        Transform(const Vec3f &translation, const Quat &orientation, const Vec3f &scaling)
            : translation(translation), orientation(orientation), scaling(scaling) {}

        ~Transform() = default;

        Vec3f translation = Vec3f();
        Quat orientation     = Quat();
        Vec3f scaling     = Vec3f(1.0);

        /// @brief combines the translation, rotation and scaling members to produce a
        /// transformation matrix
        /// @return finall transform matrix
        Mat4x4    toMat4x4() const;
        Transform inverse() const;

        /// @brief combines two transforms
        /// @param t1 first transform
        /// @param t2 second transform
        /// @return combined transform
        static Transform combine(const Transform &t1, const Transform &t2);
    };
}
#endif
