#pragma once

#include <filesystem>
#include <string>

class Application;

// Enlaza un montaje sin ejecutarlo. El descriptor y su nombre deben permanecer
// vivos mientras se use el registro; aquí se declaran estáticos.
class SceneRegistration {
public:
    using Builder = void (*)(Application&, const std::filesystem::path&);
    SceneRegistration(const char* name, Builder builder) noexcept;
    SceneRegistration(const SceneRegistration&) = delete;
    SceneRegistration& operator=(const SceneRegistration&) = delete;

private:
    friend class SceneRegistry;
    const char* name_;
    Builder builder_;
    const SceneRegistration* next_;
    static const SceneRegistration*& head();
};

class SceneRegistry {
public:
    // ==============================
    // Consulta y montaje inicial
    // ==============================
    static void validate();
    static bool contains(const std::string& name);
    static void build(const std::string& name, Application& app, const std::filesystem::path& assets);
};
