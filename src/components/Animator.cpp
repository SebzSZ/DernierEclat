#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>

#include "components/Animator.h"
#include "scene/Scene.h"

namespace {
    template <class T, class Interpolate>
    T sample(const std::vector<AnimationKey<T>>& keys, double t, T fallback, Interpolate mix) {
        if (keys.empty()) return fallback;
        if (t <= keys.front().time) return keys.front().value;
        if (t >= keys.back().time) return keys.back().value;
        auto end = std::upper_bound(keys.begin(), keys.end(), t,
                                    [](double value, const auto& key) { return value < key.time; });
        const auto& b = *end;
        const auto& a = *(end - 1);
        const double span = b.time - a.time;
        return span > 0 ? mix(a.value, b.value, static_cast<float>((t - a.time) / span)) : b.value;
    }
}
Animator::Animator(std::shared_ptr<const Model> model, std::shared_ptr<ModelPose> pose,
                   std::vector<GameObject::ID> nodes)
    : model_(std::move(model)), pose_(std::move(pose)), nodes_(std::move(nodes)) {}

const AnimationClip* Animator::currentClip() const {
    return clip_ < 0 ? nullptr : &clips()[static_cast<std::size_t>(clip_)];
}

double Animator::progress() const {
    const auto* c = currentClip();
    return c && c->duration > 0 ? time_ / c->duration : 0;
}

void Animator::play(const std::string& id, PlaybackMode mode) {
    for (std::size_t i = 0; i < clips().size(); ++i)
        if (clips()[i].id == id) {
            play(i, mode);
            return;
        }
    throw std::out_of_range("[Animator] Clip inexistente: " + id);
}

void Animator::play(std::size_t index, PlaybackMode mode) {
    if (index >= clips().size()) throw std::out_of_range("[Animator] Indice de clip invalido.");
    if (clip_ == static_cast<int>(index)) {
        mode_ = mode;
        return;
    }
    clip_ = static_cast<int>(index);
    mode_ = mode;
    time_ = 0;
    state_ = PlaybackState::Playing;
    dirty_ = true;
}

void Animator::pause() {
    if (state_ == PlaybackState::Playing) state_ = PlaybackState::Paused;
}

void Animator::resume() {
    if (state_ == PlaybackState::Paused) state_ = PlaybackState::Playing;
}

void Animator::stop() {
    clip_ = -1;
    time_ = 0;
    state_ = PlaybackState::Stopped;
    dirty_ = true;
}

void Animator::restart() {
    if (clip_ < 0) return;
    time_ = 0;
    state_ = PlaybackState::Playing;
    dirty_ = true;
}

void Animator::seek(double seconds) {
    const auto* c = currentClip();
    if (!c) return;
    time_ = std::clamp(seconds, 0.0, c->duration);
    if (state_ == PlaybackState::Finished && time_ < c->duration) state_ = PlaybackState::Paused;
    dirty_ = true;
}

void Animator::setSpeed(float speed) {
    speed_ = speed;
}
void Animator::advance(float dt) {
    const auto* clip = currentClip();

    if (state_ == PlaybackState::Playing && clip) {
        time_ += static_cast<double>(dt) * speed_;

        if (clip->duration <= 0) {
            time_ = 0;
            state_ = PlaybackState::Finished;
        } else if (mode_ == PlaybackMode::Loop) {
            time_ = std::fmod(time_, clip->duration);
        } else if (time_ >= clip->duration) {
            time_ = clip->duration;
            state_ = PlaybackState::Finished;
        }

        dirty_ = true;
    }

    if (dirty_) {
        evaluate();
        dirty_ = false;
    }
}

void Animator::evaluate() {
    const auto& data = model_->nodes();
    std::vector<glm::mat4> local;
    local.reserve(data.size());
    for (const auto& node : data) local.push_back(node.local);
    if (const auto* clip = currentClip()) {
        auto linear = [](glm::vec3 a, glm::vec3 b, float t) { return glm::mix(a, b, t); };
        auto spherical = [](glm::quat a, glm::quat b, float t) {
            return glm::normalize(glm::slerp(a, b, t));
        };
        for (const auto& channel : clip->channels) {
            const auto& base = data[channel.node];
            const auto p = sample(channel.positions, time_, base.position, linear);
            const auto r = sample(channel.rotations, time_, base.rotation, spherical);
            const auto s = sample(channel.scales, time_, base.scale, linear);
            local[channel.node] = glm::translate(glm::mat4(1), p) * glm::mat4_cast(r) *
                                  glm::scale(glm::mat4(1), s) * base.residual;
        }
    }
    for (std::size_t i = 0; i < data.size(); ++i) {
        pose_->global[i] = data[i].parent < 0
                               ? local[i]
                               : pose_->global[static_cast<std::size_t>(data[i].parent)] * local[i];

        if (auto* node = object().scene().find(nodes_[i])) {
            node->transform().setLocalMatrix(local[i]);
        }
    }

    ++pose_->revision;
}
