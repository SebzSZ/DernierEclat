#pragma once

#include <memory>

#include "audio/AudioClip.h"
#include "scene/Component.h"

class AudioSource final : public Component {
public:
    AudioSource() = default;
    ~AudioSource();

    std::shared_ptr<AudioClip> clip;
    float volume = 1.0f;
    bool global = false;
    bool looping = false;
    float range = 15.0f;

    void play();
    void stop();
    bool isPlaying() const;

private:
    friend class Scene;
    void synchronize(bool hasListener);
    ALuint source_ = 0;
    std::shared_ptr<AudioClip> boundClip_;
    bool playRequested_ = false;
};
