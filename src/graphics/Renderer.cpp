#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>
#include <glm/gtc/quaternion.hpp>
#include "graphics/Primitives.h"

#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Renderer.h"
#include "graphics/TerrainSurface.h"
#include "scene/Scene.h"

namespace {
    constexpr unsigned int ReservedOpacityUnit = 5;
    constexpr unsigned int DirectionalShadowUnit = ReservedOpacityUnit + 1;
    constexpr unsigned int SpotShadowBaseUnit = DirectionalShadowUnit + 1;
    constexpr unsigned int PointShadowBaseUnit = SpotShadowBaseUnit + LightingSettings::MaxSpotLights;
    constexpr unsigned int TerrainBlendUnit = PointShadowBaseUnit + LightingSettings::MaxPointLights;
    constexpr unsigned int TextureUnitCount = TerrainBlendUnit + 1;
    static_assert(TextureUnitCount <= 16, "Terreno y sombras deben caber en OpenGL 3.3.");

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

    void bindSurface(const Material& material, ShaderProgram& shader, bool hasUV) {
        if (material.terrainSurface()) {
            if (!hasUV) throw std::logic_error("[Terrain] Se requieren UV de superficie 0..1.");
            shader.setVector2("uTiling", material.tiling());
            shader.setInt("uAlphaMask", material.alphaMode() == AlphaMode::Mask ? 1 : 0);
            shader.setInt("uAlphaBlend", material.alphaMode() == AlphaMode::Blend ? 1 : 0);
            shader.setFloat("uAlphaCutoff", material.alphaCutoff());
            shader.setFloat("uOpacity", material.opacity());
            material.terrainSurface()->bind(shader, TerrainBlendUnit);
            return;
        }
        shader.setInt("uAlbedo",0);
        shader.setVector2("uTiling",material.tiling());
        shader.setInt("uAlphaMask",material.alphaMode()==AlphaMode::Mask?1:0);
        shader.setInt("uAlphaBlend",material.alphaMode() == AlphaMode::Blend ? 1 : 0);
        shader.setFloat("uOpacity", material.opacity());
        shader.setInt("uOpacityMap", ReservedOpacityUnit);

        const auto& opacityMap = material.opacityMap();
        const bool hasOpacityMap = hasUV && opacityMap && !opacityMap->isMissing();
        shader.setInt("uHasOpacityMap", hasOpacityMap ? 1 : 0);

        if (hasOpacityMap) {
            opacityMap->bind(ReservedOpacityUnit);
        } else {
            glActiveTexture(GL_TEXTURE0 + ReservedOpacityUnit);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        shader.setFloat("uAlphaCutoff",material.alphaCutoff());
        shader.setInt("uHasUV", hasUV ? 1 : 0);
        shader.setInt("uHasTexture", hasUV && material.texture() ? 1 : 0);
        if (hasUV && material.texture()) {
            material.texture()->bind(0);
        } else {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    }
    // Proyectar sombras depende de castsShadow(), no del modelo de iluminación.
    // Exige Material habilitado y excluye Blend, también para objetos unlit.
    void drawCasters(Scene& scene, ShaderProgram& standardShader, ShaderProgram& terrainShader) {
        for (const auto& entry : scene.objects()) {
            if (!entry->isActiveInHierarchy()) continue;

            auto* mesh = entry->getComponent<MeshRenderer>();
            auto* material = entry->getComponent<Material>();
            if (!mesh || !mesh->isEnabled() || !mesh->castsShadow() || !material || !material->isEnabled() || material->alphaMode() == AlphaMode::Blend)
                continue;

            auto& shader = material->terrainSurface() ? terrainShader : standardShader;
            shader.use();
            shader.setMatrix4("uModel", entry->transform().worldMatrix());
            bindSurface(*material, shader, mesh->mesh().hasUV());
            mesh->bindSkin(shader);
            mesh->mesh().draw();
        }
    }

    // Al salir de render(), incluso por excepción, vuelve al framebuffer de ventana
    // y desvincula programa y texturas. No recupera todo el estado OpenGL previo.
    struct RestoreFrame {
        int width, height, x, y;

        ~RestoreFrame() {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(x, y, width, height);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
            glDisable(GL_FRAMEBUFFER_SRGB);

            for (unsigned int unit = 0; unit < TextureUnitCount; ++unit) {
                glActiveTexture(GL_TEXTURE0 + unit);
                glBindTexture(GL_TEXTURE_2D, 0);
                glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
                glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
                glBindSampler(unit, 0);
            }

            glActiveTexture(GL_TEXTURE0);
            glUseProgram(0);
        }
    };

    void uploadDirectionalLight(
        ShaderProgram& shader,
        const DirectionalLight* light,
        bool shadowsEnabled,
        const glm::mat4& lightSpace) {
        shader.setFloat("uAmbient", light ? light->ambient : 0.12f);
        shader.setInt("uDirectionalEnabled", light ? 1 : 0);
        shader.setInt("uDirectionalShadows", shadowsEnabled ? 1 : 0);
        shader.setMatrix4("uDirectionalSpace", lightSpace);
        shader.setMatrix4("uDirectionalInverse", glm::inverse(lightSpace));
        shader.setFloat("uDirectionalWidth", light ? 2.0f * light->shadows.halfExtent : 1.0f);
        shader.setVector3(
            "uDirectionalDirection",
            light ? light->direction() : glm::vec3(0, -1, 0));
        shader.setVector3(
            "uDirectionalColor",
            light ? light->color : glm::vec3(1));
        shader.setFloat(
            "uDirectionalIntensity",
            light ? light->intensity : 0.0f);
        shader.setFloat(
            "uDirectionalMinimumBias",
            light ? light->shadows.minimumBias : 0.0f);
        shader.setFloat(
            "uDirectionalTexelBias",
            light ? light->shadows.texelBias : 0.0f);
    }

    void uploadPointLight(
        ShaderProgram& shader,
        std::size_t index,
        const PointLight& light) {
        const auto prefix = "uPoints[" + std::to_string(index) + "].";

        shader.setVector3(prefix + "position", light.position());
        shader.setVector3(prefix + "color", light.color);
        shader.setFloat(prefix + "intensity", light.intensity);
        shader.setFloat(prefix + "range", light.range);
        shader.setInt(prefix + "shadows", light.shadows.enabled ? 1 : 0);
        shader.setFloat(prefix + "minimumBias", light.shadows.minimumBias);
        shader.setFloat(prefix + "texelBias", light.shadows.texelBias);
    }

    void uploadSpotLight(
        ShaderProgram& shader,
        std::size_t index,
        const SpotLight& light,
        const glm::mat4& lightSpace) {
        const auto prefix = "uSpots[" + std::to_string(index) + "].";

        shader.setVector3(prefix + "position", light.position());
        shader.setVector3(prefix + "direction", light.direction());
        shader.setVector3(prefix + "color", light.color);
        shader.setFloat(prefix + "intensity", light.intensity);
        shader.setFloat(prefix + "range", light.range);
        shader.setFloat(prefix + "innerCos", std::cos(glm::radians(light.innerAngle)));
        shader.setFloat(prefix + "outerCos", std::cos(glm::radians(light.outerAngle)));
        shader.setFloat(prefix + "projectionWidth", 2.0f * std::tan(glm::radians(light.outerAngle)));
        shader.setMatrix4("uSpotInverse[" + std::to_string(index) + "]", glm::inverse(lightSpace));
        shader.setInt(prefix + "shadows", light.shadows.enabled ? 1 : 0);
        shader.setFloat(prefix + "minimumBias", light.shadows.minimumBias);
        shader.setFloat(prefix + "texelBias", light.shadows.texelBias);

        shader.setMatrix4(
            "uSpotSpace[" + std::to_string(index) + "]",
            lightSpace);
    }

    void bindDetailMaps(const Material& material, ShaderProgram& shader) {
        const std::shared_ptr<Texture2D> maps[] = {
            material.normalMap(),
            material.heightMap(),
            material.occlusionMap(),
            material.specularMap()
        };
        const char* samplers[] = {
            "uNormalMap", "uHeightMap", "uOcclusionMap", "uSpecularMap"
        };
        const char* enabled[] = {
            "uHasNormal", "uHasHeight", "uHasOcclusion", "uHasSpecular"
        };

        for (unsigned i = 0; i < 4; ++i) {
            shader.setInt(samplers[i], static_cast<int>(i + 1));
            shader.setInt(
                enabled[i],
                maps[i] && !maps[i]->isMissing() ? 1 : 0);

            if (maps[i]) {
                maps[i]->bind(i + 1);
            } else {
                glActiveTexture(GL_TEXTURE0 + i + 1);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
        }

        shader.setFloat("uNormalStrength", material.normalStrength());
        shader.setFloat("uHeightScale", material.heightScale());
        shader.setFloat("uOcclusionStrength", material.occlusionStrength());
        shader.setInt("uFlipNormalY", material.flipNormalY() ? 1 : 0);
        shader.setVector3("uSpecularColor", material.specularColor());
    }
}

Renderer::~Renderer() {
    if (dummyDepth2D_) glDeleteTextures(1, &dummyDepth2D_);
    if (dummyDepthCube_) glDeleteTextures(1, &dummyDepthCube_);
}

// ==============================
// Recursos para las pasadas de sombras
// ==============================
void Renderer::initialize(const std::filesystem::path& assets) {
    GLint fragmentTextureUnits = 0;
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &fragmentTextureUnits);
    if (fragmentTextureUnits < static_cast<GLint>(TextureUnitCount)) {
        throw std::runtime_error(
            "[Renderer] La GPU no tiene suficientes unidades de textura para las sombras.");
    }

    depthShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/shadow.vert",
        assets / "shaders/shadow.frag");
    pointDepthShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/point_shadow.vert",
        assets / "shaders/point_shadow.frag");

    terrainDepthShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/shadow.vert", assets / "shaders/shadow.frag", ShaderVariant::Terrain);
    terrainPointDepthShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/point_shadow.vert", assets / "shaders/point_shadow.frag", ShaderVariant::Terrain);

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
    skyboxShader_ = std::make_unique<ShaderProgram>(
        assets / "shaders/skybox.vert", assets / "shaders/skybox.frag");
    skyboxMesh_ = std::make_unique<Mesh>(Primitives::create(PrimitiveType::Cube));
    collisionDebug_.initialize(assets);
}

void Renderer::render(Scene& scene, const Camera& camera, int width, int height, int x, int y) {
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

    RestoreFrame restore{width, height, x, y};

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
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
        glBindSampler(unit, 0);
    }
    glActiveTexture(GL_TEXTURE0);

    // ==============================
    // Generación de mapas de sombras
    // ==============================
    const bool directionalShadow = directional && directional->shadows.enabled;

    const glm::mat4 directionalSpace = directionalShadow ? directional->lightSpaceMatrix(lighting_.resolution) : glm::mat4(1.0f);

    std::vector<glm::mat4> spotSpaces(spots.size(), glm::mat4(1.0f));
    for (std::size_t i = 0; i < spots.size(); ++i) {
        if (spots[i]->shadows.enabled)
            spotSpaces[i] = spots[i]->lightSpaceMatrix();
    }

    // Direccional y spotlight comparten la pasada de profundidad proyectada;
    // cambia la matriz de proyección. El bias de comparación se aplica en lit.frag.
    auto renderProjectedShadow =
        [&](ShadowMap& map, const glm::mat4& matrix) {
            map.resize(lighting_.resolution);
            map.begin();
            depthShader_->use();
            depthShader_->setMatrix4("uLightSpace", matrix);
            terrainDepthShader_->use();
            terrainDepthShader_->setMatrix4("uLightSpace", matrix);
            drawCasters(scene, *depthShader_, *terrainDepthShader_);
        };

    if (directionalShadow) {
        renderProjectedShadow(
            directionalMaps_[0],
            directionalSpace);
    }

    for (std::size_t i = 0; i < spots.size(); ++i) {
        if (!spots[i]->shadows.enabled) continue;

        renderProjectedShadow(
            spotMaps_[i],
            spotSpaces[i]);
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
            pointDepthShader_->use();
            pointDepthShader_->setMatrix4("uLightSpace", matrices[face]);
            terrainPointDepthShader_->use();
            terrainPointDepthShader_->setVector3("uLightPosition", light->position());
            terrainPointDepthShader_->setFloat("uRange", light->range);
            terrainPointDepthShader_->setMatrix4("uLightSpace", matrices[face]);
            drawCasters(scene, *pointDepthShader_, *terrainPointDepthShader_);
        }
    }

    // ==============================
    // Vinculación de mapas para iluminación
    // ==============================
    // Convención: 0..4 = albedo y mapas de detalle, 5 = opacidad, 6 = sombra direccional,
    // 7..10 = spotlight, 11..14 = puntuales. Terrain usa arreglos en 0..5
    // y blend map en 15; las unidades de sombras no cambian.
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
    glViewport(x, y, width, height);

    // Los shaders entregan color lineal para convertirlo al framebuffer sRGB.
    // Las pasadas de sombras almacenan datos y mantienen esta conversión desactivada.
    glEnable(GL_FRAMEBUFFER_SRGB);

    const auto view = camera.viewMatrix();
    const auto projection = camera.projectionMatrix(static_cast<float>(width) / height);

    struct DrawItem {
        GameObject* object;
        MeshRenderer* drawable;
        Material* material;
        float viewDepth;
    };

    std::vector<DrawItem> opaqueItems;
    std::vector<DrawItem> blendItems;
    const auto cameraPosition = camera.transform().worldPosition();

    for (const auto& entry : scene.objects()) {
        auto& object = *entry;
        if (!object.isActiveInHierarchy()) continue;

        auto* drawable = object.getComponent<MeshRenderer>();
        if (!drawable || !drawable->isEnabled()) continue;

        auto* material = object.getComponent<Material>();
        if (!material)
            throw std::logic_error("[Renderer] Falta Material en " + object.name());
        if (!material->isEnabled()) continue;
        const bool terrain = static_cast<bool>(material->terrainSurface());
        if (terrain != (material->shader().variant() == ShaderVariant::Terrain) ||
            (terrain && material->shading() != ShadingModel::BlinnPhong))
            throw std::logic_error("[Terrain] Material requiere variante Terrain y BlinnPhong.");

        DrawItem item{
            &object,
            drawable,
            material,
            0.0f
        };

        if (material->alphaMode() == AlphaMode::Blend) {
            // Orden aproximado por geometría, no por pivote. Para skinning conserva
            // el centro original: no representa los extremos de cada pose deformada.
            const auto center = view * object.transform().worldMatrix() *
                glm::vec4(drawable->mesh().localCenter(), 1.0f);
            item.viewDepth = -center.z;
            blendItems.push_back(item);
        } else {
            opaqueItems.push_back(item);
        }
    }

    std::stable_sort(
        blendItems.begin(),
        blendItems.end(),
        [](const DrawItem& a, const DrawItem& b) {
            return a.viewDepth > b.viewDepth;
        });

    const auto drawItem = [&](const DrawItem& item) {
        auto& object = *item.object;
        auto* drawable = item.drawable;
        auto* material = item.material;

        const auto model = object.transform().worldMatrix();
        auto& shader = material->shader();

        shader.use();
        shader.setMatrix4("uModel", model);
        shader.setMatrix4("uView", view);
        shader.setMatrix4("uProjection", projection);
        shader.setVector3("uColor", material->color());
        bindSurface(*material, shader, drawable->mesh().hasUV());

        if (material->shading() == ShadingModel::BlinnPhong) {
            shader.setVector3("uViewPosition", cameraPosition);
            shader.setFloat("uSpecular", material->specular());
            shader.setFloat("uShininess", material->shininess());

            if (!material->terrainSurface()) bindDetailMaps(*material, shader);
            shader.setInt("uDirectionalMap", DirectionalShadowUnit);

            for (unsigned i = 0; i < LightingSettings::MaxPointLights; ++i) {
                shader.setInt(
                    "uPointMaps[" + std::to_string(i) + "]",
                    static_cast<int>(PointShadowBaseUnit + i));
            }
            for (unsigned i = 0; i < LightingSettings::MaxSpotLights; ++i) {
                shader.setInt(
                    "uSpotMaps[" + std::to_string(i) + "]",
                    static_cast<int>(SpotShadowBaseUnit + i));
            }
            shader.setInt("uFiltered", lighting_.filtered ? 1 : 0);
            shader.setFloat("uFilterRadius", lighting_.filterRadius);
            shader.setFloat("uShadowResolution", static_cast<float>(lighting_.resolution));

            uploadDirectionalLight(
                shader, directional, directionalShadow, directionalSpace);

            shader.setInt("uPointCount", static_cast<int>(points.size()));
            for (std::size_t i = 0; i < points.size(); ++i) {
                uploadPointLight(shader, i, *points[i]);
            }

            shader.setInt("uSpotCount", static_cast<int>(spots.size()));
            for (std::size_t i = 0; i < spots.size(); ++i) {
                uploadSpotLight(shader, i, *spots[i], spotSpaces[i]);
            }
        }

        drawable->bindSkin(shader);
        drawable->mesh().draw();
    };

    for (const auto& item : opaqueItems) {
        drawItem(item);
    }

    renderSkybox(scene, view, projection);

    if (!blendItems.empty()) {
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        for (const auto& item : blendItems) {
            drawItem(item);
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // Pasada final independiente, después de opacos, recortes y transparencias.
    collisionDebug_.render(scene, view, projection);
}

// Pasada aislada: no participa en luces, drawCasters ni la lista de GameObjects.
void Renderer::renderSkybox(const Scene& scene, const glm::mat4& view, const glm::mat4& projection) {
    const auto* sky = scene.skybox();
    if (!sky || !sky->enabled) return;

    struct RestoreSkybox {
        GLint program, vao, activeTexture, cube, sampler, depthFunc;
        GLboolean depthMask, depthTest, cull, blend, seamless;
        RestoreSkybox() {
            glGetIntegerv(GL_CURRENT_PROGRAM, &program);
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
            glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
            glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
            glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
            depthTest = glIsEnabled(GL_DEPTH_TEST);
            cull = glIsEnabled(GL_CULL_FACE);
            blend = glIsEnabled(GL_BLEND);
            seamless = glIsEnabled(GL_TEXTURE_CUBE_MAP_SEAMLESS);
            glActiveTexture(GL_TEXTURE0);
            glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &cube);
            glGetIntegerv(GL_SAMPLER_BINDING, &sampler);
        }
        ~RestoreSkybox() {
            glUseProgram(static_cast<GLuint>(program));
            glBindVertexArray(static_cast<GLuint>(vao));
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(cube));
            glBindSampler(0, static_cast<GLuint>(sampler));
            glActiveTexture(static_cast<GLenum>(activeTexture));
            glDepthFunc(static_cast<GLenum>(depthFunc));
            glDepthMask(depthMask);
            set(GL_DEPTH_TEST, depthTest);
            set(GL_CULL_FACE, cull);
            set(GL_BLEND, blend);
            set(GL_TEXTURE_CUBE_MAP_SEAMLESS, seamless);
        }
        static void set(GLenum capability, GLboolean enabled) {
            if (enabled) glEnable(capability); else glDisable(capability);
        }
    } restore;

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    glBindSampler(0, 0);
    sky->bind(0); // Solo cambia el target CUBE_MAP; conserva 2D/ARRAY y sombras 6..14.
    skyboxShader_->use();
    skyboxShader_->setInt("uSkybox", 0);
    skyboxShader_->setMatrix4("uView", glm::mat4(glm::mat3(view)));
    skyboxShader_->setMatrix4("uProjection", projection);
    skyboxShader_->setMatrix4("uRotation", glm::mat4_cast(glm::quat(glm::radians(sky->rotation))));
    skyboxShader_->setVector3("uColor", sky->color);
    skyboxShader_->setFloat("uIntensity", sky->intensity);
    skyboxMesh_->draw();
}
