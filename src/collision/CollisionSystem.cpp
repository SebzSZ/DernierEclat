#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>

#include "collision/CollisionSystem.h"
#include "collision/CollisionQueries.h"
#include "components/Collider.h"
#include "scene/Scene.h"

namespace {
    bool same(const GeometryBounds& a, const GeometryBounds& b) {
        return a.box.min == b.box.min && a.box.max == b.box.max && a.sphere.center == b.sphere.center &&
               a.sphere.radius == b.sphere.radius;
    }

    bool accepts(CollisionFilter filter, bool trigger) {
        return filter == CollisionFilter::All || (filter == CollisionFilter::Triggers ? trigger : !trigger);
    }

    WorldVolume translated(const WorldVolume& source, const glm::vec3& offset) {
        return std::visit(
            [&](auto shape) -> WorldVolume {
                using T = std::decay_t<decltype(shape)>;
                if constexpr (std::is_same_v<T, AABB>) {
                    shape.min += offset;
                    shape.max += offset;
                } else
                    shape.center += offset;
                return shape;
            },
            source);
    }

    bool nearby(const WorldVolume& first, const WorldVolume& second, const glm::vec3& probe,
                Contact& contact) {
        contact = Collision::contact(translated(first, probe), second);
        if (contact.state == ContactState::Separated || glm::dot(contact.normal, probe) >= 0.0f) return false;
        contact.state = ContactState::Touching;
        contact.depth = 0.0f; // La penetración de la sonda NO es penetración de la pose aceptada.
        return true;
    }
}

const CollisionParticipant* CollisionSnapshot::find(GameObject::ID id) const {
    const auto found = std::lower_bound(
        participants_.begin(), participants_.end(), id,
        [](const auto& participant, GameObject::ID value) { return participant.id < value; });
    return found != participants_.end() && found->id == id ? &*found : nullptr;
}

CollisionSystem::CollisionSystem(Scene& scene) : scene_(scene) {
    detected_.origin_ = this;
}

CollisionSnapshot CollisionSystem::collect(bool frameOnly) const {
    CollisionSnapshot result;
    result.origin_ = this;
    result.frame_ = frame_;
    for (const auto& object : scene_.objects()) {
        if (!object->isActiveInHierarchy()) continue;
        auto* collider = object->getComponent<Collider>();
        if (!collider || !collider->isEnabled()) continue;
        if (frameOnly && (eligible_.count(object->id()) == 0 || !collider->started_)) continue;
        const auto local = collider->localBounds();
        result.participants_.push_back(
            {object->id(), collider->isTrigger(), collider->type(), local,
             Collision::transformVolume(local, collider->type(), object->transform().worldMatrix())});
    }
    std::sort(result.participants_.begin(), result.participants_.end(),
              [](const auto& a, const auto& b) { return a.id < b.id; });
    return result;
}

CollisionSnapshot CollisionSystem::snapshot() const {
    return collect(false);
}

void CollisionSystem::validateView(const CollisionSnapshot& view) const {
    if (view.origin_ != this)
        throw std::invalid_argument("[Collision] La instantanea pertenece a otro sistema.");
}

void CollisionSystem::validateRecording(const CollisionSnapshot& view) const {
    validateView(view);
    if (stage_ != Stage::Recording || view.frame_ != frame_)
        throw std::logic_error(
            "[Collision] Registrar movimiento requiere la fase de actualizacion y una instantanea del mismo frame.");
}

bool CollisionSystem::intersects(GameObject::ID first, GameObject::ID second) const {
    return intersects(snapshot(), first, second);
}

Contact CollisionSystem::contact(GameObject::ID first, GameObject::ID second) const {
    return contact(snapshot(), first, second);
}

bool CollisionSystem::intersects(const CollisionSnapshot& view, GameObject::ID first,
                                 GameObject::ID second) const {
    validateView(view);
    const auto* a = view.find(first);
    const auto* b = view.find(second);
    return first != second && a && b && Collision::intersects(a->world, b->world);
}

Contact CollisionSystem::contact(const CollisionSnapshot& view, GameObject::ID first,
                                 GameObject::ID second) const {
    validateView(view);
    const auto* a = view.find(first);
    const auto* b = view.find(second);
    return first != second && a && b ? Collision::contact(a->world, b->world) : Contact{};
}

