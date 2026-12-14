add_executable(HellfireEngineTests
    Assertion.cpp
    Camera.cpp
    GlobalTransform.cpp
    Hash.cpp
    Input.cpp
    Logger.cpp
    Rotator.cpp
    StringId.cpp
    System.cpp
    SystemGraph.cpp
    Time.cpp
    Transform.cpp
    Units.cpp
    UUIDv4.cpp
)

target_link_libraries(HellfireEngineTests PRIVATE
    Hellfire::Engine
    Catch2::Catch2WithMain
)

catch_discover_tests(HellfireEngineTests)
