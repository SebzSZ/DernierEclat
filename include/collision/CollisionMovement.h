#pragma once

#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

class GameObject;

struct MovementResult {
    glm::vec3 displacement{0.0f};
    bool translationBlocked = false;
    bool rotationBlocked = false;
    bool initialPenetration = false;
    bool budgetExceeded = false;
};

class CollisionMovement {
public:
    static MovementResult moveXZ(GameObject& object, const glm::vec2& displacement, const glm::quat& targetLocalRotation);

    static constexpr float MaxSubstep = 0.1f;
    static constexpr float MaxRotationDegrees = 5.0f;
    static constexpr unsigned RefinementIterations = 12;
    static constexpr unsigned SlideIterations = 6;
    static constexpr unsigned MaxSubsteps = 128;
};
