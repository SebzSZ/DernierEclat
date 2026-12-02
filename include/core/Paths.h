#pragma once

#include <filesystem>

// ==============================
// Ubicación de la aplicación
// ==============================
namespace Paths {
    std::filesystem::path executableDirectory(const char* argument);
}
