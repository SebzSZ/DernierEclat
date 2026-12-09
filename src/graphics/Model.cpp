#include <algorithm>
#include <stdexcept>

#include "graphics/Model.h"
#include "components/Animator.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "scene/Scene.h"

const GeometryBounds& Model::meshReferenceBounds(std::size_t nodeIndex, std::size_t meshIndex) const {
    const auto& node = nodes_.at(nodeIndex);
    const auto found = std::find(node.meshes.begin(), node.meshes.end(), meshIndex);
    if (found == node.meshes.end()) throw std::out_of_range("[Model] La malla no pertenece al nodo.");
    return node.referenceBounds.at(static_cast<std::size_t>(found - node.meshes.begin()));
}

GameObject& Model::instantiate(Scene& scene, const std::string& name, std::shared_ptr<ShaderProgram> shader) const {
    if (!shader) throw std::invalid_argument("[Model] Falta shader.");
    const auto self = shared_from_this();
    auto* root = scene.createObject(name);
    try {
        auto pose = std::make_shared<ModelPose>();
        pose->global.resize(nodes_.size());
        std::vector<GameObject*> objects;
        std::vector<GameObject::ID> ids;
        for (std::size_t i = 0; i < nodes_.size(); ++i) {
            const auto& node = nodes_[i];
            auto* obj = scene.createObject(node.name);
            obj->setParent(node.parent < 0 ? root : objects.at(static_cast<std::size_t>(node.parent)));
            obj->transform().setLocalMatrix(node.local);
            obj->geometryModel_ = self;
            obj->geometryNode_ = i;
            objects.push_back(obj);
            ids.push_back(obj->id());
            pose->global[i] = node.parent < 0
                                  ? node.local
                                  : pose->global[static_cast<std::size_t>(node.parent)] * node.local;
            for (auto meshIndex : node.meshes) {
                const auto& part = meshes_.at(meshIndex);
                auto* draw = scene.createObject(node.name + "/mesh_" + std::to_string(meshIndex));
                draw->setParent(obj);
                auto& renderer = draw->addComponent<MeshRenderer>(part.mesh);
                renderer.model_ = self;
                renderer.pose_ = pose;
                renderer.node_ = i;
                renderer.meshIndex_ = meshIndex;
                const auto& source = materials_.at(part.material);
                auto& material = draw->addComponent<Material>(shader, source.color, ShadingModel::BlinnPhong);
                material.setTexture(source.albedo);
                material.setSpecular(source.specular, source.shininess);
                material.setSpecularColor(source.specularColor);
                material.setNormalMap(source.normal);
                material.setHeightMap(source.height);
                material.setOcclusionMap(source.occlusion);
                material.setSpecularMap(source.specularMap);
                material.setOpacity(source.opacity);
                material.setOpacityMap(source.opacityMap);
                // Sin un modo explícito del formato: factor parcial -> Blend;
                // mapas de cobertura -> Mask. El llamador puede cambiar el modo
                // mediante Material::setAlphaMode() después de instanciar.
                if (source.opacity < 1.0f) {
                    material.setAlphaMode(AlphaMode::Blend);
                } else if ((source.opacityMap && !source.opacityMap->isMissing()) ||
                           (source.albedo && !source.albedo->isMissing() &&
                            source.albedo->hasTransparency())) {
                    material.setAlphaMode(AlphaMode::Mask);
                }
            }
        }
        if (!clips_.empty()) {
            // No make_unique: el constructor es privado y solo Model tiene acceso.
            root->addComponent(std::unique_ptr<Component>(new Animator(self, pose, std::move(ids))));
        }
        return *root;
    } catch (...) {
        scene.destroyObject(root); // La escena recoge el subárbol; no flush dentro de callbacks.
        throw;
    }
}
