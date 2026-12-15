#pragma once
#include "sound/SoundEngine.h"
#include "sound/SoundSource.h"

// 効果音の番号（ResistWaveFileBank の番号）と音量をここにまとめる
// 音が違う、大きい、小さい場合はこのファイルだけ直せばよい
namespace SoundId
{
    // すでに Game.cpp で登録済み
    constexpr int HIT = 3;          // 弾が敵に当たった
    constexpr int ENEMY_SHOOT = 4;  // 敵の発射
    constexpr int DAMAGE = 5;       // プレイヤーが弾を受けた
    constexpr int ENEMY_DEAD = 6;   // 敵撃破

    // 新しく追加（番号が他と重なる場合はここを変える）
    constexpr int PLAYER_SHOOT = 10;
    constexpr int PLAYER_RELOAD_OUT = 11;   // マガジンを抜く
    constexpr int PLAYER_RELOAD_IN = 20;    // マガジンを入れる
    constexpr int PLAYER_DRYFIRE = 12;
    constexpr int ENEMY_PUNCH_HIT = 13;
    constexpr int BOSS_MELEE = 14;
    constexpr int BODY_FALL_LIGHT = 17;    // 倒れて地面に着く音（プレイヤー・敵1・敵2）
    constexpr int BODY_FALL_HEAVY = 18;    // 倒れて地面に着く音（敵3・ボス）
    constexpr int JUMP_LANDING = 15;    // ジャンプ攻撃の着地（衝撃音）
    constexpr int JUMP_TAKEOFF = 16;    // ジャンプ攻撃の踏み切り（金属音）
    constexpr int BOSS_DEATH = 19;
    constexpr int BODY_KNEE = 21;          // 膝をついた音
    constexpr int FOOTSTEP_FIRST = 30;     // プレイヤーの足音（30〜35の6種類）
    constexpr int FOOTSTEP_COUNT = 6;
    constexpr int ENEMY1_STEP_FIRST = 40;  // 敵1の足音（40〜43）
    constexpr int ENEMY3_STEP_FIRST = 50;  // 敵3の足音（50〜53）
    constexpr int BOSS_STEP_FIRST = 60;    // ボスの足音（60〜63）
    constexpr int ENEMY_STEP_COUNT = 4;
}

namespace SoundVolume
{
    constexpr float EXISTING = 3.5f;    // 既存の4つ（これまでと同じ）
    constexpr float PLAYER_SHOOT = 1.5f;
    constexpr float PLAYER_RELOAD_OUT = 1.5f;
    constexpr float PLAYER_RELOAD_IN = 1.5f;
    constexpr float PLAYER_DRYFIRE = 1.5f;
    constexpr float ENEMY_PUNCH_HIT = 2.0f;
    constexpr float BOSS_MELEE = 2.0f;
    constexpr float BODY_KNEE = 2.0f;
    constexpr float FOOTSTEP_WALK = 1.2f;
    constexpr float FOOTSTEP_RUN = 1.8f;
    constexpr float FOOTSTEP_CROUCH = 0.6f;
    constexpr float ENEMY1_STEP = 1.5f;
    constexpr float ENEMY3_STEP = 2.5f;
    constexpr float BOSS_STEP = 3.0f;
    constexpr float BODY_FALL_LIGHT = 2.0f;
    constexpr float BODY_FALL_HEAVY = 2.5f;
    constexpr float JUMP_LANDING = 2.5f;
    constexpr float JUMP_TAKEOFF = 1.5f;
    constexpr float BOSS_DEATH = 3.0f;
}

// 音の高さ（1.0が元の音。大きいほど高く、短くなる。上限は2.0）
namespace SoundPitch
{
    constexpr float PLAYER_SHOOT = 1.25f;
}

// 効果音を1回鳴らす（鳴り終わると自動で消える）
// pitch は省略すると元の高さ（1.0）で鳴る
inline void PlaySE(int id, float volume, float pitch = 1.0f)
{
    SoundSource* se = NewGO<SoundSource>(0);
    se->Init(id);
    se->SetVolume(volume);
    se->SetFrequencyRatio(pitch);
    se->Play(false);
}

