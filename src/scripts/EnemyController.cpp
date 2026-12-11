#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <vector>

#include "collision/CollisionMovement.h"
#include "collision/CollisionQueries.h"
#include "components/Animator.h"
#include "components/Collider.h"
#include "components/AudioSource.h"
#include "core/Application.h"
#include "game/GameHud.h"
#include "game/LabyrinthConfig.h"
#include "game/LabyrinthNavigation.h"

bool flashlightHits(GameObject& enemy, GameObject::ID player, GameObject::ID lamp);

namespace {
    using namespace LabyrinthNavigation;
    namespace Data = LabyrinthData;
    namespace Config = LabyrinthConfig;
    using ID = GameObject::ID;

    // Grafo de navegación y margen de paso.
    constexpr int Count = static_cast<int>(Data::Nodes.size());
    constexpr float Clearance = Config::EnemyRadius + 0.03f * Config::WorldScale;

    glm::vec2 node(int n) {
        return xz(Data::Nodes[n]) * Config::WorldScale;
    }

    class EnemyController final : public Component {
    public:
        EnemyController(Application& app, GameHud& hud, ID player, Animator* animator, ID lamp)
            : app_(app), hud_(hud), player_(player), animator_(animator), lamp_(lamp) {
            for (auto [a, b] : Data::Edges) {
                adjacent_[a].push_back(b);
                adjacent_[b].push_back(a);
            }
        }

    private:

        // Estados de comportamiento.
        enum class State { Patrol, Chase, Return, FinalChase };

        // Selección de un nodo alcanzable desde una posición.
        int reachableNode(glm::vec2 p, float clearance) const {
            int best = -1;
            float distance = std::numeric_limits<float>::infinity();
            for (int i = 0; i < Count; ++i) {
                const auto d = node(i) - p;
                const float squared = glm::dot(d, d);
                if (squared >= distance || !clear(p, node(i), clearance))
                    continue;
                best = i;
                distance = squared;
            }
            return best;
        }

        // Búsqueda de ruta mediante A*.
        std::vector<int> route(int start, int goal) const {
            if (start < 0 || goal < 0)
                return {};
            std::array<float, Count> g;
            g.fill(std::numeric_limits<float>::infinity());
            std::array<int, Count> parent;
            parent.fill(-1);
            using Entry = std::pair<float, int>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
            g[start] = 0;
            open.emplace(glm::length(node(start) - node(goal)), start);
            while (!open.empty()) {
                auto [f, current] = open.top();
                open.pop();
                if (f > g[current] + glm::length(node(current) - node(goal)) + 1e-4f)
                    continue;
                if (current == goal) {
                    std::vector<int> path;
                    for (int i = goal; i >= 0; i = parent[i])
                        path.push_back(i);
                    std::reverse(path.begin(), path.end());
                    return path;
                }
                for (int next : adjacent_[current]) {
                    float cost = g[current] + glm::length(node(next) - node(current));
                    if (cost >= g[next])
                        continue;
                    g[next] = cost;
                    parent[next] = current;
                    open.emplace(cost + glm::length(node(next) - node(goal)), next);
                }
            }
            return {};
        }

        // Transiciones de estado y reinicio de la ruta.
        void change(State state) {
            if (state_ == state)
                return;
            state_ = state;
            recalc_ = 0;
            path_.clear();
            cursor_ = 0;
            if (state == State::Chase)
                hud_.showNotice(u8"¡Te he encontrado!", 2.0f);
            if (state == State::Chase || state == State::FinalChase)
                if (auto* audio = object().getComponent<AudioSource>())
                    audio->play();
        }

