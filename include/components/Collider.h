#pragma once

#include <cstdint>
#include <vector>

#include "collision/CollisionGeometry.h"
#include "scene/Component.h"

enum class ColliderMode { Automatic, Manual };
enum class GeometryScope { Self, Subtree };

class Collider final : public Component {
public:
    explicit Collider(ColliderType type = ColliderType::OBB, GeometryScope scope = GeometryScope::Subtree);

    ColliderType type() const { return type_; }
    ColliderMode mode() const { return mode_; }
    GeometryScope scope() const { return scope_; }
    bool isTrigger() const { return trigger_; }
    void setTrigger(bool value) { trigger_ = value; }

    void setAutomatic(ColliderType type, GeometryScope scope = GeometryScope::Subtree);
    void setManualAABB(const glm::vec3& center, const glm::vec3& halfExtents);
    void setManualSBB(const glm::vec3& center, float radius);
    void setManualOBB(const glm::vec3& center, const glm::vec3& halfExtents);

    void prepare() const;
    void rebuild();
    GeometryBounds localBounds() const;
    WorldVolume worldVolume() const;
    WorldVolume previewAutomatic(ColliderType type, GeometryScope scope = GeometryScope::Subtree) const;

protected:
    void onStart() override;

private:
    struct Contribution {
        std::uint64_t objectId;
        GeometryBounds bounds;
        glm::mat4 relative;
    };

    std::vector<Contribution> collect(GeometryScope scope) const;
    GeometryBounds aggregate(const std::vector<Contribution>& sources) const;
    static bool equal(const Contribution& a, const Contribution& b);
    void setManualBox(ColliderType type, const glm::vec3& center, const glm::vec3& halfExtents);

    ColliderType type_;
    ColliderMode mode_ = ColliderMode::Automatic;
    GeometryScope scope_;
    bool trigger_ = false;
    mutable bool prepared_ = false;
    mutable GeometryBounds bounds_{};
    mutable std::vector<Contribution> sources_;
};
