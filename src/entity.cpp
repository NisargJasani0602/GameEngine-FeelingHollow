#include "entity.h"

#include <mutex>
#include <utility>

std::atomic<int64_t> Entity::nextId{0};

Entity::Entity(std::string nameParam, const Vector2 &positionParam, float widthParam, float heightParam, SDL_Texture *textureParam,
               int frameColumnCountParam, int frameRowCountParam, int animationDelayParam, bool affectedByGravityFlag, bool enemyFlag, bool platformFlag,
               const std::function<void(Entity &)> &updateFunctionParam, Timeline *timelineAnchor, int64_t timelineTicValue)
    : name(std::move(nameParam)),
      position(positionParam),
      width(widthParam),
      height(heightParam),
      velocity({0.0f, 0.0f}),
      acceleration({0.0f, 0.0f}),
      movable(false),
      controllable(false),
      affectedByGravity(affectedByGravityFlag),
      enemy(enemyFlag),
      jumping(false),
      resetFlag(false),
      platform(platformFlag),
      disabled(false),
      collidable(true),
      texture(textureParam),
      frameColumnCount(frameColumnCountParam),
      frameRowCount(frameRowCountParam),
      currentFrameRow(0),
      currentFrameColumn(0),
      animationDelay(animationDelayParam),
      scale(1.0f),
      updateFunction(updateFunctionParam),
      pathVectors(),
      nextPathVectorIndex(-1),
      pathVectorUpdatesRemaining(0),
      id(nextId.fetch_add(1)),
      timeline(timelineAnchor),
      timelineTic(timelineTicValue > 0 ? timelineTicValue : 1),
      lastUpdateTime(timelineAnchor ? timelineAnchor->getTime() : 0),
      lastAnchorTic(timelineAnchor ? timelineAnchor->getAnchorTic() : timelineTic)
{
}

Entity::Entity(std::string nameParam, const Vector2 &positionParam, float widthParam, float heightParam, const Vector2 &velocityParam, const Vector2 &accelerationParam,
               bool movableFlag, bool controllableFlag, bool enemyFlag, bool platformFlag, bool collidableFlag, SDL_Texture *textureParam,
               int frameColumnCountParam, int frameRowCountParam, int animationDelayParam, float scaleParam, bool affectedByGravityFlag,
               const std::function<void(Entity &)> &updateFunctionParam, Timeline *timelineAnchor, int64_t timelineTicValue)
    : name(std::move(nameParam)),
      position(positionParam),
      width(widthParam),
      height(heightParam),
      velocity(velocityParam),
      acceleration(accelerationParam),
      movable(movableFlag),
      controllable(controllableFlag),
      affectedByGravity(affectedByGravityFlag),
      enemy(enemyFlag),
      jumping(false),
      resetFlag(false),
      platform(platformFlag),
      disabled(false),
      collidable(collidableFlag),
      texture(textureParam),
      frameColumnCount(frameColumnCountParam),
      frameRowCount(frameRowCountParam),
      currentFrameRow(0),
      currentFrameColumn(0),
      animationDelay(animationDelayParam),
      scale(scaleParam),
      updateFunction(updateFunctionParam),
      pathVectors(),
      nextPathVectorIndex(-1),
      pathVectorUpdatesRemaining(0),
      id(nextId.fetch_add(1)),
      timeline(timelineAnchor),
      timelineTic(timelineTicValue > 0 ? timelineTicValue : 1),
      lastUpdateTime(timelineAnchor ? timelineAnchor->getTime() : 0),
      lastAnchorTic(timelineAnchor ? timelineAnchor->getAnchorTic() : timelineTic)
{
}

