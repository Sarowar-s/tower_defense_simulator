#pragma once
#include "../structures/LinkedList.hpp"
#include "../structures/Queue.hpp"
#include "../structures/DynamicArray.hpp"
#include "../structures/Route.hpp"
#include "../entities/Entities.hpp"

class GameWorld {
public:
    LinkedList<Enemy> enemies;
    LinkedList<Projectile> projectiles;
    DynamicArray<Tower> towers;
    Queue<int> wavePlan;
    RoutePoint routeGraph;
    int wave=0, score=0, lives=200, spawnedThisWave=0, waveSize=0;
    int selectedEnemyId=-1;
    int nextEnemyId=1;
    unsigned long long enemyInsertions=0, enemyDeletions=0, enemySearches=0, enemyUpdates=0;
    unsigned long long projectileInsertions=0, projectileDeletions=0, collisionChecks=0, targetChecks=0;
    bool paused=false, gameOver=false;
    float spawnTimer=0, waveBreak=2.5f, elapsed=0;
    GameWorld();
    void update(float dt, int battlefieldWidth, int battlefieldHeight);
    void reset();
    int enemyCount() const;
    int projectileCount() const;
    bool selectEnemyAt(float worldX, float worldY, float radius=30.0f);
    const Enemy* selectedEnemy() const;
private:
    DynamicArray<SDL_FPoint> leftPath_;
    DynamicArray<SDL_FPoint> rightPath_;
    void spawnEnemy();
    void startNextWave();
    void updateEnemies(float dt);
    void updateTowers(float dt);
    void updateProjectiles(float dt);
};
