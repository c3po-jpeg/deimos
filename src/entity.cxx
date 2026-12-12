#include "headers/entity.hxx"
#include "headers/model.hxx"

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

void Entity::collect(std::vector<RenderJob> &out) const
{
    if (!model)
        return;

    const Mat4x4 world = transform.toMat4x4();

    for (const Mesh &mesh : model->getMeshes())
    {
        VkBuffer vb = mesh.vertexBuffer();
        VkBuffer ib = mesh.indexBuffer();
        uint32_t vc = mesh.vertexCount();
        uint32_t ic = mesh.indexCount();
        MaterialId material = mesh.material();

        RenderJob(
            vb, ib,
            vc, ic,
            world, material);
    }
}