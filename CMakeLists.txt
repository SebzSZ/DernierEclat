cmake_minimum_required(VERSION 3.16)
project(DernierEclat LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# ==============================
# Descarga de GLFW
# ==============================
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

# ==============================
# Opciones de compilación de GLFW
# ==============================
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

# ==============================
# Descarga de GLM
# ==============================
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

# ==============================
# Opciones de compilación de GLM
# ==============================
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glm)

# ==============================
# Configuración de la aplicación
# ==============================
file(GLOB BEHAVIOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scripts/*.cpp"
)
file(GLOB CUSTOM_SCENE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp"
)

add_executable(DernierEclat
    src/main.cpp
    src/core/Application.cpp
    src/core/Paths.cpp
    src/core/Input.cpp
    src/core/Window.cpp
    src/core/glad.c
    src/scene/Component.cpp
    src/scene/BehaviorRegistry.cpp
    src/scene/SceneRegistry.cpp
    src/scene/GameObject.cpp
    src/scene/Scene.cpp
    src/scene/Transform.cpp
    src/graphics/Mesh.cpp
    src/graphics/Primitives.cpp
    src/graphics/ShaderProgram.cpp
    src/graphics/Renderer.cpp
    src/graphics/Texture2D.cpp
    src/graphics/TextureLoader.cpp
    src/graphics/StbImage.cpp
    src/graphics/ShadowMap.cpp
    src/components/DirectionalLight.cpp
    src/components/Camera.cpp
    ${BEHAVIOR_SOURCES}
    ${CUSTOM_SCENE_SOURCES}
)

# ==============================
# Enlaces y opciones de compilación
# ==============================
target_include_directories(DernierEclat PRIVATE include include/stb)
target_link_libraries(DernierEclat PRIVATE glfw glm::glm)
target_compile_features(DernierEclat PRIVATE cxx_std_17)
target_compile_definitions(DernierEclat PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(DernierEclat PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
set_target_properties(DernierEclat PROPERTIES CXX_EXTENSIONS OFF)

# ==============================
# Recursos junto al ejecutable
# ==============================
add_custom_target(DernierEclatAssets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:DernierEclat>/assets"
    COMMENT "Copiando shaders y texturas"
    VERBATIM
)

add_dependencies(DernierEclatAssets DernierEclat)