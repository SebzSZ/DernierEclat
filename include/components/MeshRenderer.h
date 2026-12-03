#pragma once

#include <memory>
#include <stdexcept>
#include <utility>

#include "graphics/Mesh.h"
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

    // Excluye de las pasadas de sombras, pero permite recibirlas con un material iluminado.
    void setCastsShadow(bool value) { castsShadow_ = value; }
    bool castsShadow() const { return castsShadow_; }

private:
    // Varios objetos pueden compartir una misma geometría en GPU.
    std::shared_ptr<Mesh> mesh_;
    bool castsShadow_ = true;
};