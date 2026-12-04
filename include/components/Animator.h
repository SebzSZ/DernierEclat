#pragma once

#include <memory>
#include <string>
#include <vector>

#include "graphics/Model.h"
#include "scene/Component.h"
#include "scene/GameObject.h"

enum class PlaybackMode { Loop, Once };
enum class PlaybackState { Stopped, Playing, Paused, Finished };

class Animator final : public Component {
public:
    const std::vector<AnimationClip>& clips() const { return model_->animations(); }
    void play(std::size_t clip, PlaybackMode mode = PlaybackMode::Loop);
    void play(const std::string& id, PlaybackMode mode = PlaybackMode::Loop);
    void pause();
    void resume();
    void stop();
    void restart();
    void seek(double seconds);
    void setSpeed(float speed);
    float speed() const { return speed_; }
    double time() const { return time_; }
    double progress() const;
    PlaybackState state() const { return state_; }
    bool isPlaying() const { return state_ == PlaybackState::Playing; }
    bool isFinished() const { return state_ == PlaybackState::Finished; }
    const AnimationClip* currentClip() const;
    int currentIndex() const { return clip_; }
    
private:
    friend class Model;
    friend class Scene;
    Animator(std::shared_ptr<const Model> model, std::shared_ptr<ModelPose> pose,
             std::vector<GameObject::ID> nodes);
    void advance(float dt);
    void evaluate();
    std::shared_ptr<const Model> model_;
    std::shared_ptr<ModelPose> pose_;
    std::vector<GameObject::ID> nodes_;
    bool dirty_ = false;
    int clip_ = -1;
    double time_ = 0;
    float speed_ = 1;
    PlaybackMode mode_ = PlaybackMode::Loop;
    PlaybackState state_ = PlaybackState::Stopped;
};
