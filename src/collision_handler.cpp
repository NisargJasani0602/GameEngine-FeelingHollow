#include "collision_handler.h"

#include <mutex>
#include <vector>

namespace collision_handler {

namespace {
std::mutex gHandlerMutex;
std::vector<CollisionCallback> gHandlers;
} // namespace

void registerCollisionHandler(const CollisionCallback &callback)
{
    std::lock_guard<std::mutex> lock(gHandlerMutex);
    gHandlers.push_back(callback);
}

void clearCollisionHandlers()
{
    std::lock_guard<std::mutex> lock(gHandlerMutex);
    gHandlers.clear();
}

void notifyCollisionHandlers(Entity &moving, Entity &other, const CollisionContact &contact)
{
    std::vector<CollisionCallback> handlersCopy;
    {
        std::lock_guard<std::mutex> lock(gHandlerMutex);
        handlersCopy = gHandlers;
    }

    for (auto &handler : handlersCopy)
    {
        if (handler)
        {
            handler(moving, other, contact);
        }
    }
}

} // namespace collision_handler
