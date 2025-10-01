#include "engine.h"

namespace {

constexpr double kFixedTimeStepSeconds = 1.0 / 60.0;
constexpr double kMaxFrameTimeSeconds = 0.25;

}

Engine::Engine()
    : window(nullptr),
      renderer(nullptr),
      timeline(nullptr, 1),
      lastTimelineTick(0),
      accumulator(0.0),
      frameCounter(0) {}

Engine::~Engine() {
    cleanup();
}

bool Engine::init(const char *title, int width, int height)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return false;
    }

    if (!SDL_CreateWindowAndRenderer(title, width, height, 0, &window, &renderer))
    {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }

    SDL_SetWindowResizable(window, true);
    // Initialize logical render size baseline and default scaling mode
    scaler.init(window, renderer, width, height, entities);
    // Register scaling controller with input to handle key toggles
    input_handler::setScalingController(&scaler, renderer, &entities);

    timeline.reset(nullptr, 1);
    lastTimelineTick = timeline.getTime();
    accumulator = 0.0;
    frameCounter = 0;

    for (auto &entity : entities)
    {
        entity.setTimeline(&timeline);
    }
    return true;
}


void handleSpriteSheetAnimation(Entity &e, unsigned long long frame)
{
    const int frameRowCount = e.getFrameRowCount();
    const int frameColumnCount = e.getFrameColumnCount();
    const int animationDelay = e.getAnimationDelay();

    if (frameColumnCount > 0 && animationDelay > 0 && frame % animationDelay == 0)
    {
        int currentFrameColumn = e.getCurrentFrameColumn();
        int currentFrameRow = e.getCurrentFrameRow();

        if (currentFrameColumn + 1 >= frameColumnCount)
        {
            currentFrameColumn = 0;
            currentFrameRow++;
            if (currentFrameRow >= frameRowCount)
            {
                currentFrameRow = 0;
            }
        }
        else
        {
            currentFrameColumn++;
        }

        e.setCurrentFrameColumn(currentFrameColumn);
        e.setCurrentFrameRow(currentFrameRow);
    }
}

void handleAutoMovingEntityUpdate(Entity &e)
{
    if (e.isControllable() or !e.isMovable() or !e.hasPathVectors())
        return;

    int updatesRemaining = e.getPathVectorUpdatesRemaining();
    if (updatesRemaining <= 0)
    {
        int nextIndex = e.getNextPathVectorIndex();
        const std::vector<Entity::PathVector> pathVectors = e.getPathVectors();
        const Entity::PathVector &pv = pathVectors[nextIndex];
        e.setVelocity(pv.velocity);
        e.setPathVectors(pathVectors); // Refresh to update internal state
        e.setNextPathVectorIndex((nextIndex + 1) % pathVectors.size());
        e.setPathVectorUpdatesRemaining(pv.updates);
    }
    else
    {
        e.setPathVectorUpdatesRemaining(updatesRemaining - 1);
    }
}

void Engine::run()
{
    if (!window || !renderer)
    {
        return;
    }

    bool running = true;
    SDL_Event event;

    accumulator = 0.0;
    lastTimelineTick = timeline.getTime();
    frameCounter = 0;

    while (running)
    {
        const int64_t currentTick = timeline.getTime();
        const int64_t deltaTicks = currentTick - lastTimelineTick;
        lastTimelineTick = currentTick;

        double deltaSeconds = static_cast<double>(deltaTicks) / NANOSECONDS_TO_SECONDS;
        if (deltaSeconds < 0.0)
        {
            deltaSeconds = 0.0;
        }
        else if (deltaSeconds > kMaxFrameTimeSeconds)
        {
            deltaSeconds = kMaxFrameTimeSeconds;
        }

        accumulator += deltaSeconds;

        input::detect();
        input_handler::handleInput();

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
            else if (event.type == SDL_EVENT_MOUSE_WHEEL)
            {
                scaler.onMouseWheel(event, window);
            }

            input_handler::handleEvent(event);
        }

        bool updated = false;
        while (accumulator >= kFixedTimeStepSeconds)
        {
            accumulator -= kFixedTimeStepSeconds;
            ++frameCounter;
            processFixedUpdate(kFixedTimeStepSeconds);
            updated = true;
        }

        if (updated)
        {
            renderFrame();
        }
        else
        {
            SDL_Delay(1);
        }
    }
}

void Engine::processFixedUpdate(double stepSeconds)
{
    const bool paused = input_handler::isPaused();
    if (!paused)
    {
        Physics::setDeltaTime(static_cast<float>(stepSeconds));
    }

    for (auto &entity : entities)
    {
        if (entity.isDisabled())
        {
            continue;
        }

        if (!paused)
        {
            if (entity.isControllable() && entity.isReset())
            {
                entity.setPosition(Vector2{500.0f, -100.0f});
                entity.setVelocity(Vector2{0.0f, 0.0f});
                entity.setReset(false);
            }

            handleSpriteSheetAnimation(entity, frameCounter);
            handleAutoMovingEntityUpdate(entity);

            std::pair<Vector2, Vector2> targetVectors = Physics::applyPhysics(entity);
            handle_collision(entity, targetVectors.first, targetVectors.second);
        }
    }

    if (!paused)
    {
        movement_handler::updateCarriedEntities(entities);
    }
    movement_handler::finalizeFrame();
}

void Engine::renderFrame()
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
    SDL_RenderClear(renderer);

    for (auto &entity : entities)
    {
        if (entity.isDisabled())
        {
            continue;
        }

        SDL_FRect src{static_cast<float>(entity.getCurrentFrameColumn()) * entity.getWidth(),
                      entity.getCurrentFrameRow() * entity.getHeight(),
                      entity.getWidth(),
                      entity.getHeight()};

        const float entityScale = entity.getScale();
        Vector2 position = entity.getPosition();
        SDL_FRect dst{position.x, position.y, entity.getWidth() * entityScale, entity.getHeight() * entityScale};

        if (SDL_Texture *tex = entity.getTexture())
        {
            SDL_RenderTexture(renderer, tex, &src, &dst);
        }
    }

    if (input_handler::isPaused())
    {
        int renderWidth = 0;
        int renderHeight = 0;
        SDL_GetRenderOutputSize(renderer, &renderWidth, &renderHeight);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
        SDL_FRect fade{0.0f, 0.0f, static_cast<float>(renderWidth), static_cast<float>(renderHeight)};
        SDL_RenderFillRect(renderer, &fade);
    }

    SDL_RenderPresent(renderer);
}

void Engine::cleanup()
{
    for (auto &e : entities)
    {
        if (SDL_Texture *tex = e.getTexture())
        {
            SDL_DestroyTexture(tex);
        }
    }

    if (renderer)
    {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window)
    {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
}

Entity *Engine::addEntity(const Entity &entity)
{
    entities.push_back(entity);
    Entity &stored = entities.back();
    stored.setTimeline(&timeline);
    return &stored;
}
