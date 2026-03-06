cmake_minimum_required(VERSION 3.20)
project(TempleRiseEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
find_package(OpenGL REQUIRED)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)
FetchContent_MakeAvailable(glfw)

add_executable(temple_rise
    src/main.cpp
    src/engine/Application.cpp
    src/engine/World.cpp
    src/engine/CombatSystem.cpp
)

target_include_directories(temple_rise PRIVATE include)
target_link_libraries(temple_rise PRIVATE glfw OpenGL::GL)
if(APPLE)
    target_compile_definitions(temple_rise PRIVATE GL_SILENCE_DEPRECATION)
endif()

if(MSVC)
    target_compile_options(temple_rise PRIVATE /W4 /permissive-)
else()
    target_compile_options(temple_rise PRIVATE -Wall -Wextra -Wpedantic)
endif()
