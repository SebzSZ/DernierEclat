#include "graphics/TerrainSurface.h"
#include "components/Material.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    float linear(float x) {
        return x <= 0.04045f ? x / 12.92f : std::pow((x + 0.055f) / 1.055f, 2.4f);
    }
    float srgb(float x) {
        return x <= 0.0031308f ? x * 12.92f : 1.055f * std::pow(x, 1.0f / 2.4f) - 0.055f;
    }
    glm::vec3 linear(glm::vec3 x) { return {linear(x.r), linear(x.g), linear(x.b)}; }

    // Estas operaciones se realizan al crear el recurso, nunca por fotograma.
    struct TextureState {
        GLint active, texture, array, pack, unpack;
        TextureState() {
            glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
            glActiveTexture(GL_TEXTURE0);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
            glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &array);
            glGetIntegerv(GL_PACK_ALIGNMENT, &pack);
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpack);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        }
        ~TextureState() {
            glBindTexture(GL_TEXTURE_2D, texture);
            glBindTexture(GL_TEXTURE_2D_ARRAY, array);
            glPixelStorei(GL_PACK_ALIGNMENT, pack);
            glPixelStorei(GL_UNPACK_ALIGNMENT, unpack);
            glActiveTexture(active);
        }
    };

    void checkSpace(const Texture2D& texture, bool color) {
        texture.bind(0);
        GLint format = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &format);
        if (format != (color ? GL_SRGB8_ALPHA8 : GL_RGBA8))
            throw std::invalid_argument("[Terrain] Albedo requiere sRGB; mapas de datos requieren Linear.");
    }

    std::vector<unsigned char> pixels(const std::shared_ptr<Texture2D>& texture,
                                     unsigned size, unsigned kind) {
        std::vector<unsigned char> result(static_cast<std::size_t>(size) * size * 4, 255);
        if (!texture || texture->isMissing()) {
            if (kind == 1) {
                for (std::size_t i = 0; i < result.size(); i += 4)
                    result[i] = result[i + 1] = 128;
            }
            return result;
        }
        checkSpace(*texture, kind == 0);
        GLint width = 0, height = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        if (width <= 0 || height <= 0) throw std::runtime_error("[Terrain] Textura sin imagen.");
        std::vector<unsigned char> source(static_cast<std::size_t>(width) * height * 4);
        // glGetTexImage devuelve los valores sRGB codificados. No se invierten filas:
        // Texture2D ya aplicó la convención vertical del motor al subirlos.
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, source.data());
        if (width == static_cast<int>(size) && height == static_cast<int>(size)) return source;
        // Remuestreo bilineal periódico. El RGB de color se interpola en lineal;
        // alfa y todos los mapas de datos permanecen lineales.
        const auto sample = [&](int x, int y, int c) {
            x = (x % width + width) % width;
            y = (y % height + height) % height;
            float v = source[(static_cast<std::size_t>(y) * width + x) * 4 + c] / 255.0f;
            return kind == 0 && c < 3 ? linear(v) : v;
        };
        for (unsigned y = 0; y < size; ++y) {
            for (unsigned x = 0; x < size; ++x) {
                const float sx = (x + 0.5f) * width / size - 0.5f;
                const float sy = (y + 0.5f) * height / size - 0.5f;
                const int ix = static_cast<int>(std::floor(sx)), iy = static_cast<int>(std::floor(sy));
                const float fx = sx - ix, fy = sy - iy;
                for (int c = 0; c < 4; ++c) {
                    float v = glm::mix(glm::mix(sample(ix,iy,c), sample(ix+1,iy,c), fx),
                                       glm::mix(sample(ix,iy+1,c), sample(ix+1,iy+1,c), fx), fy);
                    if (kind == 0 && c < 3) v = srgb(v);
                    result[(static_cast<std::size_t>(y) * size + x) * 4 + c] =
                        static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
                }
            }
        }
        return result;
    }
}

