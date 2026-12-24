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

    deimos::Mat4x4 world = deimos::Mat4x4::identity();

    switch (model->normalize())
    {
    case Normalization::None:
            world = transform.toMat4x4().transpose();
        break;
    case Normalization::UnitSize:
            world = (
                transform.toMat4x4() * 
                model->bounds().normalizationMat()).transpose();
        break;
    default:
        break;
    }

    for (const Mesh &mesh : model->getMeshes())
    {
        VkBuffer   vb       = mesh.vertexBuffer();
        VkBuffer   ib       = mesh.indexBuffer();
        uint32_t   vc       = mesh.vertexCount();
        uint32_t   ic       = mesh.indexCount();
        MaterialId material = mesh.material();

        out.push_back(RenderJob(vb, ib, vc, ic, world, material));
    }
}