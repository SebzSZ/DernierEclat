#pragma once

#include <memory>
#include <string>

#include "scene/Component.h"
#include "scene/BehaviorParameters.h"

class Input;

// ==============================
// Servicios disponibles al construir comportamientos
// ==============================
struct BehaviorContext {
    Input& input;
};

// ==============================
// Declaración local de una fábrica
// ==============================
class BehaviorRegistration {
public:
    using Factory = std::unique_ptr<Component> (*)(BehaviorContext&, const BehaviorParameters&);
    BehaviorRegistration(const char* name, Factory factory) noexcept;
    BehaviorRegistration(const BehaviorRegistration&) = delete;
    BehaviorRegistration& operator=(const BehaviorRegistration&) = delete;

private:
    friend class BehaviorRegistry;
    const char* name_;
    Factory factory_;
    const BehaviorRegistration* next_;
    static const BehaviorRegistration*& head();
};

class BehaviorRegistry {
public:
    // ==============================
    // Consulta y construcción
    // ==============================
    static void validate();
    static std::unique_ptr<Component> create(const std::string& name, BehaviorContext& context,
                                             const BehaviorParameters& parameters = {});
};
