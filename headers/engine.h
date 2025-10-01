#ifndef ENGINE_H
#define ENGINE_H

#include "entity.h"
#include "scaling.h"
#include "timeline.hpp"
#include "physics.h"
#include "collision.h"
#include "input.h"
#include "input_handler.h"
#include "movement_handler.h"
#include "defs.hpp"
#include <cstdint>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <functional>
#include <vector>
#include <utility>

class Engine
{
private:
    SDL_Window *window;
    SDL_Renderer *renderer;
    Timeline timeline;
    int64_t lastTimelineTick;
    double accumulator;
    unsigned long long frameCounter;
    std::vector<Entity> entities;
    scaling::Controller scaler; // Rendering scaling controller

    void processFixedUpdate(double stepSeconds);
    void renderFrame();

public:
    Engine();
    ~Engine();

    bool init(const char* title, int width, int height);
    void run();
    void cleanup();

    Entity* addEntity(const Entity &entity);

    // Expose renderer for texture creation (read-only access)
    SDL_Renderer* getRenderer() const { return renderer; }

    // Read-only access to entities for collision checks
    const std::vector<Entity>& getEntities() const { return entities; }
};

#endif
