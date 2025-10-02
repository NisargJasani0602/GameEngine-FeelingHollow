// Use Engine and Entity to create a window with three entities
#include "engine/engine.h"
#include "engine/entity.h"
#include <SDL3_image/SDL_image.h>
#include "input_handler.h"
#include "engine/physics.h"
#include "engine/collision.h"

const int gameWindowWidth = 1200;
const int gameWindowHeight = 800;
// float globalScale = 1.0f;
// float globalScale = 1.0f;
const static char* gameWindowTitle = "Feeling Loopy";
Engine engine;
SDL_Renderer* renderer;

static SDL_Texture* loadTexture(SDL_Renderer* renderer, const char* path) {
    SDL_Texture* tex = IMG_LoadTexture(renderer, path);
    if (!tex) {
        SDL_Log("Failed to load %s: %s", path, SDL_GetError());
    }
    return tex;
}

void initialiseEntities() {
    //Initialise Static Platform 
    SDL_Texture *platformTexture = loadTexture(renderer, "media/front_stones.png");
    Entity platform(std::string("Platform"), -20.0f, gameWindowHeight - platformTexture->h,
        static_cast<float>(gameWindowWidth * 2.0),
        static_cast<float>(platformTexture->h),
        platformTexture, 
        1, 1, 0, //frames, rows, animDelay
        false, // isAffectedByGravity
        false, // isEnemy
        true, // isPlatform (collidable floor)
        [](Entity &) {}
    );
    engine.addEntity(platform);

    // Initialise Automoving entity 1 
    SDL_Texture *droneTexture = loadTexture(renderer, "media/aspid_crop.png");
    Entity drone(
        std::string("Drone"), 30, 30, droneTexture->w/6, droneTexture->h,
        0, 0, 0, 0,
        true, false, true, false,
        true, // isCollidable
        droneTexture, 6, 1, 6, 0.6f, false, [](Entity &) {});
    // Define velocity vectors (vx, vy) with number of updates for the drone
    std::vector<Entity::PathVector> pathVectors = {
        Entity::PathVector{25.0f, 0.0f, 1000}, // move right
        Entity::PathVector{0.0f, 40.0f, 500},  // move down
        Entity::PathVector{25.0f, -25.0f, 700} // move up-left diagonally
    };
    drone.setPathVectors(pathVectors);
    engine.addEntity(drone);

    // Initialise Automoving entity 2
    SDL_Texture* droneTexture2 = loadTexture(renderer, "media/aluba_crop.png");
    Entity drone2(std::string("Drone"), 700, 50, droneTexture2->w/4, droneTexture2->h/3,
        0, 0, 0, 0, 
        true, false, true, false,
        true, // isCollidable
        droneTexture2, 
        4, 3, 10, 0.3f, 
        false,  
        [](Entity&){});
    std::vector<Entity::PathVector> pathVectors2 = {
        Entity::PathVector{-20.0f, 0.0f, 1000},   // move left
        Entity::PathVector{0.0f, 40.0f, 1000},    // move down
        Entity::PathVector{25.0f, -25.0f, 700}   // move up-right diagonally
    };
    drone2.setPathVectors(pathVectors2);
    engine.addEntity(drone2);

    // Initialise Moving Platform Entity 1
    SDL_Texture *movingPlatformTexture = loadTexture(renderer, "media/floor.png");
    Entity movingPlatform(
        std::string("movingPlatform"), 10, 550, movingPlatformTexture->w, movingPlatformTexture->h,
        0, 0, 0, 0,
        true, false, false, true,
        true, // isCollidable
        movingPlatformTexture,
        1, 0, 0, 0.75,
        false,
        [](Entity &) {});
    std::vector<Entity::PathVector> pathVectorsPlatform = {
        Entity::PathVector{25.0f, 0.0f, 2000},  // move right
        Entity::PathVector{-25.0f, 0.0f, 2000}, // move left
    };
    movingPlatform.setPathVectors(pathVectorsPlatform);
    engine.addEntity(movingPlatform);

    // Initialise Moving Platform Entity 2
    SDL_Texture *movingPlatformTexture1 = loadTexture(renderer, "media/floor.png");
    Entity movingPlatform1(
        std::string("movingPlatform1"), gameWindowWidth - 10, 640,
        movingPlatformTexture1->w, movingPlatformTexture1->h,
        0, 0, 0, 0,
        true, false, false, true,
        true, // isCollidable
        movingPlatformTexture1,
        1, 0, 0, 0.75,
        false,
        [](Entity &) {});
    std::vector<Entity::PathVector> pathVectorsPlatform1 = {
        Entity::PathVector{-25.0f, 0.0f, 2000}, // move right
        Entity::PathVector{25.0f, 0.0f, 2000},  // move left
    };
    movingPlatform1.setPathVectors(pathVectorsPlatform1);
    engine.addEntity(movingPlatform1);

    // Implemented a static ledge
    SDL_Texture *staticLedgeTexture = loadTexture(renderer, "media/floor.png");
    Entity staticLedge(
        std::string("StaticLedge"),
        450.0f, 420.f, // position
        static_cast<float>(staticLedgeTexture->w),
        static_cast<float>(staticLedgeTexture->h),
        staticLedgeTexture,
        1, 1, 0,        // frames, rows, animDelay
        false,          // isAffectedByGravity
        false,          // isEnemy
        true,           // isPlatform (collidable floor)
        [](Entity &) {} // no-op update
    );
    staticLedge.setScale(0.75f);
    engine.addEntity(staticLedge);

    // When the player collides with the coin, the coin disappears and a message is logged
    SDL_Texture *coinTexture = loadTexture(renderer, "media/dream_gate_inv_icon.png");
    const float coinScale = 0.35f;
    Entity coin(
        std::string("FirstCoin"), 650.0f, platform.getY() - static_cast<float>(coinTexture->h) * coinScale,
        static_cast<float>(coinTexture->w), static_cast<float>(coinTexture->h),
        coinTexture,
        1, 1, 0,      // frames, rows, animDelay
        false,          // isAffectedByGravity
        false,          // isEnemy
        true,           // isPlatform (collidable floor)
        [](Entity &e) {
            e.setDisabled(true);
            e.setScale(0.0f);
            e.setHeight(0.0f);
            e.setWidth(0.0f);
            SDL_Log("First Coin collected!");
        }
    );
    coin.setScale(coinScale);
    engine.addEntity(coin);

    Entity coin2(
        std::string("SecondCoin"), 570.0f, staticLedge.getY() - static_cast<float>(coinTexture->h) * coinScale,
         static_cast<float>(coinTexture->w), static_cast<float>(coinTexture->h),
        coinTexture,
        1, 1, 0,      // frames, rows, animDelay
        false,          // isAffectedByGravity
        false,          // isEnemy
        true,           // isPlatform (collidable floor)
        [](Entity &e) {
            e.setDisabled(true);
            e.setScale(0.0f);
            e.setHeight(0.0f);
            e.setWidth(0.0f);
            SDL_Log("Second Coin collected!");
        }
    );
    coin2.setScale(coinScale);
    engine.addEntity(coin2);

    // Initialise Controllable Player Entity
    SDL_Texture *playerTexture = loadTexture(renderer, "media/darkworld_character_cainhurst_right.png");
    Entity player(
        std::string("Player"), 2 * gameWindowWidth / 3, gameWindowHeight / 3,
        playerTexture->w / 4, playerTexture->h,
        0, 0, 0, 0,
        true,  // isMovable
        true,  // isControllable
        false, // isEnemy
        false, // isPlatform
        true,  // isCollidable
        playerTexture,
        4, 1, 20, 1.5,
        true,
        [](Entity &) {}
    );

    Entity *playerPtr = engine.addEntity(player);
    input_handler::setControlledEntity(playerPtr);

    // setControlledEntity(playerPtr);            // legacy keyboard input module

    input_handler::setControlledEntity(playerPtr); // new input handler module
    //input_handler::setKeyMapFor(playerPtr, input_handler::KeyMap{ SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_LSHIFT });

    if (!platformTexture || !droneTexture || !playerTexture || !movingPlatformTexture) {
        if (platformTexture) SDL_DestroyTexture(platformTexture);
        if (droneTexture) SDL_DestroyTexture(droneTexture);
        if (playerTexture) SDL_DestroyTexture(playerTexture);
        if (movingPlatformTexture) SDL_DestroyTexture(movingPlatformTexture);
        if (movingPlatformTexture) SDL_DestroyTexture(movingPlatformTexture);
        SDL_Log("Failed to load one or more textures: %s", SDL_GetError());
        return;
    }
}

int main(int, char**) {
    if (!engine.init(gameWindowTitle, gameWindowWidth, gameWindowHeight)) {
        return 1;
    }
    renderer = engine.getRenderer();

    initialiseEntities();

    engine.run();

    engine.cleanup();
    return 0;
}
