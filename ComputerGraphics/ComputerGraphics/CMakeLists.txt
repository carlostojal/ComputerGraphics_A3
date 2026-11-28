cmake_minimum_required(VERSION 3.21)

project(ComputerGraphics LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(glm CONFIG QUIET)

# The Visual Studio project ships GLM alongside the source tree.
if(NOT TARGET glm::glm)
    find_path(GLM_INCLUDE_DIR glm/glm.hpp
        HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../libraries/glm"
        REQUIRED
    )
    add_library(glm_headers INTERFACE)
    target_include_directories(glm_headers INTERFACE "${GLM_INCLUDE_DIR}")
    add_library(glm::glm ALIAS glm_headers)
endif()

add_executable(ComputerGraphics
    src/mesh-loader.cpp
    mgl/mglApp.cpp
    mgl/mglCamera.cpp
    mgl/mglError.cpp
    mgl/mglMesh.cpp
    mgl/mglShader.cpp
)

target_compile_features(ComputerGraphics PRIVATE cxx_std_20)
set_target_properties(ComputerGraphics PROPERTIES CXX_EXTENSIONS OFF)
target_compile_definitions(ComputerGraphics PRIVATE $<$<CONFIG:Debug>:DEBUG>)
target_link_libraries(ComputerGraphics PRIVATE
    OpenGL::GL
    GLEW::GLEW
    glfw
    glm::glm
    assimp::assimp
)

set_property(TARGET ComputerGraphics PROPERTY
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

if(WIN32)
    add_custom_command(TARGET ComputerGraphics POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:ComputerGraphics>
            $<TARGET_FILE_DIR:ComputerGraphics>
        COMMAND_EXPAND_LISTS
    )
endif()
