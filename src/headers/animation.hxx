#ifndef ANIMATION_CONTROLLER_HXX
#define ANIMATION_CONTROLLER_HXX

#include <cstddef>
#include <vector>


#include "../../animation/headers/clip.hxx"
#include "../../animation/headers/pose.hxx"
#include "../../math/headers/mat4.hxx"

class Model;

class AnimationController
{
public:
    AnimationController()  = default;
    ~AnimationController() = default;

    void play(size_t clip)
    {
        m_clip = clip;
        m_time = 0.0f;
    }

    void setSpeed(float speed)
    {
        m_speed = speed;
    }

    void update(Model &model, float deltaTime);

    // global matrix per node (row-major)
    const std::vector<deimos::Mat4x4> &globals() const { return m_globals; }

    // joint matrices for one skin, transposed(column major) ready for the GPU
    const std::vector<deimos::Mat4x4> &palette(size_t skin) const { return m_palettes[skin]; }

private:
    deimos::Pose                             m_pose;
    std::vector<deimos::Mat4x4>              m_globals;
    std::vector<std::vector<deimos::Mat4x4>> m_palettes;
    size_t                                   m_clip  = 0;
    float                                    m_time  = 0.0f;
    float                                    m_speed = 1.0f;
};

#endif