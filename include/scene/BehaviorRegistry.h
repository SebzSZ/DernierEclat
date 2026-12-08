#pragma once

#include <memory>
#include <string>

#include "scene/Component.h"
#include "scene/BehaviorParameters.h"

class Application;
class Input;
struct LightingSettings;

// Servicios prestados por Application; el contexto no transfiere su propiedad.
struct BehaviorContext {
    Input& input;
    LightingSettings& lighting;
    Application& application; // transiciones, cierre y acceso al Canvas de la escena
};

// Enlaza un descriptor sin construir componentes. El descriptor y su nombre
// deben permanecer vivos mientras se use el registro; aquí se declaran estáticos.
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
    static std::unique_ptr<Component> create(const std::string& name, BehaviorContext& context, const BehaviorParameters& parameters = {});
};
