#include <algorithm>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <stb_image.h>
#include <stdexcept>
#include <vector>

#include "graphics/Texture2D.h"

Texture2D::Texture2D(const std::filesystem::path& path, TextureColorSpace space) {
    std::ifstream file(path,std::ios::binary);
    if (!file)
        throw LoadError("[Texture] No se pudo abrir: " + path.u8string());
    const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file),{}};
    decode(bytes.data(),bytes.size(),space);
}
Texture2D::Texture2D(const unsigned char* bytes,std::size_t size,TextureColorSpace space) { decode(bytes,size,space); }
Texture2D::Texture2D(unsigned w,unsigned h,const unsigned char* rgba,TextureColorSpace space) { upload(w,h,rgba,space); }
void Texture2D::decode(const unsigned char* bytes,std::size_t size,TextureColorSpace space) {
    if (!bytes || !size || size > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw LoadError("[Texture] Imagen ausente, vacía o demasiado grande.");

    int w = 0, h = 0, c = 0;
    using Pixels = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;
    Pixels pixels(stbi_load_from_memory(bytes, static_cast<int>(size), &w, &h, &c, 4), stbi_image_free);
    if (!pixels)
        throw LoadError("[Texture] Imagen no decodificable.");
    upload(static_cast<unsigned>(w),static_cast<unsigned>(h),pixels.get(),space);
}

void Texture2D::upload(
    unsigned w,
    unsigned h,
    const unsigned char* rgba,
    TextureColorSpace space) {
    if (!rgba || !w || !h) {
        throw LoadError("[Texture] Imagen RGBA sin datos o dimensiones.");
    }

    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    if (w > static_cast<unsigned>(maxSize) ||
        h > static_cast<unsigned>(maxSize)) {
        throw std::runtime_error(
            "[Texture] Dimensiones fuera de la capacidad GPU.");
    }

    const auto pixelBytes = static_cast<std::size_t>(w) * h * 4;
    std::vector<unsigned char> pixels(rgba, rgba + pixelBytes);

    hasTransparency_ = false;
    for (std::size_t alpha = 3; alpha < pixels.size(); alpha += 4) {
        if (pixels[alpha] < 255) {
            hasTransparency_ = true;
            break;
        }
    }

    const std::size_t rowBytes = static_cast<std::size_t>(w) * 4;
    for (unsigned y = 0; y < h / 2; ++y) {
        const auto topRow = pixels.begin() + y * rowBytes;
        const auto bottomRow = pixels.begin() + (h - y - 1) * rowBytes;
        std::swap_ranges(topRow, topRow + rowBytes, bottomRow);
    }

    GLint previousTexture = 0;
    GLint previousUnpackAlignment = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    const GLint internalFormat =
        space == TextureColorSpace::sRGB ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        internalFormat,
        static_cast<GLsizei>(w),
        static_cast<GLsizei>(h),
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels.data());

    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    GLint uploadedWidth = 0;
    glGetTexLevelParameteriv(
        GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &uploadedWidth);

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
    glBindTexture(
        GL_TEXTURE_2D,
        static_cast<GLuint>(previousTexture));

    if (uploadedWidth != static_cast<GLint>(w)) {
        glDeleteTextures(1, &texture_);
        texture_ = 0;
        throw std::runtime_error("[Texture] Fallo al reservar memoria GPU.");
    }
}

Texture2D::~Texture2D() { glDeleteTextures(1,&texture_); }
void Texture2D::bind(unsigned unit) const {
    glActiveTexture(GL_TEXTURE0+unit); glBindTexture(GL_TEXTURE_2D,texture_);
}
