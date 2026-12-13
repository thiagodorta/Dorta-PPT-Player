cmake_minimum_required(VERSION 3.20)
project(DortaPPTPlayer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(FFGL_BUILD_EXAMPLE_PLUGINS OFF)

include(FetchContent)

FetchContent_Declare(
    ffgl
    GIT_REPOSITORY https://github.com/resolume/ffgl.git
)

FetchContent_MakeAvailable(ffgl)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

add_library(DortaPPTPlayer SHARED
    src/DortaPPTPlayer.cpp
)

target_link_libraries(DortaPPTPlayer PRIVATE
    ffgl::sdk
    OpenGL::GL
    GLEW::GLEW
    ole32
    oleaut32
    windowscodecs
)

set_target_properties(DortaPPTPlayer PROPERTIES
    PREFIX ""
    OUTPUT_NAME "DortaPPTPlayer"
)
