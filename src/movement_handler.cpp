#include "movement_handler.h"

#include <unordered_map>

#include "physics.h"

namespace movement_handler {
namespace {
struct StandingInfo {
    int64_t platformId = -1;
    bool collidedThisFrame = false;
};

static std::unordered_map<int64_t, StandingInfo> gStandingEntities;

static Entity* findEntityById(std::vector<Entity>& entities, int64_t id)
{
    for (auto& entity : entities) {
        if (entity.getId() == id) {
            return &entity;
        }
    }
    return nullptr;
}
} // namespace

void registerStanding(Entity& entity, Entity& platform)
{
    if (!entity.isControllable() || !platform.isPlatform()) {
        return;
    }

    auto& info = gStandingEntities[entity.getId()];
    info.platformId = platform.getId();
    info.collidedThisFrame = true;
}

void clearStanding(const Entity& entity)
{
    gStandingEntities.erase(entity.getId());
}

void updateCarriedEntities(std::vector<Entity>& entities)
{
    if (gStandingEntities.empty()) {
        return;
    }

    const float deltaTime = Physics::getDeltaTime();

    for (auto& pair : gStandingEntities) {
        const int64_t entityId = pair.first;
        const StandingInfo& info = pair.second;

        Entity* entity = findEntityById(entities, entityId);
        if (!entity || !entity->isControllable() || entity->isDisabled()) {
            continue;
        }

        Entity* platform = findEntityById(entities, info.platformId);
        if (!platform || platform->isDisabled()) {
            continue;
        }

        Vector2 entityPosition = entity->getPosition();
        const Vector2 platformVelocity = platform->getVelocity();
        entityPosition.x += platformVelocity.x * deltaTime;
        entityPosition.y += platformVelocity.y * deltaTime;
        entity->setPosition(entityPosition);
    }
}

void finalizeFrame()
{
    for (auto it = gStandingEntities.begin(); it != gStandingEntities.end();) {
        if (!it->second.collidedThisFrame) {
            it = gStandingEntities.erase(it);
        } else {
            it->second.collidedThisFrame = false;
            ++it;
        }
    }
}

} // namespace movement_handler
