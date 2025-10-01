// Simple collision helpers for Entities (AABB)
#ifndef COLLISION_H
#define COLLISION_H

#include <SDL3/SDL.h>
#include <utility>

#include "collision_utils.h"
#include "collision_handler.h"

// Returns which axes overlap: {xOverlap, yOverlap}
std::pair<bool, bool> areEntitiesColliding(const Entity &a, const Entity &b);

// Register a listener that will be invoked for every collision that occurs during resolution
using collision_handler::registerCollisionHandler;
using collision_handler::clearCollisionHandlers;
using collision_handler::notifyCollisionHandlers;
using collision_handler::CollisionCallback;

// Move entity to target while resolving collisions; updates position and velocity
void handle_collision(Entity& e, const Vector2 &targetPosition, const Vector2 &targetVelocity);

#endif // COLLISION_H
