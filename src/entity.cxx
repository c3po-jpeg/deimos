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
    Mat4x4 mat = transform.toMat4x4();

    if (model)
    {
        for (auto &mesh : model->getMeshes())
        {
            VkBuffer vb = mesh.vertexBuffer();
            VkBuffer ib = mesh.indexBuffer();
            uint32_t vc = mesh.vertexCount();
            uint32_t ic = mesh.indexCount();

            if (mesh.getMaterailHandle().has_value())
            {
                RenderJob(
                    vb, ib,
                    vc, ic,
                    mat, &std::make_optional(model->getMaterials()[mesh.getMaterailHandle().value()]));
            }
        }
    }
}