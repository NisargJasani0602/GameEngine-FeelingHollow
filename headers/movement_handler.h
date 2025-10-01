#pragma once

#include <vector>

#include "entity.h"

namespace movement_handler {

void registerStanding(Entity &entity, Entity &platform);
void clearStanding(const Entity &entity);
void updateCarriedEntities(std::vector<Entity> &entities);
void finalizeFrame();

} // namespace movement_handler
