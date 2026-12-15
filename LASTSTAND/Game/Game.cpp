#include "stdafx.h"
#include "Game.h"
#include "BackGround.h"
#include "Player.h"
#include "GameCamera.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "Enemy3.h"
#include "Boss.h"
#include "Bullet.h"
#include "EnemyBullet.h"
#include "EnemyBulletPool.h"
#include "Aim.h"
#include "HealItem.h"
#include "Title.h"
#include "GameClear.h"
#include "GameOver.h"
#include "sound/SoundEngine.h"
#include "SoundId.h"
#include "EffectId.h"

namespace
{
    // ボスを倒してから、クリア画面を出すまでの待ち時間（秒）。爆発を見せるための時間
    constexpr float CLEAR_DELAY = 2.0f;
    float g_clearDelayTimer = 0.0f;

    // 空の大きさ（カメラの描ける距離より小さくする。1000で表示できた）
    constexpr float SKY_SCALE = 1000.0f;

    // 空の明るさ（1.0が元の明るさ。小さくすると暗くなる）
    constexpr float SKY_LUMINANCE = 0.5f;

    // 太陽（ディレクションライト）の向きと強さ
    // 向きは「光が進む方向」。まぶしい向きがあるときは、LIGHT_COLOR を下げるか、向きを変える
    constexpr float LIGHT_DIR_X = 1.0f;
    constexpr float LIGHT_DIR_Y = -1.0f;
    constexpr float LIGHT_DIR_Z = -1.0f;
    constexpr float LIGHT_COLOR = 2.0f;     // 太陽の強さ（小さいほど暗い）
    constexpr float AMBIENT_LIGHT = 0.6f;   // 環境光（影の部分の明るさ）

    // プレイヤーのX座標がこの値以上になったら、最後のエリアに入ったとみなす
    constexpr float BOSS_AREA_ENTER_X = 12500.0f;
}

Game::Game()
{
}

Game::~Game()
{
    // プレイヤー弾を削除
    std::vector<Bullet*> bullets = FindGOs<Bullet>("bullet");

    for (Bullet* bullet : bullets)
    {
        DeleteGO(bullet);
    }

    // 敵弾を削除
    std::vector<EnemyBullet*> enemyBullets =
        FindGOs<EnemyBullet>("enemyBullet");

    for (EnemyBullet* bullet : enemyBullets)
    {
        DeleteGO(bullet);
    }

    // 落ちている回復アイテムを削除（残るとプレイヤーが消えた後に参照してしまう）
    std::vector<HealItem*> healItems = FindGOs<HealItem>("healItem");

    for (HealItem* item : healItems)
    {
        DeleteGO(item);
    }

    // 敵弾プールを削除
    EnemyBulletPool* enemyBulletPool =
        FindGO<EnemyBulletPool>("enemyBulletPool");

    DeleteGO(enemyBulletPool);

    // 敵を削除
    Enemy* enemy = FindGO<Enemy>("enemy");
    DeleteGO(enemy);

    Enemy2* enemy2 = FindGO<Enemy2>("enemy2");
    DeleteGO(enemy2);

    Enemy3* enemy3 = FindGO<Enemy3>("enemy3");
    DeleteGO(enemy3);

    Boss* boss = FindGO<Boss>("boss");
    DeleteGO(boss);

    // プレイヤーを削除
    DeleteGO(m_player);

    // カメラを削除
    DeleteGO(m_gameCamera);

    // 背景を削除
    DeleteGO(m_bg);

    // 空を削除
    DeleteGO(m_skyCube);

    // ゲームオーバー画面を削除
    DeleteGO(m_gameOver);

    // ゲームクリア画面を削除
    DeleteGO(m_gameClear);
}

bool Game::Start()
{
    // スコア初期化
    m_score = 0;

    // スコア表示位置
    m_scoreFontRender.SetPosition(
        Vector3(500.0f, 480.0f, 0.0f)
    );

    m_scoreFontRender.SetText(L"SCORE : 000000");

    // スコア背景
    m_scoreBackRender.Init(
        "Assets/sprite/white.dds",
        330.0f,
        55.0f
    );

    m_scoreBackRender.SetPivot(Vector2(0.0f, 0.5f));

    m_scoreBackRender.SetPosition(
        Vector3(500.0f, 470.0f, 0.0f)
    );

    // 背景を半透明の黒にする
    m_scoreBackRender.SetMulColor(
        Vector4(0.0f, 0.0f, 0.0f, 0.7f)
    );

    // 命中SEを読み込む
    g_soundEngine->ResistWaveFileBank(
        3, "Assets/sound/hit.wav");

    // 敵の発射SEを読み込む
    g_soundEngine->ResistWaveFileBank(
        4, "Assets/sound/enemy_shoot.wav");

    // プレイヤー被弾SEを読み込む
    g_soundEngine->ResistWaveFileBank(
        5, "Assets/sound/damage.wav");

    // 敵撃破SEを読み込む
    g_soundEngine->ResistWaveFileBank(
        6, "Assets/sound/enemy_dead.wav");

    // 追加した効果音を読み込む
    RegisterNewSE();

    NewGO<Aim>(0, "aim");

    // プレイヤー生成
    m_player = NewGO<Player>(0, "player");
    m_player->SetName("player");

    // 背景生成
    m_bg = NewGO<BackGround>(0, "backGround");

    // 空を生成（種類・大きさ・明るさはここで調整）
    m_skyCube = NewGO<SkyCube>(0, "skyCube");
    m_skyCube->SetType(enSkyCubeType_Wild);
    m_skyCube->SetScale(SKY_SCALE);
    m_skyCube->SetLuminance(SKY_LUMINANCE);

    // ライトを設定する
    Vector3 lightDirection(LIGHT_DIR_X, LIGHT_DIR_Y, LIGHT_DIR_Z);
    lightDirection.Normalize();
    g_renderingEngine->SetDirectionLight(
        0, lightDirection, Vector3(LIGHT_COLOR, LIGHT_COLOR, LIGHT_COLOR));
    g_renderingEngine->SetAmbient(Vector3(AMBIENT_LIGHT, AMBIENT_LIGHT, AMBIENT_LIGHT));

    // カメラ生成
    m_gameCamera = NewGO<GameCamera>(0, "gameCamera");

    // 敵弾プール生成
    NewGO<EnemyBulletPool>(0, "enemyBulletPool");

    // 1体目の敵生成
    m_enemy = NewGO<Enemy>(0, "enemy");

    return true;
}

