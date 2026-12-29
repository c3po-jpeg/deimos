#ifndef PLAYER_HXX
#define PLAYER_HXX

#include <unordered_map>

class Entity;

class Player
{
public:
    Player(Entity &m);
    ~Player() = default;

    enum class State
    {
        Idle,
        Walking,
        Running,
        Jumping,
        Picking
    };

    void setSate(State state) { m_currentState = state; }

    size_t getState() { return m_states.at(m_currentState); }

private:
    Entity &m_model;
    State   m_currentState;

    // map of state and assiated animation index
    std::unordered_map<State, size_t> m_states;

    
};

#endif