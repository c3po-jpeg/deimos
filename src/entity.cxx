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

    const deimos::Mat4x4 world = transform.toMat4x4().transpose();

    for (const Mesh &mesh : model->getMeshes())
    {
        VkBuffer vb         = mesh.vertexBuffer();
        VkBuffer ib         = mesh.indexBuffer();
        uint32_t vc         = mesh.vertexCount();
        uint32_t ic         = mesh.indexCount();
        MaterialId material = mesh.material();

        out.push_back(RenderJob(vb, ib, vc, ic, world, material));
    }
}