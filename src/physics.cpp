#include "physics.h"

// Defaults tuned for pixel units: ~2000 px/s^2 feels platformer-like
float Physics::gravity = 2000.0f;
float Physics::deltaTime = 1.0f / 60.0f;

std::pair<Vector2, Vector2> Physics::applyPhysics(Entity& e) {
    // Read current state
    Vector2 position = e.getPosition();
    Vector2 velocity = e.getVelocity();
    Vector2 acceleration = e.getAcceleration();
    if (!e.isMovable()) return {position, velocity};

    // Apply gravity if the entity is affected by it
    if (e.getisAffectedByGravity()) {
        acceleration.y += gravity;
    }

    // Semi-implicit Euler integration using the entity's own acceleration
    velocity.x += acceleration.x * deltaTime;
    velocity.y += acceleration.y * deltaTime;

    Vector2 targetPosition{
        position.x + velocity.x * deltaTime,
        position.y + velocity.y * deltaTime
    };

    return {targetPosition, velocity};
}

void Physics::setGravity(float g) { 
    gravity = g; 
}
float Physics::getGravity() { 
    return gravity; 
}
void Physics::setDeltaTime(float dt) { 
    deltaTime = dt; 
}
float Physics::getDeltaTime() { 
    return deltaTime; 
}
