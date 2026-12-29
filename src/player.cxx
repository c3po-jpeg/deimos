#include "headers/player.hxx"
#include "headers/entity.hxx"

#include "../animation/headers/clip.hxx"

#include <iostream>
#include <string>
#include <vector>

namespace
{
    size_t findClip(std::vector<deimos::Clip> clips, std::string name)
    {
        return 0;
    }
}

Player::Player(Entity &m)
    : m_model(m), m_currentState(State::Idle)
{
}