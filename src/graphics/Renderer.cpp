#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Renderer.h"
#include "scene/Scene.h"

namespace {
    constexpr unsigned int DirectionalShadowUnit = 5; // 0..4: mapas de material
    constexpr unsigned int SpotShadowBaseUnit = 6;
    constexpr unsigned int PointShadowBaseUnit =
        SpotShadowBaseUnit + LightingSettings::MaxSpotLights;
    constexpr unsigned int TextureUnitCount =
        PointShadowBaseUnit + LightingSettings::MaxPointLights;

    // ==============================
    // Selección de luces, emisores de sombras y limpieza del estado
    // ==============================
    template<class T>
    std::vector<T*> collectLights(Scene& scene, std::size_t maximum, const char* name) {
        std::vector<T*> result;

        for (const auto& entry : scene.objects()) {
            if (!entry->isActiveInHierarchy()) continue;

            auto* light = entry->getComponent<T>();
            if (!light || !light->isEnabled()) continue;

            if (result.size() == maximum) {
                throw std::logic_error(
                    std::string("[Renderer] Se excedió el máximo de luces activas de tipo ") + name);
            }
            result.push_back(light);
        }
        return result;
    }

    // Proyectar sombras depende de castsShadow(), no del modelo de iluminación.
    // También se exige un Material presente y habilitado, incluso para objetos unlit.
    void bindSurface(const Material& material, ShaderProgram& shader) {
        shader.setInt("uAlbedo",0);
        shader.setInt("uHasTexture",material.texture()?1:0);
        shader.setVector2("uTiling",material.tiling());
        shader.setInt("uAlphaMask",material.alphaMode()==AlphaMode::Mask?1:0);
        shader.setFloat("uAlphaCutoff",material.alphaCutoff());
        if (material.texture()) material.texture()->bind(0);
        else { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,0); }
    }
    void drawCasters(Scene& scene, ShaderProgram& shader) {
        for (const auto& entry : scene.objects()) {
            if (!entry->isActiveInHierarchy()) continue;

            auto* mesh = entry->getComponent<MeshRenderer>();
            auto* material = entry->getComponent<Material>();
            if (!mesh || !mesh->isEnabled() || !mesh->castsShadow() ||
                !material || !material->isEnabled()) {
                continue;
            }

            shader.setMatrix4("uModel", entry->transform().worldMatrix());
            bindSurface(*material,shader);
            mesh->bindSkin(shader);
            mesh->mesh().draw();
        }
    }

    // Al salir de render(), incluso por excepción, vuelve al framebuffer de ventana
    // y desvincula programa y texturas. No recupera todo el estado OpenGL previo.
    struct RestoreFrame {
        int width, height;

        ~RestoreFrame() {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, width, height);
            glDisable(GL_FRAMEBUFFER_SRGB);

            for (unsigned int unit = 0; unit < TextureUnitCount; ++unit) {
                glActiveTexture(GL_TEXTURE0 + unit);
                glBindTexture(GL_TEXTURE_2D, 0);
                glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            }

            glActiveTexture(GL_TEXTURE0);
            glUseProgram(0);
        }
    };
}

Renderer::~Renderer() {
    if (dummyDepth2D_) glDeleteTextures(1, &dummyDepth2D_);
    if (dummyDepthCube_) glDeleteTextures(1, &dummyDepthCube_);
}

