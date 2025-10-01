// Fast AABB collision helpers optimized for SDL3
#include "collision.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_rect.h>

#include "engine.h"
#include "movement_handler.h"

// Global engine instance from main.cpp
extern Engine engine;

namespace {

bool applyDefaultCollisionEffects(Entity &moving, Entity &other, const CollisionContact &contact)
{
    bool shouldStop = false;

    if (other.isEnemy() && moving.isControllable())
    {
        moving.setReset(true);
        shouldStop = true;
    }

    if (other.isPlatform() && moving.isControllable() && contact.direction == CollisionDirection::Down)
    {
        moving.setJumping(false);
        movement_handler::registerStanding(moving, other);
    }
    else if (moving.isControllable() && contact.direction != CollisionDirection::None)
    {
        movement_handler::clearStanding(moving);
    }

    if (auto updater = other.getUpdateFunction())
    {
        updater(other);
    }

    return shouldStop;
}

inline bool wouldCollideWithAny(Entity *moving, const Vector2 &newPosition,
                                float *outMaxPenX, float *outMaxPenY,
                                float dirX, float dirY)
{
    if (!moving)
        return false;

    Entity next = *moving; // lightweight copy with proposed position
    next.setPosition(newPosition);

    const SDL_FRect movingRect = makeBoundingRect(next);
    bool collided = false;
    float maxPenX = 0.0f;
    float maxPenY = 0.0f;

    const auto &entities = engine.getEntities();
    for (const auto &other : entities)
    {
        if (other.isDisabled())
            continue;
        if (&other == moving)
            continue;

        auto [xOverlap, yOverlap] = areEntitiesColliding(next, other);
        if (!(xOverlap && yOverlap) || !other.isCollidable())
            continue;

        const SDL_FRect otherRect = makeBoundingRect(other);
        const CollisionContact contact = buildContact(movingRect, otherRect);
        if (!shouldProcessForAxis(contact, dirX, dirY))
        {
            continue;
        }

        Entity &mutableOther = const_cast<Entity &>(other);
        const bool stop = applyDefaultCollisionEffects(*moving, mutableOther, contact);
        collision_handler::notifyCollisionHandlers(*moving, mutableOther, contact);

        collided = true;
        if (outMaxPenX && dirX != 0.0f)
        {
            const float penX = (dirX > 0.0f) ? ((movingRect.x + movingRect.w) - otherRect.x)
                                             : ((otherRect.x + otherRect.w) - movingRect.x);
            if (penX > maxPenX)
                maxPenX = penX;
        }
        if (outMaxPenY && dirY != 0.0f)
        {
            const float penY = (dirY > 0.0f) ? ((movingRect.y + movingRect.h) - otherRect.y)
                                             : ((otherRect.y + otherRect.h) - movingRect.y);
            if (penY > maxPenY)
                maxPenY = penY;
        }

        if (stop)
        {
            movement_handler::clearStanding(*moving);
            break;
        }
    }

    if (outMaxPenX)
        *outMaxPenX = maxPenX;
    if (outMaxPenY)
        *outMaxPenY = maxPenY;

    return collided;
}

} // namespace

void handle_collision(Entity &e, const Vector2 &targetPosition, const Vector2 &targetVelocity)
{
    const Vector2 startPosition = e.getPosition();
    Vector2 position = startPosition;
    const Vector2 prevVelocity = e.getVelocity();

    // X axis: move to target or to contact using max penetration, clamped to avoid reversing
    const float dx = targetPosition.x - position.x;
    const float dirX = (dx > 0.0f) ? 1.0f : (dx < 0.0f ? -1.0f : 0.0f);
    bool collidedX = false;
    if (dirX != 0.0f)
    {
        float maxPenX = 0.0f;
        Vector2 probePos = position;
        probePos.x = targetPosition.x;
        collidedX = wouldCollideWithAny(&e, probePos, &maxPenX, nullptr, dirX, 0.0f);
        if (!collidedX)
        {
            position.x = targetPosition.x;
        }
        else
        {
            const float backoff = SDL_min(SDL_fabsf(dx), maxPenX);
            const float candidate = targetPosition.x - dirX * backoff;
            position.x = (dirX > 0.0f) ? SDL_max(candidate, startPosition.x) : SDL_min(candidate, startPosition.x);
        }
    }

    // Y axis: move to target or to contact similarly, using updated X
    const float dy = targetPosition.y - position.y;
    const float dirY = (dy > 0.0f) ? 1.0f : (dy < 0.0f ? -1.0f : 0.0f);
    bool collidedY = false;
    if (dirY != 0.0f)
    {
        float maxPenY = 0.0f;
        Vector2 probePos = position;
        probePos.y = targetPosition.y;
        collidedY = wouldCollideWithAny(&e, probePos, nullptr, &maxPenY, 0.0f, dirY);
        if (!collidedY)
        {
            position.y = targetPosition.y;
        }
        else
        {
            const float backoff = SDL_min(SDL_fabsf(dy), maxPenY);
            const float candidate = targetPosition.y - dirY * backoff;
            position.y = (dirY > 0.0f) ? SDL_max(candidate, startPosition.y) : SDL_min(candidate, startPosition.y);
        }
    }

    e.setPosition(position);

    Vector2 newVelocity = targetVelocity;
    if (collidedX)
    {
        newVelocity.x = e.isControllable() ? 0.0f : prevVelocity.x;
    }
    if (collidedY)
    {
        newVelocity.y = e.isControllable() ? 0.0f : prevVelocity.y;
    }
    e.setVelocity(newVelocity);
}

std::pair<bool, bool> areEntitiesColliding(const Entity &a, const Entity &b)
{
    const SDL_FRect ra = makeBoundingRect(a);
    const SDL_FRect rb = makeBoundingRect(b);
    const bool xOverlap = (ra.x < rb.x + rb.w) && (ra.x + ra.w > rb.x);
    const bool yOverlap = (ra.y < rb.y + rb.h) && (ra.y + ra.h > rb.y);
    return {xOverlap, yOverlap};
}
