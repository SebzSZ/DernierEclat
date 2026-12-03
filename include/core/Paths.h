#pragma once

#include <filesystem>

// Localiza el directorio usado como base para los recursos junto al ejecutable.
namespace Paths {
    std::filesystem::path executableDirectory(const char* argument);
}
