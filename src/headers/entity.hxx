#ifndef ENTITY_HXX
#define ENTITY_HXX

#include "../../math/headers/transform.hxx"

class Entity
{
public:
    Entity() = default;

    void translate(Vector3f translation);
    void rotate(Quat rotation);
    void scale(Vector3f scaling);

    class Shape *shape = nullptr;
    Transform transform;

};
#endif