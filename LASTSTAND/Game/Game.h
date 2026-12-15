#pragma once

#include "Level3DRender/LevelRender.h"
#include "nature/SkyCube.h"

class Player;
class BackGround;
class GameCamera;
class Enemy;
class Enemy2;
class Enemy3;
class Boss;
class GameClear;
class GameOver;

class Game : public IGameObject
{
public:
    Game();
    ~Game();

    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    GameOver* m_gameOver = nullptr;
    GameClear* m_gameClear = nullptr;

    Player* m_player = nullptr;
    BackGround* m_bg = nullptr;
    SkyCube* m_skyCube = nullptr;  
    GameCamera* m_gameCamera = nullptr;

    Enemy* m_enemy = nullptr;
    Enemy2* m_enemy2 = nullptr;
    Enemy3* m_enemy3 = nullptr;
    Boss* m_boss = nullptr;

    bool m_isEnemy2Spawned = false;
    bool m_isEnemy3Spawned = false;
    bool m_isBossSpawned = false;

    int m_score = 0;
    FontRender m_scoreFontRender;
    SpriteRender m_scoreBackRender;

    ModelRender m_modelRender;
    Vector3 m_pos;
};