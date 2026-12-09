#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <glm/gtc/quaternion.hpp>

#include "graphics/Mesh.h"
#include "graphics/Texture2D.h"

class Scene;
class GameObject;
class ShaderProgram;
class ModelLoader;

inline constexpr unsigned MaxSkinBones = 256;

template <class T> struct AnimationKey {
    double time;
    T value;
};

struct AnimationChannel {
    std::size_t node;
    std::vector<AnimationKey<glm::vec3>> positions, scales;
    std::vector<AnimationKey<glm::quat>> rotations;
};

struct AnimationClip {
    std::string id, name;
    double duration = 0;
    std::vector<AnimationChannel> channels;
};

struct ModelNode {
    std::string name;
    int parent = -1;
    glm::mat4 local{1}, residual{1};
    glm::vec3 position{0}, scale{1};
    glm::quat rotation{1, 0, 0, 0};
    std::vector<std::size_t> meshes;
    std::vector<GeometryBounds> referenceBounds;
};

struct SkinBone {
    std::size_t node;
    glm::mat4 offset{1};
};

struct ModelMesh {
    std::shared_ptr<Mesh> mesh;
    std::size_t material = 0;
    std::vector<SkinBone> bones;
};

struct ModelPose {
    std::vector<glm::mat4> global;
    std::uint64_t revision = 0;
};

class Model : public std::enable_shared_from_this<Model> {
public:
    const std::vector<AnimationClip>& animations() const { return clips_; }
    const std::vector<ModelNode>& nodes() const { return nodes_; }
    const std::vector<ModelMesh>& meshes() const { return meshes_; }
    const GeometryBounds& meshReferenceBounds(std::size_t node, std::size_t mesh) const;
    GameObject& instantiate(Scene& scene, const std::string& name, std::shared_ptr<ShaderProgram> shader) const;

private:
    friend class ModelLoader;
    struct ImportedMaterial {
        glm::vec3 color{1}, specularColor{1};
        float specular = 0.3f, shininess = 32, opacity = 1.0f;
        std::shared_ptr<Texture2D> albedo, normal, height, occlusion, specularMap, opacityMap;
    };
    std::vector<ModelNode> nodes_;
    std::vector<ModelMesh> meshes_;
    std::vector<ImportedMaterial> materials_;
    std::vector<AnimationClip> clips_;
};
