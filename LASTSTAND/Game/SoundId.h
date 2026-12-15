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
}
