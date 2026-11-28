#include <SDL3/SDL.h>
#include <cstdio>
#include <memory>
#include "rendering/Renderer.hpp"
#include "systems/GameWorld.hpp"
#include "third_party/xenui/Button.h"
#include "third_party/xenui/Label.h"
#include "third_party/xenui/TextRenderer.h"
#include "third_party/xenui/WindowUtil.h"

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "DeadZone | Autonomous Defense Simulation", 1400, 900,
        SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);

    // Initialize the framework against this application's SDL window/renderer.
    XenUI::SetWindow(window);
    TextRenderer& textRenderer = TextRenderer::getInstance();
    textRenderer.init(renderer);
    if (!textRenderer.isInitialized()) {
        std::fprintf(stderr,
            "XenonUI TextRenderer could not find a font. "
            "Place a supported .ttf font in ./fonts or check the system fonts.\n");
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    GameWorld world;
    Renderer view;
    bool running = true;
    bool inspector = false;
    bool draggingInspector = false;
    bool buttonCapture = false;
    int inspectorX = 16, inspectorY = 16;
    int dragOffsetX = 0, dragOffsetY = 0;

    // These are real retained-mode XenonUI controls; the simulation remains
    // rendered directly with SDL3 for efficient real-time animation.
    ButtonStyle controlStyle;
    controlStyle.bgColor = {43, 58, 72, 255};
    controlStyle.hoverColor = {69, 102, 126, 255};
    controlStyle.pressedColor = {28, 39, 50, 255};
    controlStyle.textColor = {226, 237, 245, 255};
    controlStyle.drawBackground = true;
    controlStyle.drawBorder = false;
    controlStyle.paddingX = 12;
    controlStyle.paddingY = 7;

    Button pauseButton(
        "Toggle Pause",
        XenUI::PositionParams::Anchored(XenUI::Anchor::TOP_RIGHT, -18, 278),
        controlStyle,
        [&world]() { world.paused = !world.paused; },
        16);
    Button restartButton(
        "Restart Simulation",
        XenUI::PositionParams::Anchored(XenUI::Anchor::TOP_RIGHT, -18, 322),
        controlStyle,
        [&world]() { world.reset(); },
        16);

    // Live HUD values use the supplied retained-mode XenonUI Label widget.
    // Their positions are refreshed each frame so the sidebar follows resizing.
    Label waveLabel("WAVE      0", XenUI::PositionParams::Absolute(0, 96), 14,
                    SDL_Color{120, 205, 245, 255});
    Label scoreLabel("SCORE     0", XenUI::PositionParams::Absolute(0, 124), 14,
                     SDL_Color{255, 215, 135, 255});
    Label livesLabel("CORE LIFE 20", XenUI::PositionParams::Absolute(0, 152), 14,
                     SDL_Color{140, 255, 190, 255});
    Label enemiesLabel("ENEMIES   0", XenUI::PositionParams::Absolute(0, 180), 14,
                       SDL_Color{205, 220, 232, 255});
    Label projectilesLabel("PROJECTILES 0", XenUI::PositionParams::Absolute(0, 208), 14,
                           SDL_Color{173, 199, 216, 255});

    Uint64 previous = SDL_GetPerformanceCounter();
    const double frequency = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
                continue;
            }

            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                pauseButton.recalculateLayout();
                restartButton.recalculateLayout();
            }

            // Keep XenonUI's hover state current. Button.cpp in this local
            // integration copy handles SDL mouse-motion coordinates correctly.
            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                pauseButton.handleEvent(event);
                restartButton.handleEvent(event);
                if (draggingInspector) {
                    int mw = 0, mh = 0;
                    SDL_GetWindowSize(window, &mw, &mh);
                    inspectorX = static_cast<int>(event.motion.x) - dragOffsetX;
                    inspectorY = static_cast<int>(event.motion.y) - dragOffsetY;
                    const int maxX = mw > 430 ? mw - 430 : 0;
                    const int maxY = mh > 390 ? mh - 390 : 0;
                    if (inspectorX < 0) inspectorX = 0;
                    if (inspectorY < 0) inspectorY = 0;
                    if (inspectorX > maxX) inspectorX = maxX;
                    if (inspectorY > maxY) inspectorY = maxY;
                }
                continue;
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                const float mx = event.button.x;
                const float my = event.button.y;
                const SDL_FRect pauseBounds = pauseButton.getBounds();
                const SDL_FRect restartBounds = restartButton.getBounds();
                const auto inside = [mx, my](const SDL_FRect& b) {
                    return mx >= b.x && mx < b.x + b.w &&
                           my >= b.y && my < b.y + b.h;
                };

                if (inside(pauseBounds) || inside(restartBounds)) {
                    pauseButton.handleEvent(event);
                    restartButton.handleEvent(event);
                    buttonCapture = true;
                    continue;
                }

                // The inspector title bar is the drag handle; the rest of the
                // panel captures clicks so they do not select battlefield units.
                if (inspector && mx >= inspectorX && mx < inspectorX + 430 &&
                    my >= inspectorY && my < inspectorY + 390) {
                    if (my < inspectorY + 36) {
                        draggingInspector = true;
                        dragOffsetX = static_cast<int>(mx) - inspectorX;
                        dragOffsetY = static_cast<int>(my) - inspectorY;
                    }
                } else {
                    int mw = 0, mh = 0;
                    SDL_GetWindowSize(window, &mw, &mh);
                    const float fieldW = static_cast<float>(mw - 300);
                    if (fieldW > 0 && mx >= 0 && mx < fieldW && my >= 0 && my < mh) {
                        world.selectEnemyAt(mx / fieldW * 1000.0f,
                                            my / static_cast<float>(mh) * 700.0f);
                    }
                }
                continue;
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
                event.button.button == SDL_BUTTON_LEFT) {
                if (buttonCapture) {
                    pauseButton.handleEvent(event);
                    restartButton.handleEvent(event);
                    buttonCapture = false;
                }
                draggingInspector = false;
                continue;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                switch (event.key.key) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_SPACE: world.paused = !world.paused; break;
                    case SDLK_R: world.reset(); break;
                    case SDLK_I:
                        inspector = !inspector;
                        draggingInspector = false;
                        break;
                    default: break;
                }
            }
        }

        const Uint64 now = SDL_GetPerformanceCounter();
        const float dt = static_cast<float>((now - previous) / frequency);
        previous = now;

        int width = 0, height = 0;
        SDL_GetWindowSize(window, &width, &height);
        // Run the simulation at 2x speed. The GameWorld delta-time cap is raised
        // accordingly so the speed-up remains effective on slower frames too.
        constexpr float simulationSpeed = 2.0f;
        world.update(dt * simulationSpeed, width - 300, height);

        waveLabel.setText("WAVE      " + std::to_string(world.wave));
        scoreLabel.setText("SCORE     " + std::to_string(world.score));
        livesLabel.setText("CORE LIFE " + std::to_string(world.lives));
        livesLabel.setColor(world.lives <= 5 ? SDL_Color{255, 88, 120, 255}
                                             : SDL_Color{140, 255, 190, 255});
        enemiesLabel.setText("ENEMIES   " + std::to_string(world.enemyCount()));
        projectilesLabel.setText("PROJECTILES " + std::to_string(world.projectileCount()));
        const int hudX = width - 280;
        waveLabel.setPosition(hudX, 96);
        scoreLabel.setPosition(hudX, 124);
        livesLabel.setPosition(hudX, 152);
        enemiesLabel.setPosition(hudX, 180);
        projectilesLabel.setPosition(hudX, 208);

        view.draw(renderer, world, width, height, inspector, inspectorX, inspectorY);
        waveLabel.draw(renderer);
        scoreLabel.draw(renderer);
        livesLabel.draw(renderer);
        enemiesLabel.draw(renderer);
        projectilesLabel.draw(renderer);
        // These are fixed HUD controls, so they use a zero camera/view offset.
        const SDL_FPoint uiViewOffset{0.0f, 0.0f};
        pauseButton.draw(renderer, uiViewOffset);
        restartButton.draw(renderer, uiViewOffset);
        SDL_RenderPresent(renderer);
    }

    // Release cached font textures while the renderer is still alive.
    textRenderer.clearCache();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
