#pragma once

#include <SDL3/SDL_rect.h>

#include "entity.h"

enum class CollisionDirection {
    None,
    Left,
    Right,
    Up,
    Down
};

struct CollisionContact {
    bool hasCollision = false;
    CollisionDirection direction = CollisionDirection::None;
    Vector2 normal{0.0f, 0.0f};
    Vector2 overlap{0.0f, 0.0f};
};

SDL_FRect makeBoundingRect(const Entity &entity);
CollisionContact buildContact(const SDL_FRect &movingRect, const SDL_FRect &otherRect);
bool shouldProcessForAxis(const CollisionContact &contact, float dirX, float dirY);
