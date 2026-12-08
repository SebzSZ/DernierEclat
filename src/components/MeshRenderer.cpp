#include <cmath>

#include "components/MeshRenderer.h"
#include "graphics/ShaderProgram.h"

const GeometryBounds& MeshRenderer::geometryBounds() const {
    return model_ ? model_->meshReferenceBounds(node_, meshIndex_) : mesh_->localBounds();
}

void MeshRenderer::bindSkin(ShaderProgram& shader) const {
    if (!model_ || model_->meshes()[meshIndex_].bones.empty()) {
        shader.setInt("uSkinned", 0);
        return;
    }
    const auto& bones = model_->meshes()[meshIndex_].bones;
    const auto& node = pose_->global[node_];
    if (!paletteCached_ || paletteRevision_ != pose_->revision) {
        if (std::abs(glm::determinant(node)) < 1e-12f) {
            throw std::runtime_error(
                "[Skin] Transformacion singular en nodo de malla.");
        }

        const auto inverseNode = glm::inverse(node);
        paletteCache_.clear();
        paletteCache_.reserve(bones.size());

        for (const auto& bone : bones) {
            paletteCache_.push_back(
                inverseNode * pose_->global[bone.node] * bone.offset);
        }

        paletteRevision_ = pose_->revision;
        paletteCached_ = true;
    }

    shader.setBones(paletteCache_);
    shader.setInt("uSkinned", 1);
}
