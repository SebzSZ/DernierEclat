#pragma once

#include <memory>

class Application;
class GameObject;
class ShaderProgram;
class Mesh;

// Opcional. Destino: test/CollisionChecks.h, junto a ColliderCheckScene.cpp.
void addCollisionChecks(Application& app, GameObject& probe, GameObject& target,
                        std::shared_ptr<ShaderProgram> shader, std::shared_ptr<Mesh> sphere);
