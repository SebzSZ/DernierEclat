#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <vector>

#include "audio/AudioClip.h"

namespace {
    std::uint16_t u16(const unsigned char* p) {
        return static_cast<std::uint16_t>(p[0] | (std::uint16_t(p[1]) << 8));
    }
    std::uint32_t u32(const unsigned char* p) {
        return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) | (std::uint32_t(p[2]) << 16) |
               (std::uint32_t(p[3]) << 24);
    }
}
AudioClip::AudioClip(const std::filesystem::path& path) {
    const auto fail = [&](const char* message) {
        throw std::runtime_error("[AudioClip] " + path.u8string() + ": " + message);
    };
    std::ifstream file(path, std::ios::binary);
    if (!file) fail("no se pudo abrir el archivo.");
    std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file), {}};
    if (bytes.size() < 12 || std::memcmp(bytes.data(), "RIFF", 4) || std::memcmp(bytes.data() + 8, "WAVE", 4))
        fail("se requiere WAV RIFF little-endian.");
    const std::uint64_t declaredEnd = std::uint64_t(u32(bytes.data() + 4)) + 8;
    if (declaredEnd < 12 || declaredEnd > bytes.size()) fail("RIFF truncado.");
    const auto end = static_cast<std::size_t>(declaredEnd);
    unsigned format = 0, bits = 0, align = 0;
    std::uint32_t rate = 0, byteRate = 0;
    std::size_t dataOffset = 0, dataSize = 0;
    bool foundFormat = false, foundData = false;
    for (std::size_t pos = 12; pos < end;) {
        if (end - pos < 8) fail("cabecera de chunk truncada.");
        const auto size = static_cast<std::size_t>(u32(bytes.data() + pos + 4));
        const auto payload = pos + 8;
        if (size > end - payload) fail("chunk truncado.");
        const auto* p = bytes.data() + payload;
        if (!std::memcmp(bytes.data() + pos, "fmt ", 4)) {
            if (size < 16) fail("fmt incompleto.");
            format = u16(p);
            channels_ = u16(p + 2);
            rate = u32(p + 4);
            byteRate = u32(p + 8);
            align = u16(p + 12);
            bits = u16(p + 14);
            foundFormat = true;
        } else if (!std::memcmp(bytes.data() + pos, "data", 4) && !foundData) {
            dataOffset = payload;
            dataSize = size;
            foundData = true;
        }
        // Chunks desconocidos (LIST, JUNK, etc.) y padding impar se omiten.
        if ((size & 1) && payload + size == end) fail("falta padding del chunk.");
        pos = payload + size + (size & 1);
    }
    if (!foundFormat || !foundData || !dataSize) fail("faltan fmt/data o el audio está vacío.");
    if (format != 1 || (channels_ != 1 && channels_ != 2) || (bits != 8 && bits != 16))
        fail("solo PCM entero de 8/16 bits, mono o estéreo; exporte como WAV PCM 16-bit.");
    if (!rate || rate > static_cast<std::uint32_t>(std::numeric_limits<ALsizei>::max()) ||
        align != channels_ * (bits / 8) || std::uint64_t(rate) * align != byteRate || dataSize % align ||
        dataSize > static_cast<std::size_t>(std::numeric_limits<ALsizei>::max()))
        fail("frecuencia, alineación o tamaño PCM inválido.");
    // OpenAL recibe muestras de 16 bits en el endian del equipo.
    const std::uint16_t endian = 1;
    if (bits == 16 && *reinterpret_cast<const unsigned char*>(&endian) != 1)
        for (std::size_t i = dataOffset; i < dataOffset + dataSize; i += 2) std::swap(bytes[i], bytes[i + 1]);
    const ALenum alFormat = channels_ == 1 ? (bits == 8 ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16)
                                           : (bits == 8 ? AL_FORMAT_STEREO8 : AL_FORMAT_STEREO16);
    alGenBuffers(1, &buffer_);
    if (alGetError() != AL_NO_ERROR || !buffer_) fail("no se pudo crear el buffer OpenAL.");
    alBufferData(buffer_, alFormat, bytes.data() + dataOffset, static_cast<ALsizei>(dataSize),
                 static_cast<ALsizei>(rate));
    if (alGetError() != AL_NO_ERROR) {
        alDeleteBuffers(1, &buffer_);
        buffer_ = 0;
        fail("no se pudo cargar PCM en OpenAL.");
    }
}
AudioClip::~AudioClip() {
    if (buffer_) alDeleteBuffers(1, &buffer_);
}
