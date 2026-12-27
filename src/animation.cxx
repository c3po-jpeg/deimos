#include "headers/animation.hxx"
#include "headers/model.hxx"

void AnimationController::update(Model &model, float deltaTime)
{
    const auto &nodes = model.getNodes();

    //  start from the rest pose, so unanimated parts keep their place
    m_pose.resize(nodes.size());
    for(size_t n = 0; n < nodes.size(); ++n)
        m_pose.setLocalTransform(n, nodes[n].rest);

    //  the clip overwrites the T, R or S of every node it animates
    auto &clips = model.getAnimationClips();
    if(m_clip < clips.size())
        m_time =  clips[m_clip].sample(m_pose, m_time + deltaTime * m_speed);

    // local -> global: apply each parent in turn
    m_globals.resize(nodes.size());
    for(size_t n = 0; n < nodes.size(); ++n)
    {
        deimos::Mat4x4 global = m_pose.getLocalTransform(n).toMat4x4();

        for (auto p = nodes[n].parent; p; p = nodes[*p].parent)
            global = m_pose.getLocalTransform(*p).toMat4x4() * global;

        m_globals[n] = global;
    }

    // joint matrix = where the joint is now * inverse of where it was bound
    const auto &skins = model.getSkins();
    m_palettes.resize(skins.size());
    for (size_t s = 0; s < skins.size(); ++s)
    {
        const Skin &skin = skins[s];
        m_palettes[s].resize(skin.joints.size());
        for (size_t j = 0; j < skin.joints.size(); ++j)
            m_palettes[s][j] = (m_globals[skin.joints[j]] * skin.inverseBindMatrices[j]).transpose();
    }
}