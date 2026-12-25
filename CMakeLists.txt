cmake_minimum_required(VERSION 3.21)

project(Hellfire LANGUAGES C CXX)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

option(HELLFIRE_BUILD_TESTS "Build Hellfire tests" ON)
option(WITH_EDITOR "Build the Engine with Editor support" OFF)

include(FetchContent)

FetchContent_Declare(cstring_view GIT_REPOSITORY https://github.com/bemanproject/cstring_view.git GIT_TAG v0.1.0)
FetchContent_Declare(fmt GIT_REPOSITORY https://github.com/fmtlib/fmt.git GIT_TAG 12.1.0)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm GIT_TAG 1.0.3)
FetchContent_Declare(entt GIT_REPOSITORY https://github.com/skypjack/entt.git GIT_TAG v4.0.0)
FetchContent_Declare(magic_enum GIT_REPOSITORY https://github.com/Neargye/magic_enum.git GIT_TAG v0.9.8)
FetchContent_Declare(enkiTS GIT_REPOSITORY https://github.com/dougbinks/enkiTS.git GIT_TAG v1.12)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.5.1)

set(ENKITS_BUILD_C_INTERFACE OFF CACHE BOOL "" FORCE)
set(ENKITS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(cstring_view)
FetchContent_MakeAvailable(fmt)
FetchContent_MakeAvailable(glm)
FetchContent_MakeAvailable(entt)
FetchContent_MakeAvailable(magic_enum)
FetchContent_MakeAvailable(enkiTS)
FetchContent_MakeAvailable(glfw)

target_compile_definitions(glm INTERFACE
    GLM_ENABLE_EXPERIMENTAL
    GLM_FORCE_EXPLICIT_CTOR
)

target_compile_definitions(EnTT INTERFACE
    ENTT_ID_TYPE=std::uint64_t
    ENTT_USE_ATOMIC
)

target_include_directories(EnTT INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/ThirdParty"
)

if (HELLFIRE_BUILD_TESTS)
    enable_testing()

    FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.15.3)
    FetchContent_MakeAvailable(Catch2)

    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
endif()

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Source/Engine")
if (WITH_EDITOR)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Source/Editor")
endif()
