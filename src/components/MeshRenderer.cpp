#include <cmath>

#include "components/MeshRenderer.h"
#include "graphics/ShaderProgram.h"

void MeshRenderer::bindSkin(ShaderProgram& shader) const {
    if (!model_ || model_->meshes()[meshIndex_].bones.empty()) {
        shader.setInt("uSkinned", 0);
        return;
    }
    const auto& bones = model_->meshes()[meshIndex_].bones;
    const auto& node = pose_->global[node_];
    if (std::abs(glm::determinant(node)) < 1e-12f)
        throw std::runtime_error("[Skin] Transformacion singular en nodo de malla.");
    const auto inverseNode = glm::inverse(node);
    std::vector<glm::mat4> palette;
    palette.reserve(bones.size());
    for (const auto& bone : bones)
        palette.push_back(inverseNode * pose_->global[bone.node] * bone.offset);
    shader.setBones(palette);
    shader.setInt("uSkinned", 1);
}