        // Inicio de patrulla desde la posición de aparición.
        void onStart() override {
            const auto position = xz(transform().worldPosition());

            float nearestDistance = std::numeric_limits<float>::infinity();

            for (std::size_t i = 0; i < Data::Patrol.size(); ++i) {
                const float distance = glm::length(node(Data::Patrol[i]) - position);

                if (distance < nearestDistance) {
                    nearestDistance = distance;
                    patrol_ = i;
                }
            }

            patrol_ = (patrol_ + 1) % Data::Patrol.size();

            if (animator_ && Config::EnemyStun < animator_->clips().size())
                animator_->play(Config::EnemyStun);
            if (animator_ && Config::EnemyRun >= animator_->clips().size()) {
                std::cerr << "[Enemy] Indice de carrera invalido; se usara caminar.\n";
                runClip_ = Config::EnemyCooldown;
            } else {
                runClip_ = Config::EnemyRun;
            }
        }

        // Actualización del enemigo por fotograma.
        void onUpdate(float dt) override {
            if (hud_.health() <= 0)
                return;
            auto* player = object().scene().find(player_);
            if (!player)
                return;
            const auto p = xz(transform().worldPosition());
            const auto target = xz(player->transform().worldPosition());
            const float distance = glm::length(target - p);
            damageTimer_ = std::max(0.0f, damageTimer_ - dt);
            stunTimer_ = std::max(0.0f, stunTimer_ - dt);
            recalc_ -= dt;

            // Detección, pérdida del jugador y persecución final.
            if (hud_.collected() >= GameAssets::MaxObjects)
                change(State::FinalChase);
            else if (state_ == State::Chase && distance > Config::LoseRange)
                change(State::Return);
            else if ((state_ == State::Patrol || state_ == State::Return) &&
                     distance <= Config::DetectionRange)
                change(State::Chase);

            const bool chase = state_ == State::Chase || state_ == State::FinalChase;
            const bool attack = chase && distance <= Config::AttackRange && clear(p, target);
            auto* collider = object().getComponent<Collider>();

            // Aturdimiento por la linterna.
            if (stunTimer_ > 0.0f) {
                updatePresentation(false);
                return;
            }
            const bool illuminated = flashlightHits(object(), player_, lamp_);
            if (!illuminated)
                stunArmed_ = true;
            if (illuminated && stunArmed_) {
                stunArmed_ = false;
                stunTimer_ = 5.0f;
                recalc_ = 0.0f;
                path_.clear();
                cursor_ = 0;
                if (collider)
                    collider->setTrigger(true);
                hud_.showNotice(u8"Enemigo aturdido", 2.0f);
                updatePresentation(false);
                return;
            }
            // Durante la recuperación el enemigo permanece quieto y no bloquea al jugador.
            // No debe desplazarse como trigger: CollisionMovement ignoraría también los muros.
            if (collider && collider->isTrigger()) {
                if (damageTimer_ > 0.0f) {
                    updatePresentation(false, false, true);
                    return;
                }
                const auto* playerCollider = player->getComponent<Collider>();
                if (playerCollider &&
                    !Collision::intersects(collider->worldVolume(), playerCollider->worldVolume())) {
                    collider->setTrigger(false);
                } else if (!attack) {
                    updatePresentation(false);
                    return;
                }
            }

            // Ataque o desplazamiento hacia el destino.
            bool moving = false;
            if (attack) {
                if (distance > 1e-4f && (!collider || !collider->isTrigger())) {
                    auto direction = glm::normalize(target - p);
                    CollisionMovement::moveXZ(
                        object(), {0, 0},
                        glm::angleAxis(std::atan2(-direction.x, -direction.y), glm::vec3(0, 1, 0)));
                }
                if (damageTimer_ <= 0) {
                    damageTimer_ = Config::DamageInterval;
                    if (collider)
                        collider->setTrigger(true);
                    hud_.setHealth(hud_.health() - 1);
                    if (auto* hitSound = player->getComponent<AudioSource>())
                        hitSound->play();
                    if (hud_.health() == 0)
                        app_.changeScene("DefeatScene");
                    else
                        hud_.showNotice(u8"¡Te he alcanzado!", 1.0f);
                }
            } else {

                // Selección de destino, velocidad y ruta.
                const glm::vec2 destination = chase ? target : node(Data::Patrol[patrol_]);
                const float speed = state_ == State::FinalChase ? Config::FinalSpeed
                                    : chase                     ? Config::ChaseSpeed
                                                                : Config::PatrolSpeed;
                glm::vec2 waypoint = p;
                bool haveWaypoint = false;
                if (clear(p, destination, Clearance)) {
                    waypoint = destination;
                    haveWaypoint = true;
                    path_.clear();
                    cursor_ = 0;
                    recalc_ = 0;
                } else {
                    if (recalc_ <= 0) {
                        int start = reachableNode(p, Clearance);
                        if (start < 0)
                            start = reachableNode(p, Config::EnemyRadius - 0.01f * Config::WorldScale);
                        int goal = chase ? reachableNode(destination, Clearance) : Data::Patrol[patrol_];
                        // El jugador puede estar junto a un muro: seleccionar un nodo visible.
                        if (goal < 0 && chase)
                            goal = reachableNode(destination, 0);
                        path_ = route(start, goal);
                        cursor_ = 0;
                        recalc_ = 0.4f;
                    }
                    while (cursor_ < path_.size() &&
                           glm::length(node(path_[cursor_]) - p) < 0.08f * Config::WorldScale)
                        ++cursor_;
                    // Evita zigzags, pero solo corta segmentos realmente transitables.
                    while (cursor_ + 1 < path_.size() && clear(p, node(path_[cursor_ + 1]), Clearance))
                        ++cursor_;
                    if (cursor_ < path_.size()) {
                        waypoint = node(path_[cursor_]);
                        haveWaypoint = true;
                    }
                }
                if (!chase && glm::length(destination - p) < 0.12f * Config::WorldScale) {
                    patrol_ = (patrol_ + 1) % Data::Patrol.size();
                    change(State::Patrol);
                    recalc_ = 0;
                    haveWaypoint = false;
                }

                // Movimiento físico hacia el siguiente punto.
                if (haveWaypoint) {
                    const auto delta = waypoint - p;
                    const float length = glm::length(delta);
                    if (length > 1e-4f) {
                        const auto direction = delta / length;
                        const auto rotation =
                            glm::angleAxis(std::atan2(-direction.x, -direction.y), glm::vec3(0, 1, 0));
                        // No se sobrepasa el waypoint; las colisiones siguen activas.
                        const auto result = CollisionMovement::moveXZ(
                            object(), direction * std::min(speed * dt, length), rotation);
                        moving = glm::length(xz(result.displacement)) > 1e-4f;
                        if (!moving)
                            recalc_ = 0;
                    }
                }
            }
            updatePresentation(moving, chase, damageTimer_ > 0.0f);
        }

        // Animación según el movimiento.
        void updatePresentation(bool moving, bool running = false, bool coolingDown = false) {
            if (animator_) {
                const auto clip = coolingDown ? Config::EnemyCooldown
                                  : moving    ? (running ? runClip_ : Config::EnemyCooldown)
                                              : Config::EnemyStun;
                if (clip < animator_->clips().size())
                    animator_->play(clip);
            }
        }

        // Referencias, temporizadores y estado de navegación.
        Application& app_;
        GameHud& hud_;
        ID player_;
        Animator* animator_;
        std::size_t runClip_ = Config::EnemyRun;
        ID lamp_;
        float stunTimer_ = 0.0f;
        bool stunArmed_ = true;
        State state_ = State::Patrol;
        std::array<std::vector<int>, Count> adjacent_;
        std::vector<int> path_;
        std::size_t cursor_ = 0, patrol_ = 0;
        float recalc_ = 0, damageTimer_ = 0;
    };
}

void attachEnemyController(GameObject& enemy, Application& app, GameHud& hud, GameObject::ID player,
                           Animator* animator, GameObject::ID lamp) {
    enemy.addComponent(std::make_unique<EnemyController>(app, hud, player, animator, lamp));
}