// タイマーが time を越えた、そのフレームだけ true にする（死亡アニメーションの途中で1回だけ音を鳴らす用）
inline bool PassedTime(float timer, float deltaTime, float time)
{
    return timer - deltaTime < time && timer >= time;
}

// 敵の足音：歩きアニメーション中、足が地面に着く時間（t1, t2）に鳴らす
// footState / timer は敵ごとに持つ。state が変わったら数え直す。active が false のときは鳴らさない
// 敵がプレイヤーから遠いほど小さくなる（maxDistance で聞こえなくなる）
inline void UpdateEnemyFootstep(
    int& footState, float& timer, int state, bool active, float distance,
    float duration, float t1, float t2,
    int firstBank, float volume, float maxDistance)
{
    if (!active)
    {
        footState = -1;
        return;
    }

    if (footState != state)
    {
        footState = state;
        timer = 0.0f;
    }

    const float deltaTime = 1.0f / 60.0f;
    const float previous = timer;
    timer += deltaTime;

    bool wrapped = false;
    if (timer >= duration)
    {
        timer -= duration;
        wrapped = true;
    }

    float rate = 1.0f - distance / maxDistance;
    if (rate <= 0.0f)
    {
        return;
    }

    const float times[2] = { t1, t2 };
    for (float t : times)
    {
        bool crossed = wrapped ? (t > previous || t <= timer) : (t > previous && t <= timer);
        if (crossed)
        {
            int index = rand() % 4;
            float pitch = 0.95f + (rand() % 11) * 0.01f;
            PlaySE(firstBank + index, volume * rate, pitch);
        }
    }
}

// 新しい効果音を読み込む（Game の初期化で1回呼ぶ）
inline void RegisterNewSE()
{
    g_soundEngine->ResistWaveFileBank(SoundId::PLAYER_SHOOT, "Assets/sound/player_shoot.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::PLAYER_RELOAD_OUT, "Assets/sound/reload_out.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::PLAYER_RELOAD_IN, "Assets/sound/reload_in.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::PLAYER_DRYFIRE, "Assets/sound/player_dryfire.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::ENEMY_PUNCH_HIT, "Assets/sound/enemy_punch_hit.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::BOSS_MELEE, "Assets/sound/boss_melee.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::BODY_KNEE, "Assets/sound/body_knee.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::BODY_FALL_LIGHT, "Assets/sound/body_fall_light.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::BODY_FALL_HEAVY, "Assets/sound/body_fall_heavy.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::JUMP_LANDING, "Assets/sound/jump_landing.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::JUMP_TAKEOFF, "Assets/sound/jump_takeoff.wav");
    g_soundEngine->ResistWaveFileBank(SoundId::BOSS_DEATH, "Assets/sound/boss_death.wav");

    for (int i = 0; i < SoundId::FOOTSTEP_COUNT; i++)
    {
        char path[64];
        sprintf_s(path, "Assets/sound/player_step_%d.wav", i + 1);
        g_soundEngine->ResistWaveFileBank(SoundId::FOOTSTEP_FIRST + i, path);
    }

    for (int i = 0; i < SoundId::ENEMY_STEP_COUNT; i++)
    {
        char path[64];
        sprintf_s(path, "Assets/sound/enemy1_step_%d.wav", i + 1);
        g_soundEngine->ResistWaveFileBank(SoundId::ENEMY1_STEP_FIRST + i, path);
        sprintf_s(path, "Assets/sound/enemy3_step_%d.wav", i + 1);
        g_soundEngine->ResistWaveFileBank(SoundId::ENEMY3_STEP_FIRST + i, path);
        sprintf_s(path, "Assets/sound/boss_step_%d.wav", i + 1);
        g_soundEngine->ResistWaveFileBank(SoundId::BOSS_STEP_FIRST + i, path);
    }
}
