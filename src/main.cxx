#include <iostream>
#include "headers/application.hxx"
#include "headers/scene.hxx"

int main(void /* int argc, char *argv[] */)
{
    try
    {
        constexpr int WINDOW_WIDTH = 800;
        constexpr int WINDOW_HEIGHT = 600;

        // Initialize application (Vulkan, SDL, rendering pipeline)

        Application app("Deimos", WINDOW_WIDTH, WINDOW_HEIGHT);
        Scene scene(app.getCore(), WINDOW_WIDTH, WINDOW_HEIGHT);
        // app.toggleWireframe(); // Start in wireframe mode for debugging

        // add container(sand box) to scene
        // bottom
        scene.addBox(
            0.0f, -5.0f, 0.0f,
            20.0f, 1.0f, 20.0f,
            Material::stone({0.5f, 0.5f, 0.5f}), 500.0f, true);
        // left
        scene.addBox(
            -10.5f, -3.0f, 0.0f,
            1.0f, 5.0f, 20.0f,
            Material::stone({0.5f, 0.5f, 0.5f}), 500.0f, true);
        // right
        scene.addBox(
            10.5f, -3.0f, 0.0f,
            1.0f, 5.0f, 20.0f,
            Material::stone({0.5f, 0.5f, 0.5f}), 500.0f, true);
        // front
        scene.addBox(
            0.0f, -3.0f, 10.5f,
            22.0f, 5.0f, 1.0f,
            Material::stone({0.5f, 0.5f, 0.5f}), 500.0f, true);
        // back
        scene.addBox(
            0.0f, -3.0f, -10.5f,
            22.0f, 5.0f, 1.0f,
            Material::stone({0.5f, 0.5f, 0.5f}), 500.0f, true);

        for (int i = 0; i <= 12; i++)
        {
            float z = -6.0 + float(i);
            for (int j = 0; j <= 12; j++)
            {
                float x = -6.0 + float(j);
                for (int k = 10; k <= 12; k++)
                {
                    float y = 6.0 + float(k);
                    scene.addCubeSphere(
                        x, y, z,
                        0.5f, 10,
                        Material::rubber({1.0f, 1.0f, 1.0f}),
                        3.0f);
                }
            }
        }

        app.run(scene);

        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Exception caught: " << e.what() << std::endl;
        return 1;
    }
}
