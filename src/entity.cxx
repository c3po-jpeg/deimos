#include "headers/entity.hxx"

void Entity::translate(deimos::Vec3f translation)
{
    transform.translation = translation;
}

void Entity::rotate(deimos::Quat rotation)
{
    transform.orientation = rotation;
}

void Entity::scale(deimos::Vec3f scaling)
{
    transform.scaling = scaling;
}

void Entity::collect(std::vector<RenderJob> &out) const
{
    if (!model)
        return;

    deimos::Mat4x4 root = transform.toMat4x4();
    if (model->normalize() == Normalization::UnitSize)
        root = root * model->bounds().normalizationMat();


    auto &nodes = model->getNodes();
    for (size_t n = 0; n < nodes.size();  ++n)
    {
        if (!nodes[n].meshIndex)
            continue;

        const MeshRange     &range = model->getMeshRanges()[*nodes[n].meshIndex];
        const deimos::Mat4x4 world = root * model->globalTransform(n);

        for (size_t i = range.first; i < range.first + range.count; ++i)
        {
            const Mesh &mesh = model->getMeshes()[i];

            out.push_back(RenderJob(
                mesh.vertexBuffer(), mesh.indexBuffer(), 
                mesh.vertexCount(),  mesh.indexCount(), 
                world.transpose(),   mesh.material()));
        }
    }
}