Entity::Entity(const Entity &other)
    : name(other.name),
      position(other.position),
      width(other.width),
      height(other.height),
      velocity(other.velocity),
      acceleration(other.acceleration),
      movable(other.movable),
      controllable(other.controllable),
      affectedByGravity(other.affectedByGravity),
      enemy(other.enemy),
      jumping(other.jumping),
      resetFlag(other.resetFlag),
      platform(other.platform),
      disabled(other.disabled),
      collidable(other.collidable),
      texture(other.texture),
      frameColumnCount(other.frameColumnCount),
      frameRowCount(other.frameRowCount),
      currentFrameRow(other.currentFrameRow),
      currentFrameColumn(other.currentFrameColumn),
      animationDelay(other.animationDelay),
      scale(other.scale),
      updateFunction(other.updateFunction),
      pathVectors(other.pathVectors),
      nextPathVectorIndex(other.nextPathVectorIndex),
      pathVectorUpdatesRemaining(other.pathVectorUpdatesRemaining),
      id(other.id),
      timeline(other.timeline),
      timelineTic(other.timelineTic),
      lastUpdateTime(other.lastUpdateTime),
      lastAnchorTic(other.lastAnchorTic)
{
}

Entity &Entity::operator=(const Entity &other)
{
    if (this != &other)
    {
        copyStateFrom(other);
    }
    return *this;
}

Entity::Entity(Entity &&other) noexcept
    : name(std::move(other.name)),
      position(other.position),
      width(other.width),
      height(other.height),
      velocity(other.velocity),
      acceleration(other.acceleration),
      movable(other.movable),
      controllable(other.controllable),
      affectedByGravity(other.affectedByGravity),
      enemy(other.enemy),
      jumping(other.jumping),
      resetFlag(other.resetFlag),
      platform(other.platform),
      disabled(other.disabled),
      collidable(other.collidable),
      texture(other.texture),
      frameColumnCount(other.frameColumnCount),
      frameRowCount(other.frameRowCount),
      currentFrameRow(other.currentFrameRow),
      currentFrameColumn(other.currentFrameColumn),
      animationDelay(other.animationDelay),
      scale(other.scale),
      updateFunction(other.updateFunction),
      pathVectors(std::move(other.pathVectors)),
      nextPathVectorIndex(other.nextPathVectorIndex),
      pathVectorUpdatesRemaining(other.pathVectorUpdatesRemaining),
      id(other.id),
      timeline(other.timeline),
      timelineTic(other.timelineTic),
      lastUpdateTime(other.lastUpdateTime),
      lastAnchorTic(other.lastAnchorTic)
{
    std::lock_guard<std::mutex> otherLock(other.stateMutex);
    other.disabled = false;
    other.jumping = false;
    other.resetFlag = false;
    other.timeline = nullptr;
}

Entity &Entity::operator=(Entity &&other) noexcept
{
    if (this != &other)
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        std::lock_guard<std::mutex> otherLock(other.stateMutex);
        name = std::move(other.name);
        position = other.position;
        width = other.width;
        height = other.height;
        velocity = other.velocity;
        acceleration = other.acceleration;
        movable = other.movable;
        controllable = other.controllable;
        affectedByGravity = other.affectedByGravity;
        enemy = other.enemy;
        jumping = other.jumping;
        resetFlag = other.resetFlag;
        platform = other.platform;
        disabled = other.disabled;
        collidable = other.collidable;
        texture = other.texture;
        frameColumnCount = other.frameColumnCount;
        frameRowCount = other.frameRowCount;
        currentFrameRow = other.currentFrameRow;
        currentFrameColumn = other.currentFrameColumn;
        animationDelay = other.animationDelay;
        scale = other.scale;
        updateFunction = other.updateFunction;
        pathVectors = std::move(other.pathVectors);
        nextPathVectorIndex = other.nextPathVectorIndex;
        pathVectorUpdatesRemaining = other.pathVectorUpdatesRemaining;
        id = other.id;
        timeline = other.timeline;
        timelineTic = other.timelineTic;
        lastUpdateTime = other.lastUpdateTime;
        lastAnchorTic = other.lastAnchorTic;

        other.disabled = false;
        other.jumping = false;
        other.resetFlag = false;
        other.timeline = nullptr;
    }
    return *this;
}

