#pragma once

#include <functional>

#include "collision_utils.h"

namespace collision_handler {

using CollisionCallback = std::function<void(Entity&, Entity&, const CollisionContact&)>;

void registerCollisionHandler(const CollisionCallback& callback);
void clearCollisionHandlers();
void notifyCollisionHandlers(Entity& moving, Entity& other, const CollisionContact& contact);

} // namespace collision_handler
