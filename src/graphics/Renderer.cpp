#include <cmath>
#include <stdexcept>

#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Renderer.h"
#include "scene/Scene.h"

// ==============================
// Programa de profundidad compartido
// ==============================
void Renderer::initialize(const std::filesystem::path& assets) {
    depthShader_ = std::make_unique<ShaderProgram>(assets / "shaders/shadow.vert", assets / "shaders/shadow.frag");
}

// ==============================
// Pasadas de sombras y objetos opacos
// ==============================
void Renderer::render(Scene& scene, const Camera& camera, int width, int height) {
    if (width <= 0 || height <= 0) return;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FRAMEBUFFER_SRGB);

    DirectionalLight* light = nullptr;
    for (const auto& entry : scene.objects()) {
        if (!entry->isActiveInHierarchy() || entry->isPendingDestroy()) continue;
        auto* candidate = entry->getComponent<DirectionalLight>();
        if (!candidate || !candidate->isEnabled()) continue;
        if (light) throw std::logic_error("[Renderer] Solo se admite una DirectionalLight activa.");
        light = candidate;
    }
    glm::mat4 lightSpace(1.0f);
    if (light) {
        if (!depthShader_) throw std::logic_error("[Renderer] Falta initialize antes de renderizar sombras.");
        lightSpace = light->lightSpaceMatrix();
        shadowMap_.resize(light->shadows.resolution);

        // Evita leer una textura mientras se escribe en ella.
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        shadowMap_.begin();
        depthShader_->use();
        depthShader_->setMatrix4("uLightSpace", lightSpace);
        for (const auto& entry : scene.objects()) {
            if (!entry->isActiveInHierarchy() || entry->isPendingDestroy()) continue;
            auto* mesh = entry->getComponent<MeshRenderer>();
            auto* material = entry->getComponent<Material>();
            if (!mesh || !mesh->isEnabled() || !mesh->castsShadow() || !material || !material->isEnabled()) continue;
            depthShader_->setMatrix4("uModel", entry->transform().worldMatrix());
            mesh->mesh().draw();
        }
    }

    // Recupera el destino y tamaño de la ventana después de las sombras.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    const auto view = camera.viewMatrix();
    const auto projection = camera.projectionMatrix(static_cast<float>(width) / height);
    for (const auto& entry : scene.objects()) {
        auto& object = *entry;
        if (!object.isActiveInHierarchy() || object.isPendingDestroy()) continue;
        auto* drawable = object.getComponent<MeshRenderer>();
        if (!drawable || !drawable->isEnabled()) continue;
        auto* material = object.getComponent<Material>();
        if (!material) throw std::logic_error("[Renderer] Falta Material en " + object.name());
        if (!material->isEnabled()) continue;

        const auto model = object.transform().worldMatrix();
        auto& shader = material->shader();
        shader.use();
        shader.setMatrix4("uModel", model);
        shader.setMatrix4("uView", view);
        shader.setMatrix4("uProjection", projection);
        shader.setVector3("uColor", material->color());
        if (material->shading() == ShadingModel::BlinnPhong) {
            if (std::abs(glm::determinant(glm::mat3(model))) < 1e-10f)
                throw std::logic_error("[Renderer] Escala singular: no se pueden transformar normales en " + object.name());
            shader.setVector3("uViewPosition", camera.transform().worldPosition());
            shader.setVector2("uTiling", material->tiling());
            shader.setFloat("uSpecular", material->specular());
            shader.setFloat("uShininess", material->shininess());
            shader.setInt("uAlbedo", 0);
            shader.setInt("uHasTexture", material->texture() ? 1 : 0);
            if (material->texture()) material->texture()->bind(0);
            else {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            shader.setInt("uShadowMap", 1);
            shader.setInt("uHasLight", light ? 1 : 0);
            shader.setMatrix4("uLightSpace", lightSpace);
            shader.setVector3("uLightDirection", light ? light->direction() : glm::vec3(0, -1, 0));
            shader.setVector3("uLightColor", light ? light->color : glm::vec3(1));
            shader.setFloat("uLightIntensity", light ? light->intensity : 0.0f);
            shader.setFloat("uAmbient", light ? light->ambient : 0.12f);
            shader.setFloat("uMinimumBias", light ? light->shadows.minimumBias : 0.0f);
            shader.setFloat("uSlopeBias", light ? light->shadows.slopeBias : 0.0f);
            shader.setInt("uFiltered", light && light->shadows.filtered ? 1 : 0);
            if (light) shadowMap_.bind(1);
        }
        drawable->mesh().draw();
    }
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}
