#pragma once

#include <initializer_list>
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
            values_.emplace(value);
    }

    float get(const std::string& name, float fallback) const {
        const auto found = values_.find(name);
        return found != values_.end() ? found->second : fallback;
    }

private:
    Values values_;
};
