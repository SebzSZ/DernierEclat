#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

#include "graphics/Model.h"
#include "graphics/TextureLoader.h"

class ModelLoader {
public:
    explicit ModelLoader(TextureLoader& textures) : textures_(textures) {}
    std::shared_ptr<const Model> load(const std::filesystem::path& path);

private:
    TextureLoader& textures_;
    std::unordered_map<std::string, std::weak_ptr<const Model>> cache_;
};
