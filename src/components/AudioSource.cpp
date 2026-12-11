#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include "components/AudioSource.h"
#include "scene/GameObject.h"

AudioSource::~AudioSource() {
    if (source_) {
        alSourceStop(source_);
        alDeleteSources(1, &source_);
    }
}
void AudioSource::play() {
    if (clip && isEnabled() && object().isActiveInHierarchy()) playRequested_ = true;
}
void AudioSource::stop() {
    playRequested_ = false;
    if (source_) alSourceStop(source_);
}
bool AudioSource::isPlaying() const {
    if (!source_ || !isEnabled() || !object().isActiveInHierarchy()) return false;
    ALint state = AL_STOPPED;
    alGetSourcei(source_, AL_SOURCE_STATE, &state);
    return state == AL_PLAYING;
}
void AudioSource::synchronize(bool hasListener) {
    if (!isEnabled() || !object().isActiveInHierarchy() || !clip || (!global && !hasListener)) {
        stop();
        if (!clip && source_) {
            alSourcei(source_, AL_BUFFER, 0);
            boundClip_.reset();
        }
        return;
    }
    const bool requested = std::exchange(playRequested_, false);
    if (!source_ && !requested) return; // no crea recursos para fuentes sin uso
    if (!global && clip->channels_ != 1) {
        stop();
        throw std::invalid_argument("[AudioSource] Un sonido espacial requiere un WAV mono.");
    }
    if (!source_) {
        alGenSources(1, &source_);
        if (alGetError() != AL_NO_ERROR || !source_)
            throw std::runtime_error("[AudioSource] No se pudo crear la fuente OpenAL.");
        alSource3f(source_, AL_VELOCITY, 0, 0, 0);
    }
    if (boundClip_ != clip) {
        alSourceStop(source_);
        alSourcei(source_, AL_BUFFER, static_cast<ALint>(clip->buffer_));
        boundClip_ = clip; // conserva el buffer mientras esté asociado a la fuente
    }
    alSourcei(source_, AL_LOOPING, looping ? AL_TRUE : AL_FALSE);
    const float gain = std::isfinite(volume) ? std::clamp(volume, 0.0f, 1.0f) : 0.0f;
    const float distance = std::isfinite(range) ? std::max(range, 0.0f) : 0.0f;
    const auto position = global ? glm::vec3(0) : transform().worldPosition();
    alSourcei(source_, AL_SOURCE_RELATIVE, global ? AL_TRUE : AL_FALSE);
    alSource3f(source_, AL_POSITION, position.x, position.y, position.z);
    alSourcef(source_, AL_GAIN, !global && distance == 0 ? 0.0f : gain);
    alSourcef(source_, AL_REFERENCE_DISTANCE, 0.0f);
    alSourcef(source_, AL_MAX_DISTANCE, distance > 0 ? distance : 1.0f);
    alSourcef(source_, AL_ROLLOFF_FACTOR, global ? 0.0f : 1.0f);
    if (requested) {
        alSourceRewind(source_);
        alSourcePlay(source_);
    }
    if (alGetError() != AL_NO_ERROR)
        throw std::runtime_error("[AudioSource] No se pudo actualizar la fuente OpenAL.");
}
