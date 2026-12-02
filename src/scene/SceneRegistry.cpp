#include <cstring>
#include <stdexcept>

#include "scene/SceneRegistry.h"
#include "core/Application.h"

// ==============================
// Registro de montajes sin ejecutarlos
// ==============================
const SceneRegistration*& SceneRegistration::head() {
    static const SceneRegistration* first = nullptr;
    return first;
}

SceneRegistration::SceneRegistration(const char* name, Builder builder) noexcept
    : name_(name), builder_(builder), next_(head()) {
    head() = this;
}

// ==============================
// Validación durante el arranque
// ==============================
void SceneRegistry::validate() {
    for (auto* entry = SceneRegistration::head(); entry; entry = entry->next_) {
        if (!entry->name_ || !*entry->name_ || !entry->builder_)
            throw std::logic_error("[SceneRegistry] Registro incompleto.");
        for (auto* other = entry->next_; other; other = other->next_)
            if (other->name_ && std::strcmp(entry->name_, other->name_) == 0)
                throw std::logic_error("[SceneRegistry] Nombre repetido: " + std::string(entry->name_));
    }
}

// ==============================
// Montaje de la única escena inicial
// ==============================
void SceneRegistry::build(const std::string& name, Application& app, const std::filesystem::path& assets) {
    validate();
    if (app.scene().objectCount() != 0)
        throw std::logic_error("[SceneRegistry] El montaje inicial requiere una escena vacía.");
    for (auto* entry = SceneRegistration::head(); entry; entry = entry->next_) {
        if (name != entry->name_) continue;
        try {
            entry->builder_(app, assets);
            return;
        } catch (const std::exception& e) {
            throw std::runtime_error("[SceneRegistry] " + name + ": " + e.what());
        }
    }
    throw std::invalid_argument("[SceneRegistry] No existe la escena: " + name);
}