void Game::Update()
{
    // エフェクトの読み込み（エンジンの準備ができてから）
    UpdateEffectRegistration();

    // 空は常にカメラの位置に置いて、近づけないようにする
    if (m_skyCube != nullptr)
    {
        m_skyCube->SetPosition(g_camera3D->GetPosition());
    }

    // GAME OVER画面でAボタンが押されたか確認
    if (m_gameOver != nullptr && m_gameOver->IsRetry())
    {
        // タイトル画面を生成
        NewGO<Title>(0, "title");

        // Gameを削除
        DeleteGO(this);
        return;
    }

    // GAME CLEAR画面でAボタンが押されたか確認
    if (m_gameClear != nullptr && m_gameClear->IsRetry())
    {
        // タイトル画面を生成
        NewGO<Title>(0, "title");

        // Gameを削除
        DeleteGO(this);
        return;
    }

    // ゲームオーバー後は停止
    if (m_gameOver != nullptr)
    {
        return;
    }

    // ゲームクリア後は停止
    if (m_gameClear != nullptr)
    {
        return;
    }

    // プレイヤーが死んで、死亡アニメーションが終わったらゲームオーバー画面を出す
    if (m_player->IsDeathFinished())
    {
        m_gameCamera->SetCameraActive(false);
        ShowCursor(TRUE);

        // ゲームオーバー画面を生成
        m_gameOver = NewGO<GameOver>(0, "gameOver");

        // 最終スコア
        m_gameOver->SetScore(m_score);

        return;
    }

    // Enemy1が削除されたか確認
    if (m_enemy != nullptr)
    {
        if (FindGO<Enemy>("enemy") == nullptr)
        {
            m_score += 100;
            m_enemy = nullptr;
        }
    }

    // Enemy1が倒されたらEnemy2を生成
    if (m_enemy == nullptr && !m_isEnemy2Spawned)
    {
        OutputDebugStringA("Enemy2 Spawn Start\n");

        m_enemy2 = NewGO<Enemy2>(0, "enemy2");
        m_isEnemy2Spawned = true;

        OutputDebugStringA("Enemy2 Spawn End\n");
    }

    // Enemy2が削除されたか確認
    if (m_isEnemy2Spawned && m_enemy2 != nullptr)
    {
        if (FindGO<Enemy2>("enemy2") == nullptr)
        {
            m_score += 200;
            m_enemy2 = nullptr;
        }
    }

    // Enemy2が倒されたらEnemy3を生成
    if (m_enemy2 == nullptr &&
        m_isEnemy2Spawned &&
        !m_isEnemy3Spawned)
    {
        OutputDebugStringA("Enemy3 Spawn Start\n");

        m_enemy3 = NewGO<Enemy3>(0, "enemy3");
        m_isEnemy3Spawned = true;

        OutputDebugStringA("Enemy3 Spawn End\n");
    }

    // Enemy3が削除されたか確認
    if (m_isEnemy3Spawned && m_enemy3 != nullptr)
    {
        if (FindGO<Enemy3>("enemy3") == nullptr)
        {
            m_score += 300;
            m_enemy3 = nullptr;
        }
    }

    // プレイヤーが最後のエリアに入ったらBossを出現させる
    if (!m_isBossSpawned &&
        m_player->position.x >= BOSS_AREA_ENTER_X)
    {
        OutputDebugStringA("Boss Spawn Start\n");

        m_boss = NewGO<Boss>(0, "boss");
        m_isBossSpawned = true;
        g_clearDelayTimer = 0.0f;

        OutputDebugStringA("Boss Spawn End\n");
    }

    // Bossが倒されたか確認
    if (m_isBossSpawned && m_boss != nullptr)
    {
        if (FindGO<Boss>("boss") == nullptr)
        {
            m_score += 1000;
            m_boss = nullptr;
        }
    }

    // Bossを倒したら、爆発を見せてからゲームクリア
    if (m_isBossSpawned && m_boss == nullptr)
    {
        g_clearDelayTimer += 1.0f / 60.0f;
    }
    if (m_isBossSpawned && m_boss == nullptr && g_clearDelayTimer >= CLEAR_DELAY)
    {
        m_gameCamera->SetCameraActive(false);
        ShowCursor(TRUE);

        // ゲームクリア画面を生成
        m_gameClear = NewGO<GameClear>(0, "gameClear");
        m_player->SetGameClear();

        m_gameClear->SetScore(m_score);

        return;
    }

    // スコア背景を更新
    m_scoreBackRender.Update();

    // スコア表示を更新
    wchar_t scoreText[64];

    swprintf_s(
        scoreText,
        64,
        L"SCORE : %06d",
        m_score
    );

    m_scoreFontRender.SetText(scoreText);
}

void Game::Render(RenderContext& rc)
{
    // スコア背景
    m_scoreBackRender.Draw(rc);

    // スコア
    m_scoreFontRender.Draw(rc);
}