std::string Entity::getName() const { return name; }
Vector2 Entity::getPosition() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return position;
}
Vector2 Entity::getVelocity() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return velocity;
}
Vector2 Entity::getAcceleration() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return acceleration;
}
float Entity::getWidth() const { return width; }
float Entity::getHeight() const { return height; }
bool Entity::isMovable() const { return movable; }
bool Entity::isControllable() const { return controllable; }
bool Entity::isEnemy() const { return enemy; }
bool Entity::isJumping() const { return jumping; }
bool Entity::isPlatform() const { return platform; }
bool Entity::isReset() const { return resetFlag; }
bool Entity::isCollidable() const { return collidable; }
bool Entity::isDisabled() const { return disabled; }
bool Entity::getisAffectedByGravity() const { return affectedByGravity; }
SDL_Texture *Entity::getTexture() const { return texture; }
int Entity::getFrameColumnCount() const { return frameColumnCount; }
int Entity::getFrameRowCount() const { return frameRowCount; }
int Entity::getCurrentFrameRow() const { return currentFrameRow; }
int Entity::getCurrentFrameColumn() const { return currentFrameColumn; }
int Entity::getAnimationDelay() const { return animationDelay; }
std::function<void(Entity &)> Entity::getUpdateFunction() const { return updateFunction; }
float Entity::getScale() const { return scale; }

std::vector<Entity::PathVector> Entity::getPathVectors() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return pathVectors;
}

int Entity::getNextPathVectorIndex() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return nextPathVectorIndex;
}

int Entity::getPathVectorUpdatesRemaining() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return pathVectorUpdatesRemaining;
}

bool Entity::hasPathVectors() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return !pathVectors.empty() && nextPathVectorIndex >= 0 && nextPathVectorIndex < static_cast<int>(pathVectors.size());
}

void Entity::setName(const std::string &nameParam) { name = nameParam; }

void Entity::setPosition(const Vector2 &positionParam)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    position = positionParam;
}

void Entity::setVelocity(const Vector2 &velocityParam)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    velocity = velocityParam;
}

void Entity::setAcceleration(const Vector2 &accelerationParam)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    acceleration = accelerationParam;
}

void Entity::setWidth(float widthParam) { width = widthParam; }
void Entity::setHeight(float heightParam) { height = heightParam; }
void Entity::setTexture(SDL_Texture *textureParam) { texture = textureParam; }
void Entity::setMovable(bool movableFlag) { movable = movableFlag; }
void Entity::setControllable(bool controllableFlag) { controllable = controllableFlag; }
void Entity::setisAffectedByGravity(bool affectedFlag) { affectedByGravity = affectedFlag; }
void Entity::setDisabled(bool disabledFlag) { disabled = disabledFlag; }
void Entity::setEnemy(bool enemyFlag) { enemy = enemyFlag; }
void Entity::setJumping(bool jumpingFlag) { jumping = jumpingFlag; }
void Entity::setReset(bool resetFlagValue) { resetFlag = resetFlagValue; }
void Entity::isPlatform(bool platformFlag) { platform = platformFlag; }
void Entity::isCollidable(bool collidableFlag) { collidable = collidableFlag; }
void Entity::setFrameColumnCount(int frameColumnCountParam) { frameColumnCount = frameColumnCountParam; }
void Entity::setFrameRowCount(int frameRowCountParam) { frameRowCount = frameRowCountParam; }
void Entity::setCurrentFrameRow(int currentFrameRowParam) { currentFrameRow = currentFrameRowParam; }
void Entity::setCurrentFrameColumn(int currentFrameColumnParam) { currentFrameColumn = currentFrameColumnParam; }
void Entity::setAnimationDelay(int animationDelayParam) { animationDelay = animationDelayParam; }
void Entity::setScale(float scaleParam) { scale = scaleParam; }
void Entity::setUpdateFunction(const std::function<void(Entity &)> &updateFunctionParam) { updateFunction = updateFunctionParam; }

