add_executable(HellfireEngineTests
    Assertion.cpp
    Camera.cpp
    CommandBuffer.cpp
    CommandList.cpp
    CommandQueue.cpp
    ConstructibleFromInitializerList.cpp
    EntityReference.cpp
    GlobalTransform.cpp
    GraphicsPipelineDescription.cpp
    Hash.cpp
    Input.cpp
    Logger.cpp
    ResourceTable.cpp
    Rotator.cpp
    Scene.cpp
    SceneCommands.cpp
    Std140.cpp
    StringId.cpp
    System.cpp
    SystemGraph.cpp
    TextureDescription.cpp
    Time.cpp
    Transform.cpp
    TransformPropagationSystem.cpp
    UniqueResource.cpp
    Units.cpp
    UUIDv4.cpp
    VersionedComponent.cpp
    VertexLayout.cpp
    Window.cpp
    WindowManager.cpp
)

target_link_libraries(HellfireEngineTests PRIVATE
    Hellfire::Engine
    Catch2::Catch2WithMain
    glfw
)

target_compile_definitions(HellfireEngineTests PRIVATE
    GLFW_INCLUDE_NONE
)

catch_discover_tests(HellfireEngineTests)
