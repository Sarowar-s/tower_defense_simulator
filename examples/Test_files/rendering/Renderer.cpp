#include "Renderer.hpp"
#include "../third_party/xenui/TextRenderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#ifdef VOIDWATCH_HAS_SDL3_IMAGE
#include <SDL3_image/SDL_image.h>
#endif


void Renderer::setColor(SDL_Renderer *renderer, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

void Renderer::line(SDL_Renderer *renderer, float x1, float y1, float x2, float y2, SDL_Color color)
{
    setColor(renderer, color);
    SDL_RenderLine(renderer, x1, y1, x2, y2);
}

void Renderer::circle(SDL_Renderer *renderer, float x, float y, float radius, SDL_Color color, int segments)
{
    if (radius <= 0.0f || segments < 3)
        return;
    setColor(renderer, color);
    constexpr float tau = 6.2831853071795864769f;
    float previousX = x + radius;
    float previousY = y;
    for (int i = 1; i <= segments; ++i)
    {
        const float angle = tau * static_cast<float>(i) / static_cast<float>(segments);
        const float nextX = x + std::cos(angle) * radius;
        const float nextY = y + std::sin(angle) * radius;
        SDL_RenderLine(renderer, previousX, previousY, nextX, nextY);
        previousX = nextX;
        previousY = nextY;
    }
}

void Renderer::text(SDL_Renderer *renderer, float x, float y, const char *value,  SDL_Color color, int16_t text_size)
{
    if (!renderer || !value || !*value)
        return;

    TextRenderer &textRenderer = TextRenderer::getInstance();
    if (textRenderer.isInitialized())
    {
        textRenderer.renderText(value,
                                static_cast<int>(std::lround(x)),
                                static_cast<int>(std::lround(y)),
                                color, text_size);
    }
}

Renderer::~Renderer()
{
    for (auto *&texture : floorTiles_)
    {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
    }
    for (auto *&texture : towerSprites_)
    {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
    }
    for (auto *&texture : enemySprites_)
    {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = nullptr;
    }
}

void Renderer::ensureTileTextures(SDL_Renderer *renderer)
{
#ifdef VOIDWATCH_HAS_SDL3_IMAGE
    if (tileRenderer_ == renderer && floorTiles_[0])
        return;
    if (tileRenderer_ && tileRenderer_ != renderer)
    {
        for (auto *&texture : floorTiles_)
        {
            if (texture)
                SDL_DestroyTexture(texture);
            texture = nullptr;
        }
        for (auto *&texture : towerSprites_)
        {
            if (texture)
                SDL_DestroyTexture(texture);
            texture = nullptr;
        }
        for (auto *&texture : enemySprites_)
        {
            if (texture)
                SDL_DestroyTexture(texture);
            texture = nullptr;
        }
    }
    tileRenderer_ = renderer;
    const char *paths[] = {"assets/tiles/floor_plain.png", "assets/tiles/floor_hazard.png", "assets/tiles/floor_grate.png", "assets/tiles/floor_damaged.png"};
    for (int i = 0; i < 4; ++i)
    {
        floorTiles_[i] = IMG_LoadTexture(renderer, paths[i]);
        if (!floorTiles_[i])
            SDL_Log("VOIDWATCH: failed to load %s: %s", paths[i], SDL_GetError());
    }
    const char *towerPaths[] = {"assets/towers/tower_0.png", "assets/towers/tower_1.png", "assets/towers/tower_2.png", "assets/towers/tower_3.png", "assets/towers/tower_4.png"};
    const char *enemyPaths[] = {"assets/enemies/enemy_0.png", "assets/enemies/enemy_1.png", "assets/enemies/enemy_2.png", "assets/enemies/enemy_3.png", "assets/enemies/enemy_4.png"};
    for (int i = 0; i < 5; ++i)
    {
        towerSprites_[i] = IMG_LoadTexture(renderer, towerPaths[i]);
        enemySprites_[i] = IMG_LoadTexture(renderer, enemyPaths[i]);
        if (!towerSprites_[i])
            SDL_Log("VOIDWATCH: failed to load %s: %s", towerPaths[i], SDL_GetError());
        if (!enemySprites_[i])
            SDL_Log("VOIDWATCH: failed to load %s: %s", enemyPaths[i], SDL_GetError());
    }
#else
    (void)renderer;
#endif
}

void Renderer::drawTiledFloor(SDL_Renderer *renderer, int width, int height)
{
#ifdef VOIDWATCH_HAS_SDL3_IMAGE
    ensureTileTextures(renderer);
    if (floorTiles_[0])
    {
        for (int y = 0, row = 0; y < height; y += 64, ++row)
            for (int x = 0, col = 0; x < width; x += 64, ++col)
            {
                unsigned pick = (unsigned)(col * 17 + row * 31 + (col * row) % 7) % 23;
                int index = pick == 0 ? 1 : (pick == 5 ? 2 : (pick == 11 ? 3 : 0));
                SDL_FRect dst{(float)x, (float)y, 64.0f, 64.0f};
                SDL_RenderTexture(renderer, floorTiles_[index], nullptr, &dst);
            }
        return;
    }
#endif
    SDL_FRect bg{0, 0, (float)width, (float)height};
    SDL_SetRenderDrawColor(renderer, 13, 10, 34, 255);
    SDL_RenderFillRect(renderer, &bg);
    for (int x = 0; x < width; x += 32)
        line(renderer, (float)x, 0, (float)x, (float)height, {44, 29, 83, 120});
    for (int y = 0; y < height; y += 32)
        line(renderer, 0, (float)y, (float)width, (float)y, {44, 29, 83, 120});
}

void Renderer::draw(SDL_Renderer *r, const GameWorld &w, int width, int height, bool showInspector, int inspectorX, int inspectorY)
{
    const int panel = 300, bw = width - panel, bh = height;
    const float sx = bw / 1000.0f, sy = bh / 700.0f;
    const float now = static_cast<float>(SDL_GetTicks()) * 0.001f;
    SDL_SetRenderDrawColor(r, 5, 6, 17, 255);
    SDL_RenderClear(r);
    auto fill = [&](float x, float y, float ww, float hh, SDL_Color c)
    {SDL_FRect q{x,y,ww,hh};setColor(r,c);SDL_RenderFillRect(r,&q); };
    auto rect = [&](float x, float y, float ww, float hh, SDL_Color c)
    {SDL_FRect q{x,y,ww,hh};setColor(r,c);SDL_RenderRect(r,&q); };


    drawTiledFloor(r, bw, bh);


    const SDL_FPoint leftPath[] = {{-.03f, .50f}, {.10f, .50f}, {.10f, .18f}, {.30f, .18f}, {.30f, .80f}, {.48f, .80f}, {.48f, .50f}, {.50f, .50f}};
    const SDL_FPoint rightPath[] = {{1.08f, .50f}, {.90f, .50f}, {.90f, .18f}, {.70f, .18f}, {.70f, .80f}, {.52f, .80f}, {.52f, .50f}, {.50f, .50f}};
    const auto drawRoute = [&](const SDL_FPoint *path, std::size_t count)
    {
        for (std::size_t i = 1; i < count; ++i)
        {
            float x1 = path[i - 1].x * 1000 * sx, y1 = path[i - 1].y * 700 * sy, x2 = path[i].x * 1000 * sx, y2 = path[i].y * 700 * sy;
            float dx = x2 - x1, dy = y2 - y1, len = std::sqrt(dx * dx + dy * dy);
            if (len > 1.0f)
            {
                const float ux = dx / len, uy = dy / len, px = -uy, py = ux;

                line(r, x1, y1, x2, y2, {3, 8, 22, 255});
                line(r, x1 + px * 10, y1 + py * 10, x2 + px * 10, y2 + py * 10, {8, 35, 76, 255});
                line(r, x1 - px * 10, y1 - py * 10, x2 - px * 10, y2 - py * 10, {8, 35, 76, 255});
                line(r, x1 + px * 7, y1 + py * 7, x2 + px * 7, y2 + py * 7, {25, 105, 185, 255});
                line(r, x1 - px * 7, y1 - py * 7, x2 - px * 7, y2 - py * 7, {25, 105, 185, 255});
                line(r, x1, y1, x2, y2, {24, 123, 205, 255});
                line(r, x1, y1, x2, y2, {76, 219, 255, 255});
                line(r, x1, y1, x2, y2, {198, 248, 255, 235});

                for (float d = std::fmod(now * 72.0f, 34.0f); d < len; d += 34.0f)
                {
                    float a = d, b = std::min(d + 15.0f, len);
                    line(r, x1 + ux * a, y1 + uy * a, x1 + ux * b, y1 + uy * b, {255, 255, 255, 255});
                }
            }
        }
    };
    drawRoute(leftPath, sizeof(leftPath) / sizeof(leftPath[0]));
    drawRoute(rightPath, sizeof(rightPath) / sizeof(rightPath[0]));


    for (int side = 0; side < 2; ++side)
    {
        float x = (side == 0 ? 0.06f : 0.94f) * 1000 * sx, y = .50f * 700 * sy;
        float pulse = 0.5f + 0.5f * std::sin(now * 3.4f + side * 1.4f);
        circle(r, x, y, 24 + 5 * pulse, {255, 82, 136, static_cast<Uint8>(35 + 35 * pulse)}, 32);
        circle(r, x, y, 17, {91, 35, 70, 255}, 24);
        circle(r, x, y, 11, {255, 86, 135, 255}, 24);
        circle(r, x, y, 4, {255, 220, 235, 255}, 16);
    }
    float corePulse = 0.5f + 0.5f * std::sin(now * 4.0f);
    circle(r, .50f * 1000 * sx, .50f * 700 * sy, 32 + 6 * corePulse, {67, 204, 255, static_cast<Uint8>(35 + 35 * corePulse)}, 40);
    circle(r, .50f * 1000 * sx, .50f * 700 * sy, 23, {26, 42, 72, 255}, 32);
    circle(r, .50f * 1000 * sx, .50f * 700 * sy, 17, {83, 177, 255, 255}, 32);
    circle(r, .50f * 1000 * sx, .50f * 700 * sy, 9, {206, 243, 255, 255}, 24);
    circle(r, .50f * 1000 * sx, .50f * 700 * sy, 4, {255, 255, 255, 255}, 16);


    w.towers.for_each([&](const Tower &t)
                      {
        float x=t.x*1000*sx,y=t.y*700*sy,range=t.range*(sx+sy)*.5f;
        float pulse=0.5f+0.5f*std::sin(now*3.0f+x*0.01f);
        int spriteIndex = (t.color.r > 220 && t.color.g > 150) ? 3 :
                          (t.color.r > 220) ? 2 :
                          (t.color.g > 150 && t.color.b > 200) ? 0 : 1;
#ifdef VOIDWATCH_HAS_SDL3_IMAGE
        if (towerSprites_[spriteIndex]) {

            SDL_FRect dst{x-35.0f,y-35.0f,100.0f,100.0f}; 
            SDL_RenderTexture(r,towerSprites_[spriteIndex],nullptr,&dst);
        } else
#endif
        {
            circle(r,x,y,22,{69,81,112,255},24);
            circle(r,x,y,13,t.color,24);
            circle(r,x,y,4,{229,246,255,255},16);
        } });

    w.enemies.for_each([&](const Enemy &e)
                       {
        float x=e.x*sx,y=e.y*sy,rad=e.radius*(sx+sy)*.5f;
        if(e.id==w.selectedEnemyId){circle(r,x,y,rad+11,{215,229,239,255},28);circle(r,x,y,rad+7,{105,178,211,255},28);}
#ifdef VOIDWATCH_HAS_SDL3_IMAGE
        int enemyIndex = (e.maxHp >= 160.0f) ? 4 : ((e.maxHp >= 100.0f) ? 2 : (e.id % 4));
        if (enemySprites_[enemyIndex]) {
            float spriteSize = std::max(42.0f, rad * 5.0f);
            SDL_FRect dst{x-spriteSize*0.5f,y-spriteSize*0.5f,spriteSize,spriteSize};
            SDL_RenderTexture(r,enemySprites_[enemyIndex],nullptr,&dst);
        } else
#endif
        {
            circle(r,x,y,rad+2,{65,26,45,255},20);
            circle(r,x,y,rad,{181,49,91,255},20);
            circle(r,x,y,rad*.64f,{255,81,137,255},20);
            circle(r,x,y,rad*.23f,{255,238,246,255},12);
        }
        SDL_FRect hpbg{x-rad,y-rad-8,rad*2,3};
        SDL_FRect hp{hpbg.x,hpbg.y,hpbg.w*(e.hp/e.maxHp),hpbg.h};
        SDL_SetRenderDrawColor(r,35,23,39,255);SDL_RenderFillRect(r,&hpbg);
        SDL_SetRenderDrawColor(r,120,255,180,255);SDL_RenderFillRect(r,&hp); });

    w.projectiles.for_each([&](const Projectile &p)
                           {
        float x=p.x*sx,y=p.y*sy;
        line(r,x-p.vx*13,y-p.vy*13,x,y,{66,175,255,80});
        line(r,x-p.vx*8,y-p.vy*8,x,y,{158,221,255,210});
        circle(r,x,y,5,{87,172,255,65},16);
        circle(r,x,y,2.5f,{228,249,255,255},12); });

    SDL_FRect side{(float)bw, 0, (float)panel, (float)height};
    SDL_SetRenderDrawColor(r, 9, 12, 25, 255);
    SDL_RenderFillRect(r, &side);
    fill((float)bw + 7, 0, 3, (float)height, {57, 116, 164, 255});
    for (int y = 0; y < height; y += 64)
        line(r, (float)bw + 12, (float)y, (float)width, (float)y, {45, 63, 91, 80});
    text(r, bw + 20, 24, "D E A D Z O N E", {225, 239, 255, 255});
    text(r, bw + 20, 48, "AUTONOMOUS DEFENSE SIM", {111, 177, 211, 255});
    line(r, bw + 18, 72, width - 18, 72, {65, 112, 154, 255});

    line(r, bw + 18, 238, width - 18, 238, {65, 112, 154, 255});
    text(r, bw + 20, 258, "SIMULATION CONTROLS", {225, 239, 255, 255});
    line(r, bw + 18, 362, width - 18, 362, {65, 112, 154, 255});
    text(r, bw + 20, 382, "DEFENSE NODES", {225, 239, 255, 255});
    const char *names[] = {"01  balanced", "02  heavy", "03  rapid", "04  support"};
    for (int i = 0; i < 4; ++i)
    {
        SDL_Color c = i == 0 ? SDL_Color{115, 205, 255, 255} : i == 1 ? SDL_Color{170, 190, 210, 255}
                                                           : i == 2   ? SDL_Color{255, 174, 83, 255}
                                                           : i == 3   ? SDL_Color{104, 225, 206, 255}
                                                                      : SDL_Color{205, 218, 230, 255};
        circle(r, bw + 28, 405 + i * 25, 4, c, 12);
        text(r, bw + 42, 401 + i * 25, names[i], {196, 211, 224, 255});
    }
    line(r, bw + 18, 540, width - 18, 540, {65, 112, 154, 255});
    text(r, bw + 20, 560, "DATA STRUCTURES", {225, 239, 255, 255});
    text(r, bw + 20, 588, "Enemy / Projectile: LinkedList", {153, 179, 204, 255});
    text(r, bw + 20, 612, "Wave scheduler: Queue", {153, 179, 204, 255});
   
    if (showInspector)
    {

        constexpr float iw = 430.0f, ih = 390.0f;
        const float ox = (float)inspectorX, oy = (float)inspectorY;
        SDL_FRect shadow{ox + 5, oy + 6, iw, ih};
        SDL_SetRenderDrawColor(r, 0, 0, 0, 105);
        SDL_RenderFillRect(r, &shadow);
        SDL_FRect box{ox, oy, iw, ih};
        SDL_SetRenderDrawColor(r, 18, 10, 39, 248);
        SDL_RenderFillRect(r, &box);
        SDL_SetRenderDrawColor(r, 134, 81, 220, 255);
        SDL_RenderRect(r, &box);

        SDL_FRect titleBar{ox + 1, oy + 1, iw - 2, 35};
        SDL_SetRenderDrawColor(r, 48, 27, 79, 255);
        SDL_RenderFillRect(r, &titleBar);
        text(r, ox + 12, oy + 12, "ALGORITHM INSPECTOR  /  DRAG TO MOVE", {224, 235, 243, 255});
        line(r, ox + 12, oy + 43, ox + iw - 12, oy + 43, {88, 117, 139, 255});
        char buf[160];
        std::snprintf(buf, sizeof(buf), "Enemy list: %d nodes | inserts %llu | deletes %llu", w.enemyCount(), w.enemyInsertions, w.enemyDeletions);
        text(r, ox + 12, oy + 54, buf, {174, 240, 213, 255});
        // std::snprintf(buf, sizeof(buf), "Update visits: %llu", w.enemySearches, w.enemyUpdates);
        // text(r, ox + 12, oy + 74, buf, {174, 240, 213, 255});
        // std::snprintf(buf, sizeof(buf), "Projectile list: %d | +%llu / -%llu", w.projectileCount(), w.projectileInsertions, w.projectileDeletions);
        // text(r, ox + 12, oy + 94, buf, {175, 203, 221, 255});
        // std::snprintf(buf, sizeof(buf), "Target checks: %llu | collision checks: %llu", w.targetChecks, w.collisionChecks);
        // text(r, ox + 12, oy + 114, buf, {175, 203, 221, 255});
        line(r, ox + 12, oy + 90, ox + iw - 12, oy + 90, {88, 117, 139, 255});
        text(r, ox + 12, oy + 108, "ENEMY LINKED LIST  (click an enemy to inspect)", {205, 222, 233, 255});
        int row = 0;
        w.enemies.for_each([&](const Enemy &e)
                           {if(row>=8)return;float y=oy+124+row*24.0f;SDL_FRect node{ox+12,y,100.0f,19.0f};SDL_SetRenderDrawColor(r,e.id==w.selectedEnemyId?90:39,e.id==w.selectedEnemyId?45:25,e.id==w.selectedEnemyId?130:68,255);SDL_RenderFillRect(r,&node);std::snprintf(buf,sizeof(buf),"[ #%03d ]",e.id);text(r,ox+18,y+5,buf,{226,235,242,255});if(row<8)text(r,ox+119,y+5,"->",{120,184,216,255});++row; });
        if (row == 0)
            text(r, ox + 16, oy + 134, "(list is empty)", {143, 166, 184, 255});
        else if (w.enemyCount() > 8)
            text(r, ox + 264, oy + 175, "...more nodes", {143, 166, 184, 255});
        const Enemy *selected = w.selectedEnemy();
        if (selected)
        {
            std::snprintf(buf, sizeof(buf), "SELECTED #%03d  HP %.0f / %.0f", selected->id, selected->hp, selected->maxHp);
            text(r, ox + 12, oy + 320, buf, {255, 194, 112, 255});
        }
        else
            text(r, ox + 12, oy + 320, "SELECTED: none  |  click an enemy", {143, 166, 184, 255});
        std::snprintf(buf, sizeof(buf), "Wave queue pending: %zu | route graph vertices: %zu", w.wavePlan.size(), w.routeGraph.vertex_count());
        text(r, ox + 12, oy + 344, buf, {174, 240, 213, 255});
        text(r, ox + 12, oy + 368, "I: hide inspector  |  drag this title bar", {143, 166, 184, 255});
    }
    if (w.paused && !w.gameOver)
    {
        SDL_FRect veil{0, 0, (float)bw, (float)bh};
        SDL_SetRenderDrawColor(r, 7, 4, 18, 130);
       // SDL_RenderFillRect(r, &veil);
        text(r, bw * .5f - 42, bh * .5f, "PAUSED", {226, 50, 50, 255}, 60);
    }
    if (w.gameOver)
    {
        SDL_FRect veil{0, 0, (float)bw, (float)bh};
        SDL_SetRenderDrawColor(r, 7, 4, 18, 190);
        SDL_RenderFillRect(r, &veil);
        text(r, bw * .5f - 55, bh * .5f - 12, "CORE BREACHED", {255, 105, 140, 255}, 50);
        text(r, bw * .5f - 76, bh * .5f + 24, "Press R to restart", {214, 228, 239, 255}, 30);
    }
}
