#include <algorithm>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <stb_image.h>
#include <stdexcept>
#include <vector>

#include "graphics/Texture2D.h"

// La carga requiere un contexto OpenGL activo; el objeto conserva la textura resultante.
Texture2D::Texture2D(const std::filesystem::path& path, TextureColorSpace colorSpace) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("[Texture] No se pudo abrir: " + path.u8string());
    const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file), {}};
    if (bytes.empty() || bytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::runtime_error("[Texture] Archivo vacio o demasiado grande: " + path.u8string());
    int width = 0, height = 0, channels = 0;
    using Pixels = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;
    Pixels pixels(stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, STBI_rgb_alpha), stbi_image_free);
    if (!pixels) {
        const char* reason = stbi_failure_reason();
        throw std::runtime_error("[Texture] " + path.u8string() + ": " + (reason ? reason : "imagen invalida"));
    }
    GLint maximum = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximum);
    if (width > maximum || height > maximum)
        throw std::runtime_error("[Texture] La imagen supera GL_MAX_TEXTURE_SIZE: " + path.u8string());

    // Adapta la orientación de la imagen a las UV usadas por las mallas.
    // Invierte las filas sin modificar el estado global de stb_image.
    const std::size_t row = static_cast<std::size_t>(width) * 4;
    for (int y = 0; y < height / 2; ++y)
        std::swap_ranges(pixels.get() + y * row, pixels.get() + (y + 1) * row, pixels.get() + (height - y - 1) * row);
    // La carga recupera el binding de esta unidad y la alineación de transferencia
    // para no alterar las operaciones que dependan de ese estado.
    GLint previous = 0, alignment = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // sRGB decodifica RGB a lineal al muestrear; Linear conserva los valores almacenados.
    const GLenum internalFormat = (colorSpace == TextureColorSpace::sRGB) ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    GLint uploadedWidth = 0;
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &uploadedWidth);
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous));
    if (uploadedWidth != width) {
        glDeleteTextures(1, &texture_);
        texture_ = 0;
        throw std::runtime_error("[Texture] No se pudo reservar la imagen en GPU: " + path.u8string());
    }
}

// ==============================
// Uso y liberación
// ==============================
Texture2D::~Texture2D() { glDeleteTextures(1, &texture_); }
void Texture2D::bind(unsigned int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture_);
}
