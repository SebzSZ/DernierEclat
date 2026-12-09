#include <algorithm>
#include <fstream>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <iterator>
#include <stdexcept>
#include <vector>

#include "ui/Font.h"

namespace UI {
    Font::Font(const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(stream), {}};
        if (bytes.empty()) throw std::runtime_error("[Font] No se pudo leer: " + path.u8string());
        struct FreeType {
            FT_Library library = nullptr;
            FT_Face face = nullptr;
            ~FreeType() {
                if (face) FT_Done_Face(face);
                if (library) FT_Done_FreeType(library);
            }
        } ft;
        if (FT_Init_FreeType(&ft.library) ||
            FT_New_Memory_Face(ft.library, bytes.data(), static_cast<FT_Long>(bytes.size()), 0, &ft.face) ||
            FT_Select_Charmap(ft.face, FT_ENCODING_UNICODE) ||
            FT_Set_Pixel_Sizes(ft.face, 0, static_cast<FT_UInt>(PixelSize)))
            throw std::runtime_error("[Font] FreeType no pudo abrir: " + path.u8string());
        ascender_ = ft.face->size->metrics.ascender / 64.0f;
        lineHeight_ = ft.face->size->metrics.height / 64.0f;
        constexpr int side = 1024;
        std::vector<unsigned char> pixels(side * side, 0);
        int x = 1, y = 1, rowHeight = 0;
        for (unsigned c = 32; c < 256; ++c) {
            if (FT_Load_Char(ft.face, c, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL))
                throw std::runtime_error("[Font] No se pudo rasterizar un glifo.");
            const auto slot = ft.face->glyph;
            const auto& bitmap = slot->bitmap;
            const int w = static_cast<int>(bitmap.width), h = static_cast<int>(bitmap.rows);
            if (x + w + 1 > side) {
                x = 1;
                y += rowHeight + 2;
                rowHeight = 0;
            }
            if (y + h + 1 > side) throw std::runtime_error("[Font] Atlas demasiado pequeño.");
            for (int row = 0; row < h; ++row) {
                const int sourceRow = bitmap.pitch >= 0 ? row : h - row - 1;
                std::copy_n(bitmap.buffer + sourceRow * std::abs(bitmap.pitch), w,
                            pixels.data() + (y + row) * side + x);
            }
            glyphs_[c] = {{w, h},
                          {slot->bitmap_left, slot->bitmap_top},
                          {float(x) / side, float(y) / side, float(x + w) / side, float(y + h) / side},
                          slot->advance.x / 64.0f};
            x += w + 2;
            rowHeight = std::max(rowHeight, h);
        }
        GLint texture, alignment, rowLength, skipRows, skipPixels, unpackBuffer;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &rowLength);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skipRows);
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skipPixels);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
        glGenTextures(1, &texture_);
        glBindTexture(GL_TEXTURE_2D, texture_);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, side, side, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, rowLength);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, skipRows);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, skipPixels);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpackBuffer);
    }
    Font::~Font() {
        if (texture_) glDeleteTextures(1, &texture_);
    }
    const Font::Glyph& Font::glyph(unsigned c) const {
        return glyphs_[c >= 32 && c < 256 ? c : static_cast<unsigned>('?')];
    }
    std::shared_ptr<Font> FontLoader::load(const std::filesystem::path& path) {
        const auto key = std::filesystem::absolute(path).lexically_normal().generic_u8string();
        auto found = fonts_.find(key);
        if (found != fonts_.end()) return found->second;
        auto font = std::make_shared<Font>(path);
        fonts_.emplace(key, font);
        return font;
    }
}
