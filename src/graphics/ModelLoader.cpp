#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/material.h>
#include <glm/gtc/matrix_transform.hpp>

#include "graphics/ModelLoader.h"

namespace {
    glm::mat4 matrix(const aiMatrix4x4& source) {
        return glm::mat4(source.a1, source.b1, source.c1, source.d1, source.a2, source.b2, source.c2,
                         source.d2, source.a3, source.b3, source.c3, source.d3, source.a4, source.b4,
                         source.c4, source.d4);
    }

    glm::vec3 vector(const aiVector3D& source) {
        return {source.x, source.y, source.z};
    }

    glm::quat quaternion(const aiQuaternion& source) {
        return glm::normalize(glm::quat(source.w, source.x, source.y, source.z));
    }

    glm::vec3 color(const aiColor3D& source) {
        return {source.r, source.g, source.b};
    }

    void warn(const std::string& message) {
        std::cerr << "[Model] " << message << '\n';
    }

    GeometryBounds skinReferenceBounds(const MeshData& data, const ModelMesh& part, const glm::mat4& meshGlobal, const std::vector<glm::mat4>& globals) {
        // Misma paleta de bindSkin, evaluada una sola vez con los nodos originales.
        if (std::abs(glm::determinant(meshGlobal)) < 1e-12f)
            throw std::runtime_error("[Model] Nodo de malla singular en la referencia de skinning.");
        const auto inverseNode = glm::inverse(meshGlobal);
        std::vector<glm::mat4> palette;
        palette.reserve(part.bones.size());
        for (const auto& bone : part.bones)
            palette.push_back(inverseNode * globals.at(bone.node) * bone.offset);
        const auto position = [&](std::uint32_t index) {
            const auto& vertex = data.vertices.at(index);
            const auto& weights = vertex.boneWeights;
            if (glm::dot(weights, glm::vec4(1.0f)) < 0.00001f) return vertex.position;
            const auto& ids = vertex.boneIds;
            const auto skin = palette.at(static_cast<std::size_t>(ids.x)) * weights.x +
                              palette.at(static_cast<std::size_t>(ids.y)) * weights.y +
                              palette.at(static_cast<std::size_t>(ids.z)) * weights.z +
                              palette.at(static_cast<std::size_t>(ids.w)) * weights.w;
            return glm::vec3(skin * glm::vec4(vertex.position, 1.0f));
        };
        if (data.indices.empty()) throw std::runtime_error("[Model] Referencia sin triangulos.");
        GeometryBounds result;
        result.box.min = result.box.max = position(data.indices.front());
        for (auto index : data.indices) {
            const auto p = position(index);
            result.box.min = glm::min(result.box.min, p);
            result.box.max = glm::max(result.box.max, p);
        }
        result.sphere.center = glm::vec3((glm::dvec3(result.box.min) + glm::dvec3(result.box.max)) * 0.5);
        double radiusSquared = 0.0;
        for (auto index : data.indices) {
            const auto delta = glm::dvec3(position(index)) - glm::dvec3(result.sphere.center);
            radiusSquared = std::max(radiusSquared, glm::dot(delta, delta));
        }
        const double radius = std::sqrt(radiusSquared);
        result.sphere.radius = static_cast<float>(radius);
        if (static_cast<double>(result.sphere.radius) < radius)
            result.sphere.radius =
                std::nextafter(result.sphere.radius, std::numeric_limits<float>::infinity());
        return result;
    }

