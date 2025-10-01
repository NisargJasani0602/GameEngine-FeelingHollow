#ifndef ENTITY_H
#define ENTITY_H

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <functional>
#include <vector>
#include <string>
#include <atomic>
#include <mutex>
#include <cstdint>
#include "structs.hpp"
#include "timeline.hpp"


class Entity
{
public:
    // Constructor for static entities 
    Entity(std::string nameParam, const Vector2 &positionParam, float widthParam, float heightParam, SDL_Texture *textureParam,
           int frameColumnCountParam, int frameRowCountParam, int animationDelayParam, bool affectedByGravityFlag, bool enemyFlag, bool platformFlag,
           const std::function<void(Entity &)> &updateFunctionParam, Timeline *timelineAnchor = nullptr, int64_t timelineTicValue = 1);

    // Constructor for Non-static entities
    Entity(std::string nameParam, const Vector2 &positionParam, float widthParam, float heightParam, const Vector2 &velocityParam, const Vector2 &accelerationParam,
           bool movableFlag, bool controllableFlag, bool enemyFlag, bool platformFlag, bool collidableFlag, SDL_Texture *textureParam,
           int frameColumnCountParam, int frameRowCountParam, int animationDelayParam, float scaleParam, bool affectedByGravityFlag,
           const std::function<void(Entity &)> &updateFunctionParam, Timeline *timelineAnchor = nullptr, int64_t timelineTicValue = 1);

    Entity(const Entity &other);
    Entity &operator=(const Entity &other);
    Entity(Entity &&other) noexcept;
    Entity &operator=(Entity &&other) noexcept;

    struct PathVector
    {
        Vector2 velocity;
        int updates;
    };

    // Getters
    std::string getName() const;
    Vector2 getPosition() const;
    Vector2 getVelocity() const;
    Vector2 getAcceleration() const;
    float getWidth() const;
    float getHeight() const;
    bool isMovable() const;
    bool isControllable() const;
    bool isEnemy() const;
    bool isJumping() const;
    bool isReset() const;
    bool isPlatform() const;
    bool isCollidable() const;
    bool isDisabled() const;
    bool getisAffectedByGravity() const;
    SDL_Texture *getTexture() const;
    int getFrameColumnCount() const;
    int getFrameRowCount() const;
    int getCurrentFrameRow() const;
    int getCurrentFrameColumn() const;
    int getAnimationDelay() const;
    std::function<void(Entity &)> getUpdateFunction() const;
    float getScale() const;
    std::vector<PathVector> getPathVectors() const;
    int getNextPathVectorIndex() const;
    int getPathVectorUpdatesRemaining() const;
    bool hasPathVectors() const;
    int64_t getId() const;
    Timeline *getTimeline();
    const Timeline *getTimeline() const;
    int64_t consumeTimelineDelta();
    void setTimeline(Timeline *timelineAnchor, int64_t timelineTicValue = 1);

    // Setters
    void setName(const std::string &nameParam);
    void setPosition(const Vector2 &positionParam);
    void setVelocity(const Vector2 &velocityParam);
    void setAcceleration(const Vector2 &accelerationParam);
    void setWidth(float widthParam);
    void setHeight(float heightParam);
    void setTexture(SDL_Texture *textureParam);
    void setMovable(bool movableFlag);
    void setControllable(bool controllableFlag);
    void setisAffectedByGravity(bool affectedFlag);
    void setDisabled(bool disabledFlag);
    void setEnemy(bool enemyFlag);
    void setJumping(bool jumpingFlag);
    void setReset(bool resetFlagValue);
    void isPlatform(bool platformFlag);
    void isCollidable(bool collidableFlag);
    void setFrameColumnCount(int frameColumnCountParam);
    void setFrameRowCount(int frameRowCountParam);
    void setCurrentFrameRow(int currentFrameRowParam);
    void setCurrentFrameColumn(int currentFrameColumnParam);
    void setAnimationDelay(int animationDelayParam);
    void setUpdateFunction(const std::function<void(Entity &)> &updateFunctionParam);
    void setScale(float scaleParam);
    void setPathVectors(const std::vector<PathVector> &vectors);
    void setNextPathVectorIndex(int index);
    void setPathVectorUpdatesRemaining(int updates);

    void update();

private:
    std::string name;

    Vector2 position;
    float width;
    float height;

    Vector2 velocity;
    Vector2 acceleration;

    bool movable;
    bool controllable;
    bool affectedByGravity;
    bool enemy;
    bool jumping;
    bool resetFlag;
    bool platform;
    bool disabled;
    bool collidable;

    SDL_Texture *texture;

    int frameColumnCount;
    int frameRowCount;
    int currentFrameRow;
    int currentFrameColumn;
    int animationDelay;
    float scale;

    std::function<void(Entity &)> updateFunction;

    std::vector<PathVector> pathVectors;
    int nextPathVectorIndex;
    int pathVectorUpdatesRemaining;

    int64_t id;

    Timeline *timeline;
    int64_t timelineTic;
    int64_t lastUpdateTime;
    int64_t lastAnchorTic;

    mutable std::mutex stateMutex;

    static std::atomic<int64_t> nextId;

    void copyStateFrom(const Entity &other);
    void rescaleLastUpdateTime(int64_t oldAnchorTic, int64_t newAnchorTic);
};

#endif