TerrainSurface::TerrainSurface(const std::array<const Material*, 4>& layers,
                               std::shared_ptr<Texture2D> blendMap, unsigned resolution)
    : blendMap_(std::move(blendMap)) {
    TextureState restore;
    GLint maxSize = 0, maxLayers = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &maxLayers);
    if (!resolution || resolution > static_cast<unsigned>(maxSize) || maxLayers < 4)
        throw std::invalid_argument("[Terrain] Resolucion de arreglos no soportada.");
    if (!blendMap_ || blendMap_->isMissing())
        throw std::invalid_argument("[Terrain] Se requiere un blend map valido.");
    checkSpace(*blendMap_, false);
    const auto valid = [](const auto& map) { return map && !map->isMissing(); };
    for (unsigned i = 0; i < 4; ++i) {
        if (!layers[i] || layers[i]->terrainSurface())
            throw std::invalid_argument("[Terrain] Se requieren cuatro Material sin terreno anidado.");
        const auto& m = *layers[i];
        layers_[i] = {linear(m.color()), linear(m.specularColor()), m.tiling(),
            m.specular(), m.shininess(), m.normalStrength(), m.heightScale(),
            m.occlusionStrength(), m.opacity(), valid(m.normalMap()), valid(m.heightMap()), m.flipNormalY()};
    }
    try {
        glGenTextures(static_cast<GLsizei>(arrays_.size()), arrays_.data());
        for (unsigned kind = 0; kind < arrays_.size(); ++kind) {
            glBindTexture(GL_TEXTURE_2D_ARRAY, arrays_[kind]);
            glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, kind == 0 ? GL_SRGB8_ALPHA8 : GL_RGBA8,
                         resolution, resolution, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            GLint allocated = 0;
            glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY, 0, GL_TEXTURE_WIDTH, &allocated);
            if (allocated != static_cast<GLint>(resolution))
                throw std::runtime_error("[Terrain] No se pudo reservar el arreglo de texturas.");
            for (unsigned layer = 0; layer < 4; ++layer) {
                const auto& m = *layers[layer];
                const std::shared_ptr<Texture2D> maps[] = {m.texture(), m.normalMap(), m.heightMap(),
                    m.occlusionMap(), m.specularMap(), m.opacityMap()};
                const auto image = pixels(maps[kind], resolution, kind);
                glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, resolution, resolution, 1,
                                GL_RGBA, GL_UNSIGNED_BYTE, image.data());
            }
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
        glGenSamplers(1, &blendSampler_);
        if (!blendSampler_) throw std::runtime_error("[Terrain] No se pudo crear el sampler.");
        glSamplerParameteri(blendSampler_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glSamplerParameteri(blendSampler_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glSamplerParameteri(blendSampler_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glSamplerParameteri(blendSampler_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } catch (...) {
        glDeleteTextures(static_cast<GLsizei>(arrays_.size()), arrays_.data());
        if (blendSampler_) glDeleteSamplers(1, &blendSampler_);
        throw;
    }
}

TerrainSurface::~TerrainSurface() {
    glDeleteTextures(static_cast<GLsizei>(arrays_.size()), arrays_.data());
    if (blendSampler_) glDeleteSamplers(1, &blendSampler_);
}

void TerrainSurface::bind(ShaderProgram& shader, unsigned blendUnit) const {
    const char* names[] = {"uTerrainAlbedo", "uTerrainNormal", "uTerrainHeight",
                           "uTerrainAO", "uTerrainSpecular", "uTerrainOpacity"};
    for (unsigned i = 0; i < arrays_.size(); ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindSampler(i, 0);
        glBindTexture(GL_TEXTURE_2D_ARRAY, arrays_[i]);
        shader.setInt(names[i], static_cast<int>(i));
    }
    blendMap_->bind(blendUnit);
    glBindSampler(blendUnit, blendSampler_);
    shader.setInt("uTerrainBlend", static_cast<int>(blendUnit));
    for (unsigned i = 0; i < layers_.size(); ++i) {
        const auto& m = layers_[i];
        const auto p = "uTerrainLayers[" + std::to_string(i) + "].";
        shader.setVector3(p + "color", m.color);
        shader.setVector3(p + "specularColor", m.specularColor * m.specular);
        shader.setVector2(p + "tiling", m.tiling);
        shader.setFloat(p + "shininess", m.shininess);
        shader.setFloat(p + "normalStrength", m.normalStrength);
        shader.setFloat(p + "heightScale", m.heightScale);
        shader.setFloat(p + "occlusionStrength", m.occlusionStrength);
        shader.setFloat(p + "opacity", m.opacity);
        shader.setInt(p + "hasNormal", m.normal ? 1 : 0);
        shader.setInt(p + "hasHeight", m.height ? 1 : 0);
        shader.setInt(p + "flipNormalY", m.flipNormalY ? 1 : 0);
    }
}
