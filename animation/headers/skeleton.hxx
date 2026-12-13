#ifndef SKELETON_H
#define SKELETON_H

#include "../../math/headers/mat4.hxx"
#include "pose.hxx"
#include <string>

namespace deimos
{
    class Skeleton
    {
    public:
        Skeleton();
        ~Skeleton() {}

        Pose restPose;
        std::vector<Mat4x4> inversePose;
        std::vector<std::string> jointNames;
    };
}
#endif