#include <iostream>
#include "headers/application.hxx"
#include "headers/scene.hxx"
#include "headers/physicsWorld.hxx"
#include "../renderer/headers/patterns.hxx"

int main(void /* int argc, char *argv[] */)
{
    try
    {
        constexpr int WINDOW_WIDTH = 800;
        constexpr int WINDOW_HEIGHT = 600;

        // Initialize application (Vulkan, SDL, rendering pipeline)

        Application app("Deimos", WINDOW_WIDTH, WINDOW_HEIGHT);
        Scene scene(app.getCore(), app.getMaterialPool(), WINDOW_WIDTH, WINDOW_HEIGHT);
        //app.toggleWireframe(); // Start in wireframe mode for debugging

        // make each pattern once and reuse its id
        const TextureId floorGrid = Patterns::grid(
            app.getMaterialPool(), {255, 255, 255, 255}, {170, 170, 170, 255});
        
        const TextureId checkered = Patterns::checker(
            app.getMaterialPool(), {231, 231, 100, 255}, {231, 100, 100, 255});

        for (int i = 0; i <= 12; i++)
        {
            float z = -6.0 + float(i);
            for (int j = 0; j <= 12; j++)
            {
                float x = -6.0 + float(j);
                for (int k = 0; k <= 3; k++)
                {
                    float y = 6.0 + float(k);

                    auto desc     = SpawnDesc{
                        .shape    = SphereDesc{.radius = 0.5f, .subdivisions = 10},
                        .material = Material::textured(checkered, 2),
                        .position = {x, y, z},
                    };
                    scene.spawn(desc);
                }
            }
        }
        
        // model loading
        scene.spawn(SpawnDesc{
            .shape    = ModelDesc{
                .path = "models/astronaut/scene.gltf", 
                .size = 4.0f},
            .position = {0.0f, 1.0f, -2.0f},
            .physics  = {.kind = BodyKind::Static} 
        });

        // add container(sand box) to scene
        // bottom
        auto desc = SpawnDesc{
            .shape    = BoxDesc{{400.0f, 0.5f, 400.0f}},
            .material = Material::textured(floorGrid, 40.0f),
            .col      = std::make_optional<deimos::Color3f>({1.0f, 1.0f, 1.0f}),
            .position = {0.0f, -5.0f, 0.0f},
            .physics  = {.kind = BodyKind::Static}};

        scene.spawn(desc);
        /* // left
        desc.shape    = BoxDesc{{1.0f, 5.0f, 20.0f}};
        desc.position = {-10.5f, -3.0f, 0.0f};
        scene.spawn(desc);
        // right
        desc.position = {10.5f, -3.0f, 0.0f};
        scene.spawn(desc);
        // front
        desc.shape    = BoxDesc{{22.0f, 5.0f, 1.0f}};
        desc.position = {0.0f, -3.0f, 10.5f};
        scene.spawn(desc);
        // back
        desc.position = {0.0f, -3.0f, -10.5f};
        scene.spawn(desc); */

        

        app.run(scene);

        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Exception caught: " << e.what() << std::endl;
        return 1;
    }
}
