cmake_minimum_required(VERSION 3.22)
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

# Assimp fijado a una versión reproducible; no se enlazan DLL antiguas de CGA.
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.2.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(assimp)

# Compatibilidad de Assimp 5.2.0 con MinGW:
# Compression.h utiliza size_t sin incluir <cstddef>.
if(MINGW)
    target_compile_options(assimp PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:-include>"
        "$<$<COMPILE_LANGUAGE:CXX>:cstddef>"
    )
endif()

# FreeType 2.13.3, compilado con el mismo toolchain (sin DLL de CGA).
set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(freetype
    URL "${CMAKE_CURRENT_SOURCE_DIR}/third_party/freetype-2.13.3.tar.gz"
    URL_HASH SHA256=bc5c898e4756d373e0d991bab053036c5eb2aa7c0d5c67e8662ddc6da40c4103
)
FetchContent_MakeAvailable(freetype)

# OpenAL Soft compartido; conserva las bibliotecas estáticas existentes.
set(LIBTYPE SHARED CACHE STRING "OpenAL Soft library type" FORCE)
set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
set(ALSOFT_EAX OFF CACHE BOOL "" FORCE)
set(ALSOFT_BUILD_ROUTER OFF CACHE BOOL "" FORCE)
set(ALSOFT_BUILD_IMPORT_LIB OFF CACHE BOOL "" FORCE)
set(ALSOFT_UPDATE_BUILD_VERSION OFF CACHE BOOL "" FORCE)
FetchContent_Declare(openal_soft
    URL "${CMAKE_CURRENT_SOURCE_DIR}/third_party/openal-soft-1.23.1.tar.gz"
    URL_HASH SHA256=dfddf3a1f61059853c625b7bb03de8433b455f2f79f89548cbcbd5edca3d4a4a
)
FetchContent_MakeAvailable(openal_soft)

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
    src/collision/CollisionQueries.cpp
    src/collision/CollisionGeometry.cpp
    src/collision/CollisionSystem.cpp
    src/collision/CollisionMovement.cpp
    src/audio/AudioClip.cpp
    src/audio/AudioSystem.cpp
    src/components/AudioSource.cpp
    src/components/Collider.cpp
    src/components/Animator.cpp
    src/components/MeshRenderer.cpp
    src/graphics/Model.cpp
    src/graphics/ModelLoader.cpp
    src/ui/Canvas.cpp
    src/ui/Font.cpp
    src/ui/CanvasRenderer.cpp
    src/game/GameHud.cpp
    src/game/MainMenuScene.cpp
    src/game/GameScene.cpp
    src/game/VictoryScene.cpp
    src/game/DefeatScene.cpp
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
    src/graphics/CollisionDebugRenderer.cpp
    src/graphics/Mesh.cpp
    src/graphics/Primitives.cpp
    src/graphics/Renderer.cpp
    src/graphics/Skybox.cpp
    src/graphics/ShaderProgram.cpp
    src/graphics/ShadowCubeMap.cpp
    src/graphics/ShadowMap.cpp
    src/graphics/StbImage.cpp
    src/graphics/Texture2D.cpp
    src/graphics/TextureLoader.cpp
    src/graphics/TerrainSurface.cpp
    src/graphics/Terrain.cpp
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
target_link_libraries(DernierEclat PRIVATE glfw glm::glm assimp freetype OpenAL::OpenAL)
target_compile_features(DernierEclat PRIVATE cxx_std_17)
target_compile_definitions(DernierEclat PRIVATE GLFW_INCLUDE_NONE GLM_ENABLE_EXPERIMENTAL)
target_compile_options(DernierEclat PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8;/W4>"
    "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Wpedantic>"
)
set_target_properties(DernierEclat PROPERTIES CXX_EXTENSIONS OFF)

# ==============================
# Recursos junto al ejecutable
# ==============================
# Se ejecuta también sin reenlazado y conserva los archivos de contenido idéntico.
# TARGET_FILE_DIR mantiene los recursos junto al binario en cada configuración.
add_custom_target(DernierEclatAssets
    COMMAND ${CMAKE_COMMAND}
        "-DASSETS_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "-DASSETS_DESTINATION=$<TARGET_FILE_DIR:DernierEclat>/assets"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/SyncAssets.cmake"
    COMMENT "Sincronizando assets"
    VERBATIM
)
add_dependencies(DernierEclat DernierEclatAssets)

# Controles temporales: OFF elimina tanto el componente como la leyenda.
option(DERNIER_CANVAS_DEBUG_CONTROLS "Controles provisionales de Canvas" ON)
if(DERNIER_CANVAS_DEBUG_CONTROLS)
    target_sources(DernierEclat PRIVATE src/game/CanvasDebugControls.cpp)
    target_compile_definitions(DernierEclat PRIVATE DERNIER_CANVAS_DEBUG_CONTROLS)
endif()


# Copia OpenAL32.dll junto al ejecutable también al reconstruir solo la DLL.
if(WIN32)
    add_custom_target(DernierEclatAudioRuntime
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:OpenAL>" "$<TARGET_FILE_DIR:DernierEclat>"
        DEPENDS OpenAL
        VERBATIM
    )
    add_dependencies(DernierEclat DernierEclatAudioRuntime)
endif()

# Comprobación provisional en GameScene; OFF conserva la Skybox sin controles ni cristal.
option(DERNIER_SKYBOX_DEBUG_CONTROLS "Controles provisionales de Skybox" ON)
if(DERNIER_SKYBOX_DEBUG_CONTROLS)
    target_compile_definitions(DernierEclat PRIVATE DERNIER_SKYBOX_DEBUG_CONTROLS)
endif()
