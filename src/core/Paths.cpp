#include <stdexcept>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "core/Paths.h"

// ==============================
// Recursos junto al ejecutable
// ==============================
std::filesystem::path Paths::executableDirectory(const char* argument) {
#ifdef _WIN32
    (void)argument;
    std::vector<wchar_t> buffer(32768);
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size())
        throw std::runtime_error("[Paths] No se pudo localizar el ejecutable.");
    return std::filesystem::path(std::wstring(buffer.data(), length)).parent_path();
#else
    if (!argument || !*argument)
        throw std::runtime_error("[Paths] No se recibió la ruta del ejecutable.");
    return std::filesystem::absolute(argument).parent_path();
#endif
}
