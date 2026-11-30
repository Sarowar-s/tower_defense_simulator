#pragma once
#include <SDL3/SDL.h>
#include "../systems/GameWorld.hpp"
class Renderer {
public:
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    void draw(SDL_Renderer* renderer,const GameWorld& world,int width,int height,bool showInspector,int inspectorX,int inspectorY);
private:
    void ensureTileTextures(SDL_Renderer* renderer);
    void drawTiledFloor(SDL_Renderer* renderer, int width, int height);
    SDL_Renderer* tileRenderer_ = nullptr;
    SDL_Texture* floorTiles_[4]{};
    SDL_Texture* towerSprites_[5]{};
    SDL_Texture* enemySprites_[5]{};
    static void setColor(SDL_Renderer*,SDL_Color);
    static void line(SDL_Renderer*,float,float,float,float,SDL_Color);
    static void circle(SDL_Renderer*,float,float,float,SDL_Color,int segments=24);
    static void text(SDL_Renderer*,float,float,const char*, SDL_Color, int16_t text_size = 12);
};
