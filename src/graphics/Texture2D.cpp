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
    if (!file) throw std::runtime_error("[Texture] No se pudo abrir: "+path.u8string());
    const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file),{}};
    decode(bytes.data(),bytes.size(),space);
}
Texture2D::Texture2D(const unsigned char* bytes,std::size_t size,TextureColorSpace space) { decode(bytes,size,space); }
Texture2D::Texture2D(unsigned w,unsigned h,const unsigned char* rgba,TextureColorSpace space) { upload(w,h,rgba,space); }
void Texture2D::decode(const unsigned char* bytes,std::size_t size,TextureColorSpace space) {
    if (!size || size>static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::runtime_error("[Texture] Imagen vacia o demasiado grande.");
    int w=0,h=0,c=0;
    using Pixels=std::unique_ptr<stbi_uc,decltype(&stbi_image_free)>;
    Pixels pixels(stbi_load_from_memory(bytes,static_cast<int>(size),&w,&h,&c,4),stbi_image_free);
    if (!pixels) throw std::runtime_error("[Texture] Imagen no decodificable.");
    upload(static_cast<unsigned>(w),static_cast<unsigned>(h),pixels.get(),space);
}
void Texture2D::upload(unsigned w,unsigned h,const unsigned char* rgba,TextureColorSpace space) {
    GLint maxSize=0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxSize);
    if (!w || !h || w>static_cast<unsigned>(maxSize) || h>static_cast<unsigned>(maxSize))
        throw std::runtime_error("[Texture] Dimensiones fuera de la capacidad GPU.");
    std::vector<unsigned char> pixels(rgba,rgba+static_cast<std::size_t>(w)*h*4);
    hasTransparency_ = false;
    for (std::size_t i=3; i<pixels.size(); i+=4) {
        if (pixels[i]<255) { hasTransparency_=true; break; }
    }
    const std::size_t row=static_cast<std::size_t>(w)*4;
    for (unsigned y=0;y<h/2;++y)
        std::swap_ranges(pixels.begin()+y*row,pixels.begin()+(y+1)*row,pixels.begin()+(h-y-1)*row);
    GLint previous=0,alignment=0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);
    glGenTextures(1,&texture_);
    glBindTexture(GL_TEXTURE_2D,texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,space==TextureColorSpace::sRGB?GL_SRGB8_ALPHA8:GL_RGBA8,
                 static_cast<GLsizei>(w),static_cast<GLsizei>(h),0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    GLint uploaded=0;
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&uploaded);
    glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previous));
    if (uploaded!=static_cast<GLint>(w)) {
        glDeleteTextures(1,&texture_); texture_=0;
        throw std::runtime_error("[Texture] Fallo al reservar memoria GPU.");
    }
}

Texture2D::~Texture2D() { glDeleteTextures(1,&texture_); }
void Texture2D::bind(unsigned unit) const {
    glActiveTexture(GL_TEXTURE0+unit); glBindTexture(GL_TEXTURE_2D,texture_);
}
