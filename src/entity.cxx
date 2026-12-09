#include "headers/entity.hxx"

void Entity::translate(Vector3f translation)
{
    transform.translation = translation;
}

void Entity::rotate(Quat rotation)
{
    transform.orientation = rotation;
}

void Entity::scale(Vector3f scaling)
{
    transform.scaling = scaling;
}