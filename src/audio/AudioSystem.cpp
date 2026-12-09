#include <glm/glm.hpp>
#include <stdexcept>

#include "audio/AudioSystem.h"
#include "components/Camera.h"
#include "scene/Scene.h"

void AudioSystem::initialize() {
    if (device_) throw std::logic_error("[AudioSystem] Ya inicializado.");
    device_ = alcOpenDevice(nullptr);
    if (!device_) throw std::runtime_error("[AudioSystem] No se pudo abrir el dispositivo de salida.");
    context_ = alcCreateContext(device_, nullptr);
    if (!context_ || !alcMakeContextCurrent(context_)) {
        if (context_) alcDestroyContext(context_);
        alcCloseDevice(device_);
        context_ = nullptr;
        device_ = nullptr;
        throw std::runtime_error("[AudioSystem] No se pudo activar el contexto OpenAL.");
    }
    alDistanceModel(AL_LINEAR_DISTANCE_CLAMPED);
    alDopplerFactor(0.0f); // sin efecto Doppler: no forma parte de esta integración
    alListener3f(AL_VELOCITY, 0, 0, 0);
}
AudioSystem::~AudioSystem() {
    // Application declara AudioSystem antes de Scene: todas las fuentes/buffers
    // de las escenas se destruyen mientras este contexto todavía está activo.
    if (context_) {
        alcMakeContextCurrent(nullptr);
        alcDestroyContext(context_);
    }
    if (device_) alcCloseDevice(device_);
}
std::shared_ptr<AudioClip> AudioSystem::load(const std::filesystem::path& path) {
    const auto resolved = std::filesystem::absolute(path).lexically_normal();
    const auto key = resolved.generic_u8string();
    const auto found = clips_.find(key);
    if (found != clips_.end())
        if (auto clip = found->second.lock()) return clip;
    auto clip = std::shared_ptr<AudioClip>(new AudioClip(resolved));
    clips_[key] = clip;
    return clip;
}
void AudioSystem::update(Scene& scene, const Camera* camera) {
    glm::vec3 position(0), forward(0, 0, -1), up(0, 1, 0);
    if (camera) {
        const auto world = camera->transform().worldMatrix();
        position = glm::vec3(world[3]);
        forward = glm::normalize(-glm::vec3(world[2]));
        // Elimina escala y ortogonaliza la orientación heredada.
        const auto right = glm::normalize(glm::cross(forward, glm::vec3(world[1])));
        up = glm::cross(right, forward);
    }
    const ALfloat orientation[] = {forward.x, forward.y, forward.z, up.x, up.y, up.z};
    alListener3f(AL_POSITION, position.x, position.y, position.z);
    alListenerfv(AL_ORIENTATION, orientation);
    scene.synchronizeAudio(camera != nullptr);
}
