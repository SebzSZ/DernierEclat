#pragma once

#include <filesystem>
#include <AL/al.h>

// Buffer WAV compartido. Cargar mediante Application::audio().load().
class AudioClip {
public:
    ~AudioClip();
    AudioClip(const AudioClip&) = delete;
    AudioClip& operator=(const AudioClip&) = delete;
    
private:
    friend class AudioSystem;
    friend class AudioSource;
    explicit AudioClip(const std::filesystem::path& path);
    ALuint buffer_ = 0;
    unsigned channels_ = 0;
};
