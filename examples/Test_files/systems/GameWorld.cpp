#include "GameWorld.hpp"
#include <cmath>

namespace { constexpr float PI=3.14159265358979323846f; }
GameWorld::GameWorld(){

    const SDL_FPoint leftRoute[] = {
        {-0.03f,0.50f}, {0.10f,0.50f}, {0.10f,0.18f}, {0.30f,0.18f},
        {0.30f,0.80f}, {0.48f,0.80f}, {0.48f,0.50f}, {0.50f,0.50f}
    };
    const SDL_FPoint rightRoute[] = {
        {1.03f,0.50f}, {0.90f,0.50f}, {0.90f,0.18f}, {0.70f,0.18f},
        {0.70f,0.80f}, {0.52f,0.80f}, {0.52f,0.50f}, {0.50f,0.50f}
    };
    for (const SDL_FPoint& p : leftRoute) leftPath_.push_back(p);
    for (const SDL_FPoint& p : rightRoute) rightPath_.push_back(p);

    for (int i=0; i<16; ++i) routeGraph.add_vertex();
    for (std::size_t i=0; i+1<8; ++i) {
        routeGraph.add_edge(i, i+1);
        routeGraph.add_edge(i+8, i+9);
    }

    Tower a; a.x=.26f;a.y=.40f;a.fireRate=.40f;a.damage=10;a.color={179,100,255,255};towers.push_back(a);
    Tower b; b.x=.34f;b.y=.84f;b.range=170;b.fireRate=.42f;b.damage=23;b.color={92,196,255,255};towers.push_back(b);
    Tower c; c.x=.56f;c.y=.48f;c.range=145;c.fireRate=.22f;c.damage=12;c.color={255,111,214,255};towers.push_back(c);
    Tower d; d.x=.80f;d.y=.26f;d.range=170;d.fireRate=.46f;d.damage=10;d.color={255,190,90,255};towers.push_back(d);
    for(int n: {24,28,32,36,40,44,48,52})wavePlan.enqueue(n);
}
void GameWorld::reset(){*this=GameWorld();}
int GameWorld::enemyCount()const{int n=0;enemies.for_each([&](const Enemy&){++n;});return n;}
int GameWorld::projectileCount()const{int n=0;projectiles.for_each([&](const Projectile&){++n;});return n;}
bool GameWorld::selectEnemyAt(float x,float y,float radius){
    const float r2=radius*radius; float best=r2; int found=-1;
    enemies.for_each([&](const Enemy&e){++enemySearches;float dx=e.x-x,dy=e.y-y,d=dx*dx+dy*dy;if(d<=best){best=d;found=e.id;}});
    selectedEnemyId=found; return found!=-1;
}
const Enemy* GameWorld::selectedEnemy()const{
    const Enemy* found=nullptr;enemies.for_each([&](const Enemy&e){if(e.id==selectedEnemyId)found=&e;});return found;
}
void GameWorld::startNextWave(){
    int count=0;if(!wavePlan.dequeue(&count)){count=30+(wave-7)*5;}
    ++wave;waveSize=count;spawnedThisWave=0;spawnTimer=0.45f;waveBreak=2.5f;
}
void GameWorld::spawnEnemy(){
    Enemy e;
    e.id=nextEnemyId++;
    e.routeSide = spawnedThisWave % 2; 
    const SDL_FPoint& entrance = e.routeSide == 0 ? leftPath_[0] : rightPath_[0];
    e.x = entrance.x * 1000.0f;
    e.y = entrance.y * 700.0f;
    e.hp=e.maxHp=60.0f+wave*10.0f;
    e.speed=86.0f+wave*3.6f;
    e.radius=8.0f+(wave%4);
    e.waypoint=1;
    enemies.push_back(e);++enemyInsertions;++spawnedThisWave;
}
void GameWorld::update(float dt,int bw,int bh){
    if(paused||gameOver) return;
    if(dt>.1f) dt=.1f;
    elapsed+=dt;
    if(spawnedThisWave>=waveSize&&enemyCount()==0){waveBreak-=dt;if(waveBreak<=0)startNextWave();}
    else if(wave==0)startNextWave();
    if(spawnedThisWave<waveSize){spawnTimer-=dt;if(spawnTimer<=0){spawnEnemy();spawnTimer=.42f+static_cast<float>((spawnedThisWave*7+wave*3)%5)*.07f;}}
    updateEnemies(dt);updateTowers(dt);updateProjectiles(dt);
    (void)bw;(void)bh;
}
void GameWorld::updateEnemies(float dt){
    enemies.for_each([&](Enemy& e){++enemyUpdates;if(!e.alive)return;
        const DynamicArray<SDL_FPoint>& route = e.routeSide == 0 ? leftPath_ : rightPath_;
        if(e.waypoint>=static_cast<int>(route.size())){e.alive=false;--lives;if(lives<=0)gameOver=true;return;}
        const SDL_FPoint target=route[static_cast<std::size_t>(e.waypoint)];
        const float dx=target.x*1000.0f-e.x,dy=target.y*700.0f-e.y;const float dist=std::sqrt(dx*dx+dy*dy);
        if(dist<e.speed*dt+3){e.x=target.x*1000.0f;e.y=target.y*700.0f;++e.waypoint;}
        else if(dist>0){e.x+=dx/dist*e.speed*dt;e.y+=dy/dist*e.speed*dt;}
    });
    const auto removed=enemies.erase_if([](const Enemy&e){return !e.alive;});enemyDeletions+=removed;if(selectedEnemyId!=-1&&!selectedEnemy())selectedEnemyId=-1;
}
void GameWorld::updateTowers(float dt){
    towers.for_each([&](Tower& t){t.cooldown-=dt*2.5f;if(t.cooldown>0)return;Enemy* target=nullptr;float best=t.range*t.range;
        enemies.for_each([&](Enemy& e){++targetChecks;if(!e.alive)return;float dx=e.x-t.x*1000.0f,dy=e.y-t.y*700.0f;float d=dx*dx+dy*dy;if(d<best){best=d;target=&e;}});
        if(target){float dx=target->x-t.x*1000.0f,dy=target->y-t.y*700.0f;float len=std::sqrt(dx*dx+dy*dy);if(len>0){Projectile p;p.x=t.x*1000.0f;p.y=t.y*700.0f;p.vx=dx/len;p.vy=dy/len;p.damage=t.damage;p.speed=360;projectiles.push_back(p);++projectileInsertions;t.cooldown=t.fireRate;}}
    });
}
void GameWorld::updateProjectiles(float dt){
    projectiles.for_each([&](Projectile& p){if(!p.alive)return;p.x+=p.vx*p.speed*dt;p.y+=p.vy*p.speed*dt;
        enemies.for_each([&](Enemy& e){++collisionChecks;if(!p.alive||!e.alive)return;float dx=e.x-p.x,dy=e.y-p.y;float r=e.radius+5;if(dx*dx+dy*dy<r*r){e.hp-=p.damage;p.alive=false;if(e.hp<=0){e.alive=false;score+=10+wave;} }});
    });
    projectileDeletions+=projectiles.erase_if([](const Projectile&p){return !p.alive||p.x<0||p.x>1200||p.y<0||p.y>900;});
    enemyDeletions+=enemies.erase_if([](const Enemy&e){return !e.alive;});
    if(selectedEnemyId!=-1&&!selectedEnemy())selectedEnemyId=-1;
}
