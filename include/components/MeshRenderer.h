#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "graphics/Mesh.h"
#include "graphics/Model.h"
#include "scene/Component.h"

class MeshRenderer final : public Component {
public:
    // ==============================
    // Geometría compartida
    // ==============================
    // Renderiza un Mesh compartido entre una o más instancias.
    explicit MeshRenderer(std::shared_ptr<Mesh> mesh) : mesh_(std::move(mesh)) {
        if (!mesh_)
            throw std::invalid_argument("[MeshRenderer] Se requiere una malla.");
    }
    const Mesh& mesh() const { return *mesh_; }
    const GeometryBounds& geometryBounds() const;

    // Excluye de las pasadas de sombras, pero permite recibirlas con un material iluminado.
    void setCastsShadow(bool value) { castsShadow_ = value; }
    bool castsShadow() const { return castsShadow_; }
    void bindSkin(ShaderProgram& shader) const;

private:
    friend class Model;
    // Varios objetos pueden compartir una misma geometría en GPU.
    std::shared_ptr<Mesh> mesh_;
    bool castsShadow_ = true;
    std::shared_ptr<const Model> model_;
    std::shared_ptr<ModelPose> pose_;
    std::size_t node_ = 0, meshIndex_ = 0;
    mutable std::vector<glm::mat4> paletteCache_;
    mutable std::uint64_t paletteRevision_ = 0;
    mutable bool paletteCached_ = false;
};