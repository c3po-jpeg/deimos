#ifndef ENTITY_HXX
#define ENTITY_HXX

#include <memory>
#include <vector>
#include <optional>

#include "../../math/headers/transform.hxx"
#include "../../renderer/headers/drawable.hxx"

typedef size_t BodyHandle;

struct Entity
{
    Entity() = default;

    void translate(Vector3f translation);
    void rotate(Quat rotation);
    void scale(Vector3f scaling);

    std::shared_ptr<class Model> model = nullptr;
    Transform                    transform{};
    std::optional<BodyHandle>    body = std::nullopt;
    bool                         isStatic = false;

    void collect(std::vector<RenderJob> &out) const;
};
#endif