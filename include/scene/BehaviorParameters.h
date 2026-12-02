#pragma once

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <unordered_map>

class BehaviorParameters {
public:
    // ==============================
    // Parámetros numéricos del comportamiento
    // ==============================
    using Values = std::unordered_map<std::string, float>;
    BehaviorParameters(std::initializer_list<Values::value_type> values = {}) {
        for (const auto& value : values)
            if (!values_.emplace(value).second)
                throw std::invalid_argument("[Parameters] Parámetro repetido: " + value.first);
    }

    float get(const std::string& name, float fallback) const {
        const auto found = values_.find(name);
        return found != values_.end() ? found->second : fallback;
    }

    // ==============================
    // Detección de nombres incorrectos
    // ==============================
    void allowOnly(std::initializer_list<const char*> names) const {
        for (const auto& value : values_) {
            bool accepted = false;
            for (const char* name : names)
                if (value.first == name) { accepted = true; break; }
            if (!accepted)
                throw std::invalid_argument("Parámetro desconocido: " + value.first);
        }
    }

private:
    // ==============================
    // Estado interno
    // ==============================
    Values values_;
};
