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

    const auto &nodes   = model->getNodes();
    const auto &globals = anim.globals();
    const bool animated = globals.size() == nodes.size();

    for (size_t n = 0; n < nodes.size();  ++n)
    {
        if (!nodes[n].meshIndex)
            continue;

        const MeshRange     &range = model->getMeshRanges()[*nodes[n].meshIndex];
        const deimos::Mat4x4 world = root * (animated ? globals[n] : model->globalTransform(n));

        for (size_t i = range.first; i < range.first + range.count; ++i)
        {
            const Mesh &mesh = model->getMeshes()[i];

            RenderJob job(
                mesh.vertexBuffer(), mesh.indexBuffer(), 
                mesh.vertexCount(),  mesh.indexCount(), 
                world.transpose(),   mesh.material());

            if (animated && nodes[n].skinIndex && mesh.skinBuffer() != VK_NULL_HANDLE)
            {
                // the joints already place the vertices: leave the node transform out
                job.model      = root.transpose();
                job.skinBuffer = mesh.skinBuffer();
                job.palette    = &anim.palette(*nodes[n].skinIndex);
            }
                

            out.push_back(job);
        }
    }
}