#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <AL/alc.h>

#include "audio/AudioClip.h"

class Camera;
class Scene;

// Un dispositivo/contexto, utilizado por el hilo principal de Application.
class AudioSystem {
public:
    AudioSystem() = default;
    ~AudioSystem();
    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;
    void initialize();
    std::shared_ptr<AudioClip> load(const std::filesystem::path& path);
    void update(Scene& scene, const Camera* camera);
    
private:
    ALCdevice* device_ = nullptr;
    ALCcontext* context_ = nullptr;
    std::unordered_map<std::string, std::weak_ptr<AudioClip>> clips_;
};
