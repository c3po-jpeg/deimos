add_executable(deimos
    main.cxx
    scene.cxx
    application.cxx
    camera.cxx
    gui.cxx
    physicsWorld.cxx
)

target_link_libraries(deimos
    PRIVATE
        Vulkan::Vulkan
        SDL3::SDL3
        deimos_math   
        deimos_renderer
        deimos_geometry
        Jolt::Jolt
        imgui            
)

target_include_directories(deimos
    PRIVATE
        ../renderer/headers
        ../geometry/headers
)
