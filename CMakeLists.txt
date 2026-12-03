cmake_minimum_required(VERSION 3.16)
project(DernierEclat LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# ==============================
# Dependencia GLFW
# ==============================
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

# ==============================
# Dependencia GLM
# ==============================
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glm)

# ==============================
# Configuración de la aplicación
# ==============================
# Incorpora los scripts y montajes al ejecutable para que sus registros estáticos
# participen en el arranque, incluso sin llamadas directas a sus funciones.
file(GLOB BEHAVIOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scripts/*.cpp"
)
file(GLOB CUSTOM_SCENE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp"
)

add_executable(DernierEclat
    src/main.cpp
    src/components/Camera.cpp
    src/components/DirectionalLight.cpp
    src/components/PointLight.cpp
    src/components/SpotLight.cpp
    src/core/Application.cpp
    src/core/glad.c
    src/core/Input.cpp
    src/core/Paths.cpp
    src/core/Window.cpp
    src/graphics/Mesh.cpp
    src/graphics/Primitives.cpp
    src/graphics/Renderer.cpp
    src/graphics/ShaderProgram.cpp
    src/graphics/ShadowCubeMap.cpp
    src/graphics/ShadowMap.cpp
    src/graphics/StbImage.cpp
    src/graphics/Texture2D.cpp
    src/graphics/TextureLoader.cpp
    src/scene/BehaviorRegistry.cpp
    src/scene/Component.cpp
    src/scene/GameObject.cpp
    src/scene/Scene.cpp
    src/scene/SceneRegistry.cpp
    src/scene/Transform.cpp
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
target_compile_options(DernierEclat PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8;/W4>"
    "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Wpedantic>"
)
set_target_properties(DernierEclat PROPERTIES CXX_EXTENSIONS OFF)

# ==============================
# Recursos junto al ejecutable
# ==============================
# Copia los assets junto al binario para coincidir con las rutas de Application.
add_custom_command(TARGET DernierEclat POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:DernierEclat>/assets"
    COMMENT "Copiando shaders y texturas"
    VERBATIM
)