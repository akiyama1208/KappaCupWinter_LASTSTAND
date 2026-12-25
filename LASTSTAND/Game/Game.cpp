#include "stdafx.h"
#include "SceneSound.h"
#include "HudLayout.h"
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
#include "TimeLimit.h"
#include "ScoreResult.h"
#include "PlayerArea.h"
#include "AmmoHud.h"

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

    // 画面の上の表示（文字の画像）。ゲームの開始で作り、終わりで消す
    SpriteRender* g_playerLabel = nullptr;
    SpriteRender* g_scoreLabel = nullptr;

    // プレイヤーのX座標がこの値以上になったら、最後のエリアに入ったとみなす
    constexpr float BOSS_AREA_ENTER_X = PlayerArea::BOSS_AREA_ENTER_X;

    // 敵の出現順。1体倒すと、次の敵が出る。増やしたいときはここに足す
    enum EnWaveType
    {
        enWave_Enemy1,
        enWave_Enemy2,
        enWave_Enemy3,
    };

    struct Wave
    {
        EnWaveType type;
        float      x;     // 出現するX座標
        float      back;  // 出現した位置から、プレイヤーが後ろへ下がれる距離（障害物を使わせたい範囲に合わせる）
    };

    const Wave WAVES[] =
    {
        { enWave_Enemy1,  3000.0f, 2000.0f },
        { enWave_Enemy1,  4500.0f, 2000.0f },
        { enWave_Enemy2,  6000.0f, 1800.0f },
        { enWave_Enemy1,  7500.0f, 2000.0f },
        { enWave_Enemy2,  8500.0f, 1800.0f },
        { enWave_Enemy3, 10000.0f, 1500.0f },
    };
    constexpr int WAVE_COUNT = sizeof(WAVES) / sizeof(WAVES[0]);

    // 倒したときの点数（敵1, 敵2, 敵3）
    constexpr int WAVE_SCORE[] = { 1000, 2000, 3000 };

    // クリア時の時間ボーナス：残り1秒ごとの点数
    constexpr int TIME_BONUS_PER_SECOND = 100;
    constexpr int BOSS_SCORE = 10000;

    // スコア画面に出す内訳
    int g_killScore = 0;      // 敵を倒した点
    int g_bossScore = 0;      // ボスを倒した点
    int g_timeBonus = 0;      // 時間ボーナス
    int g_remainSecond = 0;   // クリア時の残り時間（秒）
    int g_clearSecond = 0;    // クリアにかかった時間（秒）
    bool g_isTimeFrozen = false;   // ボスを倒した瞬間に、時間を止めて記録したか

    int  g_waveIndex = 0;        // 今の（次の）敵の番号
    bool g_isWaveActive = false; // 敵が出ているか
}

namespace
{
    // ボス戦に入るときに重くならないよう、ボスのモデルとアニメーションを先に読み込んでおく
    constexpr int   PRELOAD_CLIP_COUNT = 8;
    constexpr float BOSS_PRELOAD_DISTANCE = 2500.0f;   // ボスエリアの手前、何ユニットで読み込みを始めるか

    struct BossPreload
    {
        AnimationClip clips[PRELOAD_CLIP_COUNT];
        ModelRender model;
    };
    BossPreload* g_bossPreload = nullptr;

    void StartBossPreload()
    {
        if (g_bossPreload != nullptr)
        {
            return;
        }
        g_bossPreload = new BossPreload();
        const char* files[PRELOAD_CLIP_COUNT] = {
            "boss_idle", "boss_walk", "boss_walk_back", "boss_attack",
            "boss_barrage", "boss_slam", "boss_hit", "boss_death_inplace"
        };
        for (int i = 0; i < PRELOAD_CLIP_COUNT; i++)
        {
            const std::string path = std::string("Assets/animData/") + files[i] + ".tka";
            g_bossPreload->clips[i].Load(path.c_str());
        }
        g_bossPreload->model.Init("Assets/modelData/boss/BossMech.tkm",
            g_bossPreload->clips, PRELOAD_CLIP_COUNT, enModelUpAxisY);
        g_bossPreload->model.SetPosition(Vector3(0.0f, -10000.0f, 0.0f));
        g_bossPreload->model.Update();
    }