// ==============================
// Recursos para las pasadas de sombras
// ==============================
void Renderer::initialize(const std::filesystem::path& assets) {
    depthShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/shadow.vert",
        assets / "shaders/shadow.frag");
    pointDepthShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/point_shadow.vert",
        assets / "shaders/point_shadow.frag");

    // Mantiene mapas válidos cuando una sombra está desactivada. El valor 1 representa
    // la profundidad máxima; cada sampler conserva su unidad y su tipo de textura.
    const float clearDepth = 1.0f;

    glGenTextures(1, &dummyDepth2D_);
    glBindTexture(GL_TEXTURE_2D, dummyDepth2D_);
    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 1, 1, 0,
        GL_DEPTH_COMPONENT, GL_FLOAT, &clearDepth);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenTextures(1, &dummyDepthCube_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, dummyDepthCube_);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
    for (int face = 0; face < 6; ++face) {
        glTexImage2D(
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_R32F, 1, 1, 0,
            GL_RED, GL_FLOAT, &clearDepth);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void Renderer::render(Scene& scene, const Camera& camera, int width, int height) {
    // ==============================
    // Validación y preparación del fotograma
    // ==============================
    if (width <= 0 || height <= 0) return;
    if (!depthShader_ || !pointDepthShader_)
        throw std::logic_error("[Renderer] Falta initialize.");

    auto directionals = collectLights<DirectionalLight>(
        scene, LightingSettings::MaxDirectionalLights, "DirectionalLight");
    auto points = collectLights<PointLight>(
        scene, LightingSettings::MaxPointLights, "PointLight");
    auto spots = collectLights<SpotLight>(
        scene, LightingSettings::MaxSpotLights, "SpotLight");

    auto* directional = directionals.empty() ? nullptr : directionals.front();

    for (auto* light : points) light->validate();
    for (auto* light : spots) light->validate();

    GLint fragmentTextureUnits = 0;
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &fragmentTextureUnits);
    if (fragmentTextureUnits < static_cast<GLint>(TextureUnitCount)) {
        throw std::runtime_error(
            "[Renderer] La GPU no tiene suficientes unidades de textura para las sombras.");
    }

    // Un mismo tamaño debe ser válido para mapas 2D y cubemaps.
    GLint textureLimit = 0, cubeLimit = 0, viewport[2]{};
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &textureLimit);
    glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &cubeLimit);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS, viewport);
    const int limit = std::min({textureLimit, cubeLimit, viewport[0], viewport[1]});
    if (lighting_.resolution < 1 || lighting_.resolution > limit) {
        throw std::invalid_argument(
            "[Renderer] Resolución global fuera del límite GPU: " + std::to_string(limit));
    }

    RestoreFrame restore{width, height};

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FRAMEBUFFER_SRGB);

    for (unsigned int unit = 0; unit < TextureUnitCount; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    }
    glActiveTexture(GL_TEXTURE0);

    // ==============================
    // Generación de mapas de sombras
    // ==============================
    const bool directionalShadow =
        directional && directional->shadows.enabled;

    const glm::mat4 directionalSpace =
        directional ? directional->lightSpaceMatrix() : glm::mat4(1.0f);

    std::vector<glm::mat4> spotSpaces;
    spotSpaces.reserve(spots.size());
    for (auto* light : spots) {
        spotSpaces.push_back(light->lightSpaceMatrix());
    }

    // Direccional y spotlight comparten la pasada de profundidad proyectada;
    // cambia la matriz de proyección. El bias de comparación se aplica en lit.frag.
    auto renderProjectedShadow =
        [&](ShadowMap& map, const glm::mat4& matrix, const char* label) {
            map.resize(lighting_.resolution, label);
            map.begin();
            depthShader_->use();
            depthShader_->setMatrix4("uLightSpace", matrix);
            drawCasters(scene, *depthShader_);
        };

    if (directionalShadow) {
        renderProjectedShadow(
            directionalMaps_[0],
            directionalSpace,
            "Sombras direccionales");
    }

    for (std::size_t i = 0; i < spots.size(); ++i) {
        if (!spots[i]->shadows.enabled) continue;

        renderProjectedShadow(
            spotMaps_[i],
            spotSpaces[i],
            "Sombras spotlight");
    }

    for (std::size_t i = 0; i < points.size(); ++i) {
        auto* light = points[i];
        if (!light->shadows.enabled) continue;

        pointMaps_[i].resize(lighting_.resolution);
        const auto matrices = light->shadowMatrices();

        pointDepthShader_->use();
        pointDepthShader_->setVector3("uLightPosition", light->position());
        pointDepthShader_->setFloat("uRange", light->range);

        // Se dibujan seis vistas desde la misma posición. Cada cara almacena
        // distancia radial normalizada para el muestreo posterior.
        for (unsigned int face = 0; face < 6; ++face) {
            pointMaps_[i].beginFace(face);
            pointDepthShader_->setMatrix4("uLightSpace", matrices[face]);
            drawCasters(scene, *pointDepthShader_);
        }
    }

    // ==============================
    // Vinculación de mapas para iluminación
    // ==============================
    // Convención: 0..4 = material, 5 = sombra direccional,
    // después los mapas spotlight y, finalmente, los mapas puntuales.
    if (directionalShadow) {
        directionalMaps_[0].bind(DirectionalShadowUnit);
    } else {
        glActiveTexture(GL_TEXTURE0 + DirectionalShadowUnit);
        glBindTexture(GL_TEXTURE_2D, dummyDepth2D_);
    }

    for (std::size_t i = 0; i < LightingSettings::MaxSpotLights; ++i) {
        const unsigned int unit =
            SpotShadowBaseUnit + static_cast<unsigned int>(i);

        if (i < spots.size() && spots[i]->shadows.enabled) {
            spotMaps_[i].bind(unit);
        } else {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D, dummyDepth2D_);
        }
    }

    for (std::size_t i = 0; i < LightingSettings::MaxPointLights; ++i) {
        const unsigned int unit =
            PointShadowBaseUnit + static_cast<unsigned int>(i);

        if (i < points.size() && points[i]->shadows.enabled) {
            pointMaps_[i].bind(unit);
        } else {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_CUBE_MAP, dummyDepthCube_);
        }
    }

    // ==============================
    // Dibujo desde la cámara
    // ==============================
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);

    // Los shaders entregan color lineal para convertirlo al framebuffer sRGB.
    // Las pasadas de sombras almacenan datos y mantienen esta conversión desactivada.
    glEnable(GL_FRAMEBUFFER_SRGB);

    const auto view = camera.viewMatrix();
    const auto projection =
        camera.projectionMatrix(static_cast<float>(width) / height);

    for (const auto& entry : scene.objects()) {
        auto& object = *entry;
        if (!object.isActiveInHierarchy()) continue;

        auto* drawable = object.getComponent<MeshRenderer>();
        if (!drawable || !drawable->isEnabled()) continue;

        auto* material = object.getComponent<Material>();
        if (!material)
            throw std::logic_error("[Renderer] Falta Material en " + object.name());
        if (!material->isEnabled()) continue;

        const auto model = object.transform().worldMatrix();
        auto& shader = material->shader();

        shader.use();
        shader.setMatrix4("uModel", model);
        shader.setMatrix4("uView", view);
        shader.setMatrix4("uProjection", projection);
        shader.setVector3("uColor", material->color());
        bindSurface(*material,shader);

        if (material->shading() == ShadingModel::BlinnPhong) {
            // lit.vert necesita invertir la matriz de normales; una escala singular lo impide.
            if (std::abs(glm::determinant(glm::mat3(model))) < 1e-10f) {
                throw std::logic_error(
                    "[Renderer] Escala singular en " + object.name());
            }

            shader.setVector3(
                "uViewPosition",
                camera.transform().worldPosition());
            shader.setVector2("uTiling", material->tiling());
            shader.setFloat("uSpecular", material->specular());
            shader.setFloat("uShininess", material->shininess());
            shader.setInt("uAlbedo", 0);
            shader.setInt("uHasTexture", material->texture() ? 1 : 0);

            if (material->texture()) {
                material->texture()->bind(0);
            } else {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, 0);
            }

            const std::shared_ptr<Texture2D> maps[]={
                material->normalMap(),material->heightMap(),material->occlusionMap(),material->specularMap()};
            const char* samplers[]={"uNormalMap","uHeightMap","uOcclusionMap","uSpecularMap"};
            const char* enabled[]={"uHasNormal","uHasHeight","uHasOcclusion","uHasSpecular"};
            for (unsigned i=0;i<4;++i) {
                shader.setInt(samplers[i],static_cast<int>(i+1));
                shader.setInt(enabled[i],maps[i] && !maps[i]->isMissing()?1:0);
                if(maps[i]) maps[i]->bind(i+1);
                else { glActiveTexture(GL_TEXTURE0+i+1); glBindTexture(GL_TEXTURE_2D,0); }
            }
            shader.setFloat("uNormalStrength",material->normalStrength());
            shader.setFloat("uHeightScale",material->heightScale());
            shader.setFloat("uOcclusionStrength",material->occlusionStrength());
            shader.setInt("uFlipNormalY",material->flipNormalY()?1:0);
            shader.setVector3("uSpecularColor",material->specularColor());
            shader.setInt("uDirectionalMap", DirectionalShadowUnit);
            // Todos los samplers activos deben tener unidades de tipo compatible,
            // incluso las luces que no participan en este fotograma.
            for (unsigned i=0;i<LightingSettings::MaxPointLights;++i)
                shader.setInt("uPointMaps["+std::to_string(i)+"]",static_cast<int>(PointShadowBaseUnit+i));
            for (unsigned i=0;i<LightingSettings::MaxSpotLights;++i)
                shader.setInt("uSpotMaps["+std::to_string(i)+"]",static_cast<int>(SpotShadowBaseUnit+i));
            shader.setInt("uFiltered", lighting_.filtered ? 1 : 0);

            // El ambiente se suma una sola vez; sin direccional activa se usa 0.12.
            shader.setFloat("uAmbient", directional ? directional->ambient : 0.12f);

            shader.setInt("uDirectionalEnabled", directional ? 1 : 0);
            shader.setInt("uDirectionalShadows", directionalShadow ? 1 : 0);
            shader.setMatrix4("uDirectionalSpace", directionalSpace);
            shader.setVector3(
                "uDirectionalDirection",
                directional ? directional->direction() : glm::vec3(0, -1, 0));
            shader.setVector3(
                "uDirectionalColor",
                directional ? directional->color : glm::vec3(1));
            shader.setFloat(
                "uDirectionalIntensity",
                directional ? directional->intensity : 0.0f);
            shader.setFloat(
                "uDirectionalMinimumBias",
                directional ? directional->shadows.minimumBias : 0.0f);
            shader.setFloat(
                "uDirectionalSlopeBias",
                directional ? directional->shadows.slopeBias : 0.0f);

            shader.setInt("uPointCount", static_cast<int>(points.size()));
            for (std::size_t i = 0; i < points.size(); ++i) {
                const auto prefix =
                    "uPoints[" + std::to_string(i) + "].";
                const auto* light = points[i];

                shader.setVector3(prefix + "position", light->position());
                shader.setVector3(prefix + "color", light->color);
                shader.setFloat(prefix + "intensity", light->intensity);
                shader.setFloat(prefix + "range", light->range);
                shader.setInt(
                    prefix + "shadows",
                    light->shadows.enabled ? 1 : 0);
                shader.setFloat(
                    prefix + "minimumBias",
                    light->shadows.minimumBias);
                shader.setFloat(
                    prefix + "slopeBias",
                    light->shadows.slopeBias);
                shader.setInt(
                    "uPointMaps[" + std::to_string(i) + "]",
                    static_cast<int>(PointShadowBaseUnit + i));
            }

            shader.setInt("uSpotCount", static_cast<int>(spots.size()));
            for (std::size_t i = 0; i < spots.size(); ++i) {
                const auto prefix =
                    "uSpots[" + std::to_string(i) + "].";
                const auto* light = spots[i];

                shader.setVector3(prefix + "position", light->position());
                shader.setVector3(prefix + "direction", light->direction());
                shader.setVector3(prefix + "color", light->color);
                shader.setFloat(prefix + "intensity", light->intensity);
                shader.setFloat(prefix + "range", light->range);
                shader.setFloat(
                    prefix + "innerCos",
                    std::cos(glm::radians(light->innerAngle)));
                shader.setFloat(
                    prefix + "outerCos",
                    std::cos(glm::radians(light->outerAngle)));
                shader.setInt(
                    prefix + "shadows",
                    light->shadows.enabled ? 1 : 0);
                shader.setFloat(
                    prefix + "minimumBias",
                    light->shadows.minimumBias);
                shader.setFloat(
                    prefix + "slopeBias",
                    light->shadows.slopeBias);

                shader.setMatrix4(
                    "uSpotSpace[" + std::to_string(i) + "]",
                    spotSpaces[i]);
                shader.setInt(
                    "uSpotMaps[" + std::to_string(i) + "]",
                    static_cast<int>(SpotShadowBaseUnit + i));
            }
        }

        drawable->bindSkin(shader);
        drawable->mesh().draw();
    }
}