std::vector<GameObject::ID> CollisionSystem::overlaps(const CollisionSnapshot& view, GameObject::ID owner,
                                                      const WorldVolume& candidate,
                                                      CollisionFilter filter) const {
    validateView(view);
    std::vector<GameObject::ID> result;
    const auto* source = view.find(owner);
    if (!source) return result;
    for (const auto& other : view.participants()) {
        if (other.id == owner || !accepts(filter, source->isTrigger || other.isTrigger)) continue;
        if (Collision::intersects(candidate, other.world)) result.push_back(other.id);
    }
    return result;
}

std::vector<CollisionHit> CollisionSystem::contacts(const CollisionSnapshot& view, GameObject::ID owner,
                                                    const WorldVolume& candidate,
                                                    CollisionFilter filter) const {
    validateView(view);
    std::vector<CollisionHit> result;
    const auto* source = view.find(owner);
    if (!source) return result;
    for (const auto& other : view.participants()) {
        const bool trigger = source->isTrigger || other.isTrigger;
        if (other.id == owner || !accepts(filter, trigger)) continue;
        const auto value = Collision::contact(candidate, other.world);
        if (value.state != ContactState::Separated) result.push_back({other.id, trigger, value});
    }
    return result;
}

bool CollisionSystem::currentParticipant(const CollisionParticipant& prepared,
                                         CollisionParticipant& current) const {
    if (eligible_.count(prepared.id) == 0) return false;
    auto* object = scene_.find(prepared.id);
    if (!object || !object->isActiveInHierarchy()) return false;
    auto* collider = object->getComponent<Collider>();
    if (!collider || !collider->isEnabled() || collider->type() != prepared.type ||
        collider->isTrigger() != prepared.isTrigger)
        return false;
    current = prepared;
    current.world =
        Collision::transformVolume(prepared.local, prepared.type, object->transform().worldMatrix());
    return true;
}

CollisionSystem::Relation CollisionSystem::relation(const CollisionParticipant& first,
                                                    const CollisionParticipant& second,
                                                    const Contact& contact, const glm::vec3& probe) {
    Relation result;
    result.trigger = first.isTrigger || second.isTrigger;
    result.contact = contact;
    result.probe = probe;
    result.firstType = first.type;
    result.secondType = second.type;
    result.firstLocal = first.local;
    result.secondLocal = second.local;
    return result;
}

bool CollisionSystem::matches(const Relation& value, const CollisionParticipant& first,
                              const CollisionParticipant& second) {
    return value.trigger == (first.isTrigger || second.isTrigger) && value.firstType == first.type &&
           value.secondType == second.type && same(value.firstLocal, first.local) &&
           same(value.secondLocal, second.local);
}

void CollisionSystem::recordAcceptedPose(const CollisionSnapshot& view, GameObject::ID moving) {
    validateRecording(view);
    const auto* prepared = view.find(moving);
    CollisionParticipant source;
    if (!prepared || !currentParticipant(*prepared, source)) return;
    for (const auto& entry : view.participants()) {
        if (entry.id == moving || !(source.isTrigger || entry.isTrigger)) continue;
        CollisionParticipant other;
        if (!currentParticipant(entry, other) || !Collision::intersects(source.world, other.world)) continue;
        const auto& a = source.id < other.id ? source : other;
        const auto& b = source.id < other.id ? other : source;
        observed_[{a.id, b.id}] = relation(a, b, Contact{}, glm::vec3(0));
    }
}

bool CollisionSystem::confirmSolidContact(const CollisionSnapshot& view, GameObject::ID moving,
                                          GameObject::ID obstacle, const glm::vec3& probeOffset) {
    validateRecording(view);
    const double distance = glm::length(glm::dvec3(probeOffset));
    const double limit = ContactProbeDistance * (1.0 + 4.0 * std::numeric_limits<float>::epsilon());
    if (!std::isfinite(distance) || distance <= 0.0 || distance > limit) return false;
    const auto* a = view.find(moving);
    const auto* b = view.find(obstacle);
    CollisionParticipant first, second;
    if (moving == obstacle || !a || !b || !currentParticipant(*a, first) || !currentParticipant(*b, second) ||
        first.isTrigger || second.isTrigger)
        return false;
    auto value = Collision::contact(first.world, second.world);
    if (value.state == ContactState::Separated && !nearby(first.world, second.world, probeOffset, value))
        return false;
    const bool canonical = moving < obstacle;
    if (!canonical) value.normal = -value.normal;
    const auto& lower = canonical ? first : second;
    const auto& upper = canonical ? second : first;
    const auto probe = canonical ? probeOffset : -probeOffset;
    observed_[{lower.id, upper.id}] = relation(lower, upper, value, probe);
    return true;
}

void CollisionSystem::beginFrame(const std::vector<Component*>& components) {
    if (stage_ != Stage::Idle) throw std::logic_error("[Collision] Frame reentrante.");
    ++frame_;
    stage_ = Stage::Recording;
    for (auto* component : components) {
        const auto id = component->object().id();
        receivers_[id].push_back(component);
        if (dynamic_cast<Collider*>(component)) eligible_.insert(id);
    }
}

void CollisionSystem::finishFrame() {
    auto view = collect(true);
    const auto& entries = view.participants();
    std::map<Pair, Relation> next;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        for (std::size_t j = i + 1; j < entries.size(); ++j) {
            const auto& a = entries[i];
            const auto& b = entries[j];
            const Pair key{a.id, b.id};
            const auto observed = observed_.find(key);
            const bool hasObservation = observed != observed_.end() && matches(observed->second, a, b);
            if (a.isTrigger || b.isTrigger) {
                if (Collision::intersects(a.world, b.world) || hasObservation)
                    next.emplace(key, relation(a, b, Contact{}, glm::vec3(0)));
                continue;
            }
            auto value = Collision::contact(a.world, b.world);
            if (value.state != ContactState::Separated) {
                next.emplace(key, relation(a, b, value, -value.normal * ContactProbeDistance));
            } else if (hasObservation) {
                next.emplace(key, observed->second);
            } else {
                const auto previous = previous_.find(key);
                if (previous != previous_.end() && matches(previous->second, a, b) &&
                    nearby(a.world, b.world, previous->second.probe, value))
                    next.emplace(key, relation(a, b, value, previous->second.probe));
            }
        }
    }

    // Orden canónico de parejas; para cada pareja, Exit viejo antes de Enter nuevo.
    std::set<Pair> keys;
    for (const auto& entry : previous_) keys.insert(entry.first);
    for (const auto& entry : next) keys.insert(entry.first);
    std::vector<Event> events;
    for (const auto& key : keys) {
        const auto old = previous_.find(key);
        const auto now = next.find(key);
        const bool continued =
            old != previous_.end() && now != next.end() && old->second.trigger == now->second.trigger;
        if (old != previous_.end() && !continued) {
            auto ended = old->second;
            ended.contact = Contact{};
            events.push_back({key, CollisionPhase::Exit, ended});
        }
        if (now != next.end())
            events.push_back({key, continued ? CollisionPhase::Stay : CollisionPhase::Enter, now->second});
    }
    detected_ = std::move(view);
    previous_ = std::move(next);
    stage_ = Stage::Dispatching;
    for (const auto& event : events) dispatch(event);
    abortFrame(); // Libera únicamente datos transitorios antes del flush de Scene.
}

void CollisionSystem::dispatch(const Event& event) {
    for (int side = 0; side < 2; ++side) {
        const auto self = side == 0 ? event.pair.first : event.pair.second;
        const auto other = side == 0 ? event.pair.second : event.pair.first;
        const auto receivers = receivers_.find(self);
        if (receivers == receivers_.end()) continue;
        Contact contact = event.relation.contact;
        if (side != 0) contact.normal = -contact.normal;
        for (auto* receiver : receivers->second) {
            auto* object = scene_.find(self);
            if (!object || !object->isActiveInHierarchy()) break;
            if (!receiver->enabled_ || !receiver->started_) continue;
            if (event.relation.trigger)
                receiver->onTrigger(event.phase, other);
            else
                receiver->onCollision(event.phase, other, contact);
        }
    }
}

void CollisionSystem::abortFrame() noexcept {
    receivers_.clear();
    eligible_.clear();
    observed_.clear();
    stage_ = Stage::Idle;
}