    template <class T> void sortKeys(std::vector<AnimationKey<T>>& keys) {
        std::stable_sort(keys.begin(), keys.end(),
                         [](const auto& a, const auto& b) { return a.time < b.time; });
    }
}
std::shared_ptr<const Model> ModelLoader::load(const std::filesystem::path& path) {
    const auto full = std::filesystem::weakly_canonical(std::filesystem::absolute(path));
    const auto cacheKey = full.generic_u8string();
    const auto cached = cache_.find(cacheKey);
    if (cached != cache_.end()) {
        if (auto model = cached->second.lock()) {
            return model;
        }
    }
    auto extension = full.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (extension != ".obj" && extension != ".fbx")
        throw std::runtime_error("[Model] Solo se admiten OBJ y FBX: " + cacheKey);
    Assimp::Importer importer;
    // No PreTransformVertices: destruiría la jerarquía. No FlipUVs: Texture2D
    // invierte las filas de imagen, igual que las primitivas existentes.
    const auto* source = importer.ReadFile(cacheKey, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_ValidateDataStructure);
    if (!source || !source->mRootNode || (source->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
        throw std::runtime_error("[Model] Archivo invalido: " + cacheKey + " / " + importer.GetErrorString());
    auto model = std::make_shared<Model>();
    std::unordered_map<std::string, std::vector<std::size_t>> names;
    std::function<void(const aiNode*, int)> visit = [&](const aiNode* src, int parent) {
        const auto index = model->nodes_.size();
        ModelNode node;
        node.name = src->mName.C_Str();
        node.parent = parent;
        node.local = matrix(src->mTransformation);
        aiVector3D scale, position;
        aiQuaternion rotation;
        src->mTransformation.Decompose(scale, rotation, position);
        node.position = vector(position);
        node.scale = vector(scale);
        node.rotation = quaternion(rotation);
        const auto trs = glm::translate(glm::mat4(1), node.position) * glm::mat4_cast(node.rotation) *
                         glm::scale(glm::mat4(1), node.scale);
        if (std::abs(glm::determinant(trs)) > 1e-12f) node.residual = glm::inverse(trs) * node.local;
        for (unsigned i = 0; i < src->mNumMeshes; ++i) node.meshes.push_back(src->mMeshes[i]);
        model->nodes_.push_back(std::move(node));
        names[src->mName.C_Str()].push_back(index);
        for (unsigned i = 0; i < src->mNumChildren; ++i) visit(src->mChildren[i], static_cast<int>(index));
    };
    visit(source->mRootNode, -1);
    std::vector<glm::mat4> referenceGlobal(model->nodes_.size());
    for (std::size_t i = 0; i < model->nodes_.size(); ++i) {
        auto& node = model->nodes_[i];
        referenceGlobal[i] = node.parent < 0 ? node.local : referenceGlobal[static_cast<std::size_t>(node.parent)] * node.local;
        node.referenceBounds.resize(node.meshes.size());
    }
    auto resolve = [&](const char* name) -> std::size_t {
        auto found = names.find(name);
        if (found == names.end() || found->second.size() != 1)
            throw std::runtime_error(std::string("[Model] Nodo de hueso/canal ausente o ambiguo: ") + name);
        return found->second.front();
    };
    // Reutilización de texturas incrustadas dentro de esta importación.
    std::unordered_map<std::string, std::shared_ptr<Texture2D>> embedded;
    auto texture = [&](const aiMaterial* mat, std::initializer_list<aiTextureType> types,
                       TextureColorSpace space) -> std::shared_ptr<Texture2D> {
        for (auto type : types) {
            if (!mat->GetTextureCount(type)) continue;
            aiString ref;
            unsigned uv = 0;
            if (mat->GetTexture(type, 0, &ref, nullptr, &uv) != AI_SUCCESS) continue;
            if (uv != 0) {
                warn("Mapa con UV distintas de UV0: efecto omitido.");
                return {};
            }
            if (mat->GetTextureCount(type) > 1) warn("Se utiliza la primera capa de cada tipo de mapa.");
            if (const auto* image = source->GetEmbeddedTexture(ref.C_Str())) {
                const auto key = std::string(ref.C_Str()) + ":" + std::to_string(static_cast<int>(space));
                if (auto it = embedded.find(key); it != embedded.end()) return it->second;
                std::shared_ptr<Texture2D> result;
                try {
                    if (!image->mHeight) {
                        result =
                            std::make_shared<Texture2D>(reinterpret_cast<const unsigned char*>(image->pcData), static_cast<std::size_t>(image->mWidth), space);
                    } else {
                        std::vector<unsigned char> rgba(static_cast<std::size_t>(image->mWidth) * image->mHeight * 4);
                        for (std::size_t i = 0; i < rgba.size() / 4; ++i) {
                            rgba[i * 4] = image->pcData[i].r;
                            rgba[i * 4 + 1] = image->pcData[i].g;
                            rgba[i * 4 + 2] = image->pcData[i].b;
                            rgba[i * 4 + 3] = image->pcData[i].a;
                        }
                        result =
                            std::make_shared<Texture2D>(image->mWidth, image->mHeight, rgba.data(), space);
                    }
                } catch (const Texture2D::LoadError& e) {
                    warn(std::string("Textura incrustada invalida: ") + e.what());
                    result = textures_.missing(space);
                }
                embedded[key] = result;
                return result;
            }
            std::string relative = ref.C_Str();
            std::replace(relative.begin(), relative.end(), '\\', '/');
            auto file = std::filesystem::u8path(relative);
            if (!file.is_absolute()) file = full.parent_path() / file;
            return textures_.load(file, space);
        }
        return {};
    };
    for (unsigned i = 0; i < source->mNumMaterials; ++i) {
        const auto* mat = source->mMaterials[i];
        Model::ImportedMaterial result;
        aiColor3D c(1, 1, 1);
        if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, c) == AI_SUCCESS) result.color = color(c);
        if (mat->Get(AI_MATKEY_COLOR_SPECULAR, c) == AI_SUCCESS) {
            result.specularColor = color(c);
            result.specular = 1;
        }
        float value = 0;
        if (mat->Get(AI_MATKEY_SHININESS, value) == AI_SUCCESS && std::isfinite(value))
            result.shininess = std::max(1.0f, value);
        if (mat->Get(AI_MATKEY_SHININESS_STRENGTH, value) == AI_SUCCESS && std::isfinite(value))
            result.specular = std::max(0.0f, value);
        if (mat->Get(AI_MATKEY_OPACITY, value) == AI_SUCCESS && std::isfinite(value)) result.opacity = value;
        result.albedo =
            texture(mat, {aiTextureType_DIFFUSE, aiTextureType_BASE_COLOR}, TextureColorSpace::sRGB);
        const bool hasAlbedoReference = mat->GetTextureCount(aiTextureType_DIFFUSE) != 0 ||
                                        mat->GetTextureCount(aiTextureType_BASE_COLOR) != 0;
        if (!result.albedo && !hasAlbedoReference) {
            aiString materialName;
            if (mat->Get(AI_MATKEY_NAME, materialName) == AI_SUCCESS) {
                std::string stem = materialName.C_Str();
                const bool safeName =
                    !stem.empty() && std::all_of(stem.begin(), stem.end(), [](unsigned char c) {
                        return std::isalnum(c) || c == '_' || c == '-';
                    });
                if (safeName) {
                    std::transform(stem.begin(), stem.end(), stem.begin(),
                                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    const auto inferred = full.parent_path() / (stem + "_color.png");
                    if (std::filesystem::is_regular_file(inferred))
                        result.albedo = textures_.load(inferred, TextureColorSpace::sRGB);
                }
            }
        }
        result.normal = texture(mat, {aiTextureType_NORMALS}, TextureColorSpace::Linear);
        result.height =
            texture(mat, {aiTextureType_HEIGHT, aiTextureType_DISPLACEMENT}, TextureColorSpace::Linear);
        result.occlusion = texture(mat, {aiTextureType_AMBIENT_OCCLUSION, aiTextureType_LIGHTMAP},
                                   TextureColorSpace::Linear);
        result.specularMap = texture(mat, {aiTextureType_SPECULAR}, TextureColorSpace::Linear);
        result.opacityMap = texture(mat, {aiTextureType_OPACITY}, TextureColorSpace::Linear);
        if (result.specularMap && result.specular == 0) result.specular = 1;
        model->materials_.push_back(std::move(result));
    }
    if (model->materials_.empty()) model->materials_.emplace_back();
    for (unsigned i = 0; i < source->mNumMeshes; ++i) {
        const auto* mesh = source->mMeshes[i];
        if (!mesh->mNumVertices || !mesh->mNumFaces)
            throw std::runtime_error("[Model] Malla sin triangulos.");
        if (mesh->mNumBones > MaxSkinBones)
            throw std::runtime_error("[Model] Malla incompatible: excede " + std::to_string(MaxSkinBones) +
                                     " huesos.");
        ModelMesh part;
        part.material = mesh->mMaterialIndex < model->materials_.size() ? mesh->mMaterialIndex : 0;
        MeshData data;
        data.hasUV = mesh->HasTextureCoords(0) != 0;
        data.vertices.resize(mesh->mNumVertices);
        for (unsigned j = 0; j < mesh->mNumVertices; ++j) {
            auto& v = data.vertices[j];
            v.position = vector(mesh->mVertices[j]);
            v.normal = mesh->HasNormals() ? vector(mesh->mNormals[j]) : glm::vec3(0, 1, 0);
            v.uv = mesh->HasTextureCoords(0)
                       ? glm::vec2(mesh->mTextureCoords[0][j].x, mesh->mTextureCoords[0][j].y)
                       : glm::vec2(0);
        }
        for (unsigned j = 0; j < mesh->mNumFaces; ++j) {
            const auto& face = mesh->mFaces[j];
            if (face.mNumIndices != 3) throw std::runtime_error("[Model] Primitiva no triangular.");
            for (unsigned k = 0; k < 3; ++k) data.indices.push_back(face.mIndices[k]);
        }
        std::vector<std::vector<std::pair<int, float>>> influences(mesh->mNumVertices);
        for (unsigned j = 0; j < mesh->mNumBones; ++j) {
            const auto* bone = mesh->mBones[j];
            part.bones.push_back({resolve(bone->mName.C_Str()), matrix(bone->mOffsetMatrix)});
            for (unsigned k = 0; k < bone->mNumWeights; ++k) {
                const auto& w = bone->mWeights[k];
                if (w.mVertexId >= mesh->mNumVertices || !std::isfinite(w.mWeight) || w.mWeight < 0)
                    throw std::runtime_error("[Model] Peso de hueso invalido.");
                if (w.mWeight > 0) influences[w.mVertexId].emplace_back(static_cast<int>(j), w.mWeight);
            }
        }
        for (std::size_t j = 0; j < influences.size(); ++j) {
            auto& list = influences[j];
            std::stable_sort(list.begin(), list.end(), [](auto a, auto b) { return a.second > b.second; });
            const auto count = std::min<std::size_t>(4, list.size());
            float sum = 0;
            for (std::size_t k = 0; k < count; ++k) sum += list[k].second;
            for (std::size_t k = 0; k < count && sum > 0; ++k) {
                data.vertices[j].boneIds[static_cast<int>(k)] = list[k].first;
                data.vertices[j].boneWeights[static_cast<int>(k)] = list[k].second / sum;
            }
        }
        if (!part.bones.empty()) {
            for (std::size_t n = 0; n < model->nodes_.size(); ++n) {
                auto& node = model->nodes_[n];
                for (std::size_t slot = 0; slot < node.meshes.size(); ++slot)
                    if (node.meshes[slot] == i)
                        node.referenceBounds[slot] =
                            skinReferenceBounds(data, part, referenceGlobal[n], referenceGlobal);
            }
        }
        part.mesh = std::make_shared<Mesh>(std::move(data));
        if (part.bones.empty()) {
            for (auto& node : model->nodes_)
                for (std::size_t slot = 0; slot < node.meshes.size(); ++slot)
                    if (node.meshes[slot] == i) node.referenceBounds[slot] = part.mesh->localBounds();
        }
        model->meshes_.push_back(std::move(part));
    }
    if (model->meshes_.empty()) throw std::runtime_error("[Model] Archivo sin mallas.");
    std::unordered_set<std::string> ids;
    if (extension == ".fbx")
        for (unsigned i = 0; i < source->mNumAnimations; ++i) {
            const auto* src = source->mAnimations[i];
            AnimationClip clip;
            clip.name = src->mName.C_Str();
            const auto base = clip.name.empty() ? "clip_" + std::to_string(i) : clip.name;
            clip.id = base;
            for (unsigned suffix = 1; !ids.insert(clip.id).second; ++suffix)
                clip.id = base + "#" + std::to_string(suffix);
            const double ticks = src->mTicksPerSecond > 0 ? src->mTicksPerSecond : 25.0;
            if (!std::isfinite(ticks) || !std::isfinite(src->mDuration))
                throw std::runtime_error("[Model] Tiempo de animacion invalido.");
            clip.duration = std::max(0.0, src->mDuration / ticks);
            for (unsigned j = 0; j < src->mNumChannels; ++j) {
                const auto* channel = src->mChannels[j];
                AnimationChannel dst;
                dst.node = resolve(channel->mNodeName.C_Str());
                auto seconds = [&](double t) {
                    if (!std::isfinite(t)) throw std::runtime_error("[Model] Clave de tiempo invalida.");
                    const double value = t / ticks;
                    clip.duration = std::max(clip.duration, value);
                    return value;
                };
                for (unsigned k = 0; k < channel->mNumPositionKeys; ++k)
                    dst.positions.push_back(
                        {seconds(channel->mPositionKeys[k].mTime), vector(channel->mPositionKeys[k].mValue)});
                for (unsigned k = 0; k < channel->mNumRotationKeys; ++k)
                    dst.rotations.push_back({seconds(channel->mRotationKeys[k].mTime), quaternion(channel->mRotationKeys[k].mValue)});
                for (unsigned k = 0; k < channel->mNumScalingKeys; ++k)
                    dst.scales.push_back(
                        {seconds(channel->mScalingKeys[k].mTime), vector(channel->mScalingKeys[k].mValue)});
                sortKeys(dst.positions);
                sortKeys(dst.rotations);
                sortKeys(dst.scales);
                clip.channels.push_back(std::move(dst));
            }
            model->clips_.push_back(std::move(clip));
        }
    cache_[cacheKey] = model;
    return model;
}
