#include <cstring>
#include <stdexcept>

#include "scene/BehaviorRegistry.h"

// ==============================
// Registro de descriptores sin crear componentes
// ==============================
const BehaviorRegistration*& BehaviorRegistration::head() {
    static const BehaviorRegistration* first = nullptr;
    return first;
}

BehaviorRegistration::BehaviorRegistration(const char* name, Factory factory) noexcept
    : name_(name), factory_(factory), next_(head()) {
    // Antes de main solo se enlazan descriptores estáticos, sin usar OpenGL.
    head() = this;
}

// ==============================
// Validación durante el arranque
// ==============================
void BehaviorRegistry::validate() {
    for (auto* entry = BehaviorRegistration::head(); entry; entry = entry->next_) {
        if (!entry->name_ || !*entry->name_ || !entry->factory_)
            throw std::logic_error("[BehaviorRegistry] Registro incompleto.");
        for (auto* other = entry->next_; other; other = other->next_)
            if (other->name_ && std::strcmp(entry->name_, other->name_) == 0)
                throw std::logic_error("[BehaviorRegistry] Nombre repetido: " + std::string(entry->name_));
    }
}

// ==============================
// Creación diferida mediante fábrica
// ==============================
std::unique_ptr<Component> BehaviorRegistry::create(const std::string& name, BehaviorContext& context,
                                                    const BehaviorParameters& parameters) {
    validate();
    for (auto* entry = BehaviorRegistration::head(); entry; entry = entry->next_) {
        if (name != entry->name_) continue;
        try {
            auto component = entry->factory_(context, parameters);
            if (!component) throw std::logic_error("La fábrica devolvió nullptr.");
            return component;
        } catch (const std::exception& e) {
            throw std::runtime_error("[BehaviorRegistry] " + name + ": " + e.what());
        }
    }
    throw std::invalid_argument("[BehaviorRegistry] No existe el comportamiento: " + name);
}
