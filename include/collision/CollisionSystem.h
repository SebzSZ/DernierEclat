#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>
#include "collision/CollisionEvents.h"
#include "collision/CollisionGeometry.h"
#include "scene/GameObject.h"

class Scene;
class CollisionSystem;

enum class CollisionFilter { All, Solids, Triggers };

struct CollisionParticipant {
    GameObject::ID id = 0;
    bool isTrigger = false;
    ColliderType type = ColliderType::OBB;
    GeometryBounds local{};
    WorldVolume world{};
};

class CollisionSnapshot {
public:
    const std::vector<CollisionParticipant>& participants() const { return participants_; }
    const CollisionParticipant* find(GameObject::ID id) const;

private:
    friend class CollisionSystem;
    const CollisionSystem* origin_ = nullptr;
    std::uint64_t frame_ = 0;
    std::vector<CollisionParticipant> participants_;
};

struct CollisionHit {
    GameObject::ID other = 0;
    bool isTrigger = false;
    Contact contact{};
};

class CollisionSystem {
public:
    explicit CollisionSystem(Scene& scene);
    CollisionSystem(const CollisionSystem&) = delete;
    CollisionSystem& operator=(const CollisionSystem&) = delete;

    CollisionSnapshot snapshot() const;
    // Volúmenes efectivos de la última detección final, antes de notificaciones.
    // La referencia permanece válida hasta la siguiente actualización del sistema.
    const CollisionSnapshot& detectedSnapshot() const { return detected_; }
    bool intersects(GameObject::ID first, GameObject::ID second) const;
    Contact contact(GameObject::ID first, GameObject::ID second) const;
    bool intersects(const CollisionSnapshot& view, GameObject::ID first, GameObject::ID second) const;
    Contact contact(const CollisionSnapshot& view, GameObject::ID first, GameObject::ID second) const;

    std::vector<GameObject::ID> overlaps(const CollisionSnapshot& view, GameObject::ID owner,
        const WorldVolume& candidate, CollisionFilter filter = CollisionFilter::All) const;
    std::vector<CollisionHit> contacts(const CollisionSnapshot& view, GameObject::ID owner,
        const WorldVolume& candidate, CollisionFilter filter = CollisionFilter::Solids) const;

    void recordAcceptedPose(const CollisionSnapshot& view, GameObject::ID moving);
    bool confirmSolidContact(const CollisionSnapshot& view, GameObject::ID moving, GameObject::ID obstacle, const glm::vec3& probeOffset);

    static constexpr float ContactProbeDistance = 4.0f * Collision::LinearTolerance;
    std::uint64_t frameNumber() const { return frame_; }
    std::size_t pairCount() const { return previous_.size(); }

private:
    friend class Scene;
    using Pair = std::pair<GameObject::ID, GameObject::ID>;
    enum class Stage { Idle, Recording, Dispatching };
    struct Relation {
        bool trigger = false;
        Contact contact{};
        glm::vec3 probe{0.0f};
        ColliderType firstType = ColliderType::OBB, secondType = ColliderType::OBB;
        GeometryBounds firstLocal{}, secondLocal{};
    };
    struct Event {
        Pair pair;
        CollisionPhase phase;
        Relation relation;
    };

    void beginFrame(const std::vector<Component*>& components);
    void finishFrame();
    void abortFrame() noexcept;
    CollisionSnapshot collect(bool frameOnly) const;
    void validateView(const CollisionSnapshot& view) const;
    void validateRecording(const CollisionSnapshot& view) const;
    bool currentParticipant(const CollisionParticipant& prepared, CollisionParticipant& current) const;
    void dispatch(const Event& event);
    static Relation relation(const CollisionParticipant& first, const CollisionParticipant& second, const Contact& contact, const glm::vec3& probe);
    static bool matches(const Relation& value, const CollisionParticipant& first, const CollisionParticipant& second);

    Scene& scene_;
    Stage stage_ = Stage::Idle;
    std::uint64_t frame_ = 0;
    std::set<GameObject::ID> eligible_;
    std::map<GameObject::ID, std::vector<Component*>> receivers_;
    std::map<Pair, Relation> previous_;
    CollisionSnapshot detected_;
    std::map<Pair, Relation> observed_;
};
