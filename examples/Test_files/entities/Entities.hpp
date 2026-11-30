#pragma once
#include <SDL3/SDL.h>

struct Enemy {
    int id=0;
    float x=0, y=0, hp=40, maxHp=40, speed=48;
    int waypoint=0;
    int routeSide=0; 
    float radius=9;
    bool alive=true;
};
struct Tower {
    float x=0, y=0, range=155, cooldown=0, fireRate=0.52f, damage=15;
    float radius=15;
    SDL_Color color{180,100,255,255};
};
struct Projectile {
    float x=0, y=0, vx=0, vy=0, speed=360, damage=15;
    bool alive=true;
};
