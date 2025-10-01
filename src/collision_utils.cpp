#include "collision_utils.h"

#include <algorithm>

SDL_FRect makeBoundingRect(const Entity &entity)
{
    const Vector2 pos = entity.getPosition();
    return SDL_FRect{pos.x, pos.y, entity.getWidth() * entity.getScale(), entity.getHeight() * entity.getScale()};
}

CollisionContact buildContact(const SDL_FRect &movingRect, const SDL_FRect &otherRect)
{
    CollisionContact contact;

    const float overlapX = std::min(movingRect.x + movingRect.w, otherRect.x + otherRect.w) -
                           std::max(movingRect.x, otherRect.x);
    const float overlapY = std::min(movingRect.y + movingRect.h, otherRect.y + otherRect.h) -
                           std::max(movingRect.y, otherRect.y);

    if (overlapX <= 0.0f || overlapY <= 0.0f)
    {
        return contact;
    }

    contact.hasCollision = true;
    contact.overlap = Vector2{overlapX, overlapY};

    if (overlapX < overlapY)
    {
        const float centerMoving = movingRect.x + movingRect.w * 0.5f;
        const float centerOther = otherRect.x + otherRect.w * 0.5f;
        contact.direction = (centerMoving < centerOther) ? CollisionDirection::Right : CollisionDirection::Left;
    }
    else
    {
        const float centerMovingY = movingRect.y + movingRect.h * 0.5f;
        const float centerOtherY = otherRect.y + otherRect.h * 0.5f;
        contact.direction = (centerMovingY < centerOtherY) ? CollisionDirection::Down : CollisionDirection::Up;
    }

    switch (contact.direction)
    {
    case CollisionDirection::Left:
        contact.normal = Vector2{1.0f, 0.0f};
        break;
    case CollisionDirection::Right:
        contact.normal = Vector2{-1.0f, 0.0f};
        break;
    case CollisionDirection::Up:
        contact.normal = Vector2{0.0f, 1.0f};
        break;
    case CollisionDirection::Down:
        contact.normal = Vector2{0.0f, -1.0f};
        break;
    default:
        contact.normal = Vector2{0.0f, 0.0f};
        break;
    }

    return contact;
}

bool shouldProcessForAxis(const CollisionContact &contact, float dirX, float dirY)
{
    const bool considersX = dirX != 0.0f;
    const bool considersY = dirY != 0.0f;

    if (!contact.hasCollision)
    {
        return false;
    }

    if (!considersX && !considersY)
    {
        return true;
    }

    if (considersX && considersY)
    {
        return true;
    }

    if (considersX && (contact.direction == CollisionDirection::Left || contact.direction == CollisionDirection::Right))
    {
        return true;
    }

    if (considersY && (contact.direction == CollisionDirection::Up || contact.direction == CollisionDirection::Down))
    {
        return true;
    }

    return true;
}