void Entity::setPathVectors(const std::vector<PathVector> &vectors)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    pathVectors = vectors;
    if (pathVectors.empty())
    {
        nextPathVectorIndex = -1;
        pathVectorUpdatesRemaining = 0;
    }
    else
    {
        nextPathVectorIndex = 0;
        pathVectorUpdatesRemaining = 0;
    }
}

void Entity::setNextPathVectorIndex(int index)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    nextPathVectorIndex = index;
}

void Entity::setPathVectorUpdatesRemaining(int updates)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    pathVectorUpdatesRemaining = updates;
}

void Entity::update()
{
    if (updateFunction)
    {
        updateFunction(*this);
    }
}

int64_t Entity::getId() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return id;
}

Timeline *Entity::getTimeline()
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return timeline;
}

const Timeline *Entity::getTimeline() const
{
    std::lock_guard<std::mutex> lock(stateMutex);
    return timeline;
}

int64_t Entity::consumeTimelineDelta()
{
    if (!timeline)
    {
        return 0;
    }

    std::lock_guard<std::mutex> lock(stateMutex);
    const int64_t currentAnchorTic = timeline->getAnchorTic();
    if (currentAnchorTic != lastAnchorTic)
    {
        rescaleLastUpdateTime(lastAnchorTic, currentAnchorTic);
        lastAnchorTic = currentAnchorTic;
    }

    const int64_t currentTime = timeline->getTime();
    const int64_t delta = currentTime - lastUpdateTime;
    lastUpdateTime = currentTime;

    if (timelineTic > 1)
    {
        return delta / timelineTic;
    }
    return delta;
}

void Entity::setTimeline(Timeline *timelineAnchor, int64_t timelineTicValue)
{
    std::lock_guard<std::mutex> lock(stateMutex);
    timeline = timelineAnchor;
    timelineTic = timelineTicValue > 0 ? timelineTicValue : 1;
    if (timeline)
    {
        lastAnchorTic = timeline->getAnchorTic();
        lastUpdateTime = timeline->getTime();
    }
    else
    {
        lastAnchorTic = timelineTic;
        lastUpdateTime = 0;
    }
}

void Entity::copyStateFrom(const Entity &other)
{
    if (this == &other)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(stateMutex);
    std::lock_guard<std::mutex> otherLock(other.stateMutex);
    name = other.name;
    position = other.position;
    width = other.width;
    height = other.height;
    velocity = other.velocity;
    acceleration = other.acceleration;
    movable = other.movable;
    controllable = other.controllable;
    affectedByGravity = other.affectedByGravity;
    enemy = other.enemy;
    jumping = other.jumping;
    resetFlag = other.resetFlag;
    platform = other.platform;
    disabled = other.disabled;
    collidable = other.collidable;
    texture = other.texture;
    frameColumnCount = other.frameColumnCount;
    frameRowCount = other.frameRowCount;
    currentFrameRow = other.currentFrameRow;
    currentFrameColumn = other.currentFrameColumn;
    animationDelay = other.animationDelay;
    scale = other.scale;
    updateFunction = other.updateFunction;
    pathVectors = other.pathVectors;
    nextPathVectorIndex = other.nextPathVectorIndex;
    pathVectorUpdatesRemaining = other.pathVectorUpdatesRemaining;
    id = other.id;
    timeline = other.timeline;
    timelineTic = other.timelineTic;
    lastUpdateTime = other.lastUpdateTime;
    lastAnchorTic = other.lastAnchorTic;
}

void Entity::rescaleLastUpdateTime(int64_t oldAnchorTic, int64_t newAnchorTic)
{
    if (oldAnchorTic <= 0 || newAnchorTic <= 0 || oldAnchorTic == newAnchorTic)
    {
        return;
    }

    const long double scaleFactor = static_cast<long double>(oldAnchorTic) /
                                    static_cast<long double>(newAnchorTic);
    lastUpdateTime = static_cast<int64_t>(static_cast<long double>(lastUpdateTime) * scaleFactor);
}