    void EndBossPreload()
    {
        delete g_bossPreload;
        g_bossPreload = nullptr;
    }
}

Game::Game()
{
}

Game::~Game()
{
    EndBossPreload();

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

    // 制限時間を削除
    DeleteGO(FindGO<TimeLimit>("timeLimit"));
    DeleteGO(FindGO<AmmoHud>("ammoHud"));

    // スコア画面を削除
    DeleteGO(FindGO<ScoreResult>("scoreResult"));

    // ゲームクリア画面を削除
    DeleteGO(m_gameClear);

    PlayerArea::Unlock();

    delete g_playerLabel;
    g_playerLabel = nullptr;
    delete g_scoreLabel;
    g_scoreLabel = nullptr;
}

bool Game::Start()
{
    PlayerArea::Unlock();

    // ゲーム中のBGM（タイトルなどのBGMは、ここで止まる）
    SceneSound::PlayBgm(SceneSound::enSound_GameBgm);

    // スコア初期化
    m_score = 0;

    // スコアの板（結果画面と同じ板）
    const float plateScale = HudLayout::SCORE_PLATE_WIDTH / 1600.0f;
    const float plateLeft = HudLayout::SCORE_PLATE_X - HudLayout::SCORE_PLATE_WIDTH * 0.5f;
    m_scoreBackRender.Init("Assets/sprite/result_plate.dds", 1600.0f, 152.0f);
    m_scoreBackRender.SetPosition(Vector3(HudLayout::SCORE_PLATE_X, HudLayout::SCORE_PLATE_Y, 0.0f));
    m_scoreBackRender.SetScale(Vector3(plateScale, plateScale, 1.0f));
    m_scoreBackRender.Update();

    // 「スコア」の文字（画像）
    delete g_scoreLabel;
    g_scoreLabel = new SpriteRender();
    g_scoreLabel->Init("Assets/sprite/label_score.dds", 188.0f, 68.0f);
    g_scoreLabel->SetPivot(Vector2(0.0f, 0.5f));
    g_scoreLabel->SetPosition(Vector3(plateLeft + HudLayout::SCORE_LABEL_OFFSET_X, HudLayout::SCORE_PLATE_Y, 0.0f));
    g_scoreLabel->SetScale(Vector3(HudLayout::SCORE_LABEL_SCALE, HudLayout::SCORE_LABEL_SCALE, 1.0f));
    g_scoreLabel->Update();

    // スコアの数字（金色。FontRenderの位置は文字の上なので、板の中心より少し上に置く）
    m_scoreFontRender.SetPosition(
        Vector3(plateLeft + HudLayout::SCORE_VALUE_OFFSET_X, HudLayout::SCORE_PLATE_Y + HudLayout::FONT_CENTER_DROP, 0.0f)
    );
    m_scoreFontRender.SetColor(Vector4(1.0f, 0.88f, 0.3f, 1.0f));
    m_scoreFontRender.SetText(L"00000");

    // プレイヤーのHPの文字（画像）
    delete g_playerLabel;
    g_playerLabel = new SpriteRender();
    g_playerLabel->Init("Assets/sprite/hud_player.dds", 284.0f, HudLayout::HP_LABEL_HEIGHT);
    g_playerLabel->SetPivot(Vector2(0.0f, 0.5f));
    g_playerLabel->SetPosition(Vector3(HudLayout::PLAYER_LABEL_X, HudLayout::PLAYER_LABEL_Y, 0.0f));
    g_playerLabel->Update();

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

    // 制限時間を生成
    NewGO<TimeLimit>(0, "timeLimit");
    NewGO<AmmoHud>(0, "ammoHud");

    // 敵は、Updateで順番に出す
    g_waveIndex = 0;
    g_isWaveActive = false;
    g_killScore = 0;
    g_bossScore = 0;
    g_timeBonus = 0;
    g_remainSecond = 0;
    g_clearSecond = 0;
    g_isTimeFrozen = false;

    // ボス戦のBGMと爆発音は大きいので、ボスエリアに入るときに重くならないよう、ここで先に読み込む
    SceneSound::Register(SceneSound::enSound_BossBgm);
    SceneSound::Register(SceneSound::enSound_BossExplosion);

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

    // GAME CLEAR画面でAボタンが押されたら、スコア画面を出す
    if (m_gameClear != nullptr && m_gameClear->IsRetry())
    {
        ScoreResult* result = FindGO<ScoreResult>("scoreResult");

        if (result == nullptr)
        {
            result = NewGO<ScoreResult>(10, "scoreResult");

            // 項目は、出したい順に足す。点が増える要素が増えたら、ここに足す
            result->AddItem(enScoreItem_Enemy, g_killScore);
            result->AddItem(enScoreItem_Boss, g_bossScore);

            result->AddItem(enScoreItem_TimeBonus, g_timeBonus);

            // 項目に入っていない点があれば、その他として出す
            const int others = m_score - g_killScore - g_bossScore - g_timeBonus;
            if (others != 0)
            {
                result->AddItem(enScoreItem_Other, others);
            }

            result->SetTotal(m_score);
            result->SetClearTime(g_clearSecond);
        }
        else if (result->IsFinished())
        {
            // タイトル画面を生成
            NewGO<Title>(0, "title");

            // Gameを削除
            DeleteGO(this);
        }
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

        // 時間を止める
        TimeLimit* deathTimeLimit = FindGO<TimeLimit>("timeLimit");
        if (deathTimeLimit != nullptr)
        {
            deathTimeLimit->Stop();
        }

        // ゲームオーバー画面を生成
        m_gameOver = NewGO<GameOver>(0, "gameOver");

        // 最終スコア
        m_gameOver->SetScore(m_score);

        return;
    }

    // 時間切れでゲームオーバー（そこまでのスコアを出す）
    TimeLimit* timeLimit = FindGO<TimeLimit>("timeLimit");
    if (timeLimit != nullptr)
    {
        // ボスを倒したあとは時間を止める
        if ((m_isBossSpawned && m_boss == nullptr) || g_isTimeFrozen)
        {
            timeLimit->Stop();
        }
        else if (timeLimit->IsTimeUp())
        {
            timeLimit->Stop();
            m_gameCamera->SetCameraActive(false);
            ShowCursor(TRUE);

            // プレイヤーの操作を止める
            m_player->SetGameClear();

            // 敵も止める（残すと、ゲームオーバー画面の裏で攻撃音や足音が鳴り続ける）
            DeleteGO(FindGO<Enemy>("enemy"));
            DeleteGO(FindGO<Enemy2>("enemy2"));
            DeleteGO(FindGO<Enemy3>("enemy3"));
            DeleteGO(FindGO<Boss>("boss"));

            m_gameOver = NewGO<GameOver>(0, "gameOver");
            m_gameOver->SetScore(m_score);

            return;
        }
    }

    // 出ている敵が倒されたか確認
    if (g_isWaveActive)
    {
        bool isAlive = false;
        switch (WAVES[g_waveIndex].type)
        {
        case enWave_Enemy1:
            isAlive = (FindGO<Enemy>("enemy") != nullptr);
            break;
        case enWave_Enemy2:
            isAlive = (FindGO<Enemy2>("enemy2") != nullptr);
            break;
        case enWave_Enemy3:
            isAlive = (FindGO<Enemy3>("enemy3") != nullptr);
            break;
        }

        if (!isAlive)
        {
            m_score += WAVE_SCORE[WAVES[g_waveIndex].type];
            g_killScore += WAVE_SCORE[WAVES[g_waveIndex].type];
            g_isWaveActive = false;
            g_waveIndex++;
        }
    }

    // 次の敵を出す
    if (!g_isWaveActive && g_waveIndex < WAVE_COUNT)
    {
        const Vector3 spawnPosition(WAVES[g_waveIndex].x, 0.0f, 50.0f);

        // この敵のあいだ、プレイヤーが下がれる限界を決める（前の敵の限界より、後ろには戻さない）
        PlayerArea::SetRetreatLimit(WAVES[g_waveIndex].x - WAVES[g_waveIndex].back);

        switch (WAVES[g_waveIndex].type)
        {
        case enWave_Enemy1:
        {
            Enemy* enemy = NewGO<Enemy>(0, "enemy");
            enemy->SetSpawnPosition(spawnPosition);
            break;
        }
        case enWave_Enemy2:
        {
            Enemy2* enemy2 = NewGO<Enemy2>(0, "enemy2");
            enemy2->SetSpawnPosition(spawnPosition);
            break;
        }
        case enWave_Enemy3:
        {
            Enemy3* enemy3 = NewGO<Enemy3>(0, "enemy3");
            enemy3->SetSpawnPosition(spawnPosition);
            break;
        }
        }
        g_isWaveActive = true;
    }

    // ボスエリアの手前まで来たら、ボスのデータを先に読み込む
    if (!m_isBossSpawned &&
        g_waveIndex >= WAVE_COUNT &&
        m_player->position.x >= BOSS_AREA_ENTER_X - BOSS_PRELOAD_DISTANCE)
    {
        StartBossPreload();
    }

    // プレイヤーが最後のエリアに入ったらBossを出現させる
    if (!m_isBossSpawned &&
        g_waveIndex >= WAVE_COUNT &&
        m_player->position.x >= BOSS_AREA_ENTER_X)
    {
        OutputDebugStringA("Boss Spawn Start\n");

        EndBossPreload();
        m_boss = NewGO<Boss>(0, "boss");
        m_isBossSpawned = true;

        // 最後のエリアから出られないようにする
        PlayerArea::Lock();

        // ボス戦のBGMに切り替える
        SceneSound::PlayBgm(SceneSound::enSound_BossBgm);
        g_clearDelayTimer = 0.0f;

        OutputDebugStringA("Boss Spawn End\n");
    }

    // ボスのHPが0になった瞬間に、時間を止めて記録する（死亡アニメーションが終わるのを待たない）
    if (m_isBossSpawned && m_boss != nullptr && !g_isTimeFrozen && m_boss->IsDead())
    {
        TimeLimit* freezeTimeLimit = FindGO<TimeLimit>("timeLimit");
        if (freezeTimeLimit != nullptr)
        {
            freezeTimeLimit->Stop();
            g_remainSecond = static_cast<int>(freezeTimeLimit->GetRemainTime());
            g_clearSecond = static_cast<int>(freezeTimeLimit->GetElapsedTime());
            g_timeBonus = g_remainSecond * TIME_BONUS_PER_SECOND;
            g_isTimeFrozen = true;
        }
    }

    // Bossが倒されたか確認
    if (m_isBossSpawned && m_boss != nullptr)
    {
        if (FindGO<Boss>("boss") == nullptr)
        {
            m_score += BOSS_SCORE;
            g_bossScore = BOSS_SCORE;
            m_boss = nullptr;

            // 残り時間をスコアに加える
            TimeLimit* clearTimeLimit = FindGO<TimeLimit>("timeLimit");
            if (clearTimeLimit != nullptr)
            {
                if (!g_isTimeFrozen)
                {
                    clearTimeLimit->Stop();
                    g_remainSecond = static_cast<int>(clearTimeLimit->GetRemainTime());
                    g_clearSecond = static_cast<int>(clearTimeLimit->GetElapsedTime());
                    g_timeBonus = g_remainSecond * TIME_BONUS_PER_SECOND;
                    g_isTimeFrozen = true;
                }
                m_score += g_timeBonus;
            }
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
        L"%05d",
        m_score
    );

    m_scoreFontRender.SetText(scoreText);
}

void Game::Render(RenderContext& rc)
{
    // スコアの板、文字、数字
    m_scoreBackRender.Draw(rc);

    if (g_scoreLabel != nullptr)
    {
        g_scoreLabel->Draw(rc);
    }

    m_scoreFontRender.Draw(rc);

    // プレイヤーのHPの文字
    if (g_playerLabel != nullptr)
    {
        g_playerLabel->Draw(rc);
    